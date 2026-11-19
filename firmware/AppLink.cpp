#include <Arduino.h>
#include <NimBLEDevice.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "AppLink.h"
#include "Settings.h"
#include "Calibration.h"
#include "config.h"
#include "OtaUpdate.h"
#include <Preferences.h>

// NimBLE'nin GATT servisi: bağlı ve abone olan cihazlara "Service Changed"
// bildirimi gönderir (aralıktaki her şeyi yeniden keşfetmeleri için).
extern "C" void ble_svc_gatt_changed(uint16_t start_handle, uint16_t end_handle);

AppLink appLink;

static NimBLECharacteristic* chTelemetry = nullptr;
static NimBLECharacteristic* chConfig = nullptr;
static NimBLECharacteristic* chOtaCtrl = nullptr;
static QueueHandle_t commandQueue = nullptr;
static volatile bool subscribed = false;
static volatile uint16_t gyroCalCount = 0;  // tamamlanan kalibrasyon sayısı
static volatile uint8_t gyroCalStill = 0;   // son kalibrasyonda cihaz sabit miydi

static const size_t CMD_LEN = 48;

// config okunurken o anki değerlerden JSON üretilir. BLE görevinde çalışır;
// ana döngü aynı anda bir değeri değiştirirse okuma bir adım eski olabilir,
// bu zararsız.
class ConfigCallbacks : public NimBLECharacteristicCallbacks {
  void onRead(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    static char json[512];
    static char inner[384];
    settings.toJson(inner, sizeof(inner));
    snprintf(json, sizeof(json),
             "{\"fw\":\"%s\",\"name\":\"%s\",\"yrange\":%g,\"prng\":%g,\"poff\":%g,\"dirty\":%d,"
             "\"gcal\":%u,\"gok\":%u,\"ota\":1,\"s\":%s}",
             FIRMWARE_VERSION, DEVICE_NAME, (double)YAW_RANGE_DEG, (double)cal.data.pitchRange,
             (double)cal.data.pitchOffset, settings.dirty ? 1 : 0, (unsigned)gyroCalCount,
             (unsigned)gyroCalStill, inner);
    c->setValue(json);
  }
};

// Komutlar BLE görevinden ana döngüye bir kuyrukla aktarılır: kalibrasyon ve
// flash yazma gibi işler orada, sensör okumasıyla çakışmadan yapılır.
class ControlCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    NimBLEAttValue v = c->getValue();
    char cmd[CMD_LEN];
    size_t n = v.size() < CMD_LEN - 1 ? v.size() : CMD_LEN - 1;
    memcpy(cmd, v.data(), n);
    cmd[n] = 0;
    if (commandQueue) xQueueSend(commandQueue, cmd, 0);
  }
};

// Firmware güncellemesi: komutlar ve parçalar doğrudan BLE görevinde işlenir.
// Parçalar yanıtlı yazmayla gelir; flash'a yazılmadan yanıt dönmez, bu da
// uygulamanın hızını cihaza göre ayarlar.
class OtaCtrlCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    NimBLEAttValue v = c->getValue();
    char cmd[96];
    size_t n = v.size() < sizeof(cmd) - 1 ? v.size() : sizeof(cmd) - 1;
    memcpy(cmd, v.data(), n);
    cmd[n] = 0;
    ota.command(cmd);
  }
  void onRead(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    char st[64];
    ota.status(st, sizeof(st));
    c->setValue(st);
  }
};

class OtaDataCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    NimBLEAttValue v = c->getValue();
    ota.data(v.data(), v.size());
  }
};

static void otaChanged() {
  if (!chOtaCtrl) return;
  char st[64];
  ota.status(st, sizeof(st));
  chOtaCtrl->setValue(st);
  chOtaCtrl->notify();
}

class TelemetryCallbacks : public NimBLECharacteristicCallbacks {
  void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo&, uint16_t subValue) override {
    subscribed = (subValue & 0x0001) != 0;  // bildirim açık/kapalı
  }
};

void AppLink::begin(NimBLEServer* server) {
  commandQueue = xQueueCreate(8, CMD_LEN);
  NimBLEService* svc = server->createService(APPLINK_SERVICE_UUID);

  chTelemetry = svc->createCharacteristic(APPLINK_TELEMETRY_UUID,
                                          NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY,
                                          sizeof(Telemetry));
  chTelemetry->setCallbacks(new TelemetryCallbacks());

  chConfig = svc->createCharacteristic(APPLINK_CONFIG_UUID, NIMBLE_PROPERTY::READ, 512);
  chConfig->setCallbacks(new ConfigCallbacks());

  NimBLECharacteristic* control = svc->createCharacteristic(
      APPLINK_CONTROL_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR, CMD_LEN);
  control->setCallbacks(new ControlCallbacks());

  // Firmware güncellemesi. Büyük paket (MTU) aktarımı hızlandırır; Windows
  // kendi tarafında genellikle 247-527 bayta kadar kabul eder.
  NimBLEDevice::setMTU(517);
  // Kontrol komutları en uzun "begin <boyut> <64 haneli sha256>" (~80 bayt).
  chOtaCtrl = svc->createCharacteristic(APPLINK_OTA_CTRL_UUID,
                                        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY, 96);
  chOtaCtrl->setCallbacks(new OtaCtrlCallbacks());
  NimBLECharacteristic* otaData = svc->createCharacteristic(APPLINK_OTA_DATA_UUID, NIMBLE_PROPERTY::WRITE, 512);
  otaData->setCallbacks(new OtaDataCallbacks());
  ota.onChange = otaChanged;
}

bool AppLink::nextCommand(char* buf, size_t len) {
  if (!commandQueue) return false;
  char cmd[CMD_LEN];
  if (xQueueReceive(commandQueue, cmd, 0) != pdTRUE) return false;
  strncpy(buf, cmd, len);
  buf[len - 1] = 0;
  return true;
}

void AppLink::sendTelemetry(const Telemetry& t) {
  if (!chTelemetry || !subscribed) return;
  chTelemetry->setValue(reinterpret_cast<const uint8_t*>(&t), sizeof(t));
  chTelemetry->notify();
}

bool AppLink::listening() const { return subscribed; }

void AppLink::announceServiceChanged() {
  ble_svc_gatt_changed(0x0001, 0xFFFF);
  Serial.println(F("GATT: service changed indication sent"));
}

void AppLink::service(bool connected) {
  static uint32_t since = 0;
  static bool done = false;
  if (done) return;
  if (!connected) { since = 0; return; }
  if (!since) { since = millis(); return; }
  if (millis() - since < 1500) return;  // bağlantı ve şifreleme otursun
  done = true;
  Preferences p;
  if (!p.begin("applink", false)) return;
  if (p.getString("gattv", "") != FIRMWARE_VERSION) {
    announceServiceChanged();
    p.putString("gattv", FIRMWARE_VERSION);
  }
  p.end();
}

void AppLink::setGyroResult(bool still) {
  gyroCalStill = still ? 1 : 0;
  gyroCalCount = gyroCalCount + 1;
}
