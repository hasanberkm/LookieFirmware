#pragma once
#include <stdint.h>
#include <stddef.h>

class NimBLEServer;

// Windows uygulamasıyla konuşan ikinci BLE servisi. Gamepad (HID) servisinin
// yanında durur; oyunlar bunu görmez.
//
//   telemetry (notify, 10 Hz): Telemetry yapısı, ikili
//   config    (read)         : bütün ayarlar ve cihaz bilgisi, JSON
//   control   (write)        : metin komutları, ör. "recenter", "ygain=6",
//                              "save" (komutlar ana döngüde işlenir)
//   ota ctrl  (write, read, notify): firmware güncellemesi komutları/durumu
//   ota data  (write)        : firmware parçaları (bkz. OtaUpdate.h)
//
// UUID'ler uygulamadaki app/lookie_app.py ile aynı olmalı.
#define APPLINK_SERVICE_UUID   "6e4c0001-7a3b-4c1e-9f2d-4c6f6f6b6965"
#define APPLINK_TELEMETRY_UUID "6e4c0002-7a3b-4c1e-9f2d-4c6f6f6b6965"
#define APPLINK_CONFIG_UUID    "6e4c0003-7a3b-4c1e-9f2d-4c6f6f6b6965"
#define APPLINK_CONTROL_UUID   "6e4c0004-7a3b-4c1e-9f2d-4c6f6f6b6965"
#define APPLINK_OTA_CTRL_UUID  "6e4c0005-7a3b-4c1e-9f2d-4c6f6f6b6965"
#define APPLINK_OTA_DATA_UUID  "6e4c0006-7a3b-4c1e-9f2d-4c6f6f6b6965"

// Uygulamaya giden canlı durum (14 bayt, en küçük BLE paketine (20) sığar).
// Yeni alanlar SONA eklenir: uygulama eski firmware'in kısa paketini de okur.
struct __attribute__((packed)) Telemetry {
  int16_t headYaw;    // kafa açıları, merkeze göre, derece x100
  int16_t headPitch;
  int16_t headRoll;
  int16_t viewYaw;    // eğriden geçmiş, oyuna giden sağ-sol bakış, derece x100
  int16_t autoYaw;    // koltuk telafisinin o anki düzeltmesi, derece x100
  int16_t pitchAxis;  // oyuna giden yukarı-aşağı eksen değeri x10000
  uint8_t flags;      // TELEM_* bitleri
  uint8_t battery;    // pil yüzdesi 0..100, 0xFF = ölçülmüyor
};
enum : uint8_t {
  TELEM_CENTERED   = 1 << 0,
  TELEM_ADJUSTING  = 1 << 1,
  TELEM_AUTOCENTER = 1 << 2,
  TELEM_DIRTY      = 1 << 3,  // kaydedilmemiş ayar var
  TELEM_CHARGING   = 1 << 4,  // pil şarj oluyor
  TELEM_USB        = 1 << 5,  // USB'ye (bilgisayara) bağlı
};

class AppLink {
public:
  // Gamepad kütüphanesi BLE sunucusunu kurduğunda, yayın başlamadan çağrılır.
  void begin(NimBLEServer* server);
  // Uygulamadan gelen bir sonraki komutu buf'a kopyalar (yoksa false).
  bool nextCommand(char* buf, size_t len);
  // Uygulama dinliyorsa telemetriyi gönderir.
  void sendTelemetry(const Telemetry& t);
  bool listening() const;
  // Son gyro kalibrasyonunun sonucu: uygulama sayacın değiştiğini görünce
  // kalibrasyonun bittiğini ve başarılı olup olmadığını bildirir.
  void setGyroResult(bool still);
  // Ana döngüden çağrılır. Firmware sürümü değiştiyse (servis tablosu
  // değişmiş olabilir) Windows bağlandıktan sonra bir kez "Service Changed"
  // bildirimi gönderir; yoksa eşleşmiş bilgisayar eski tabloyu önbellekte
  // tutar ve yeni özellikleri (ör. güncelleme kanalı) göremez.
  void service(bool connected);
  // Bildirimi hemen gönder (seri 'G').
  void announceServiceChanged();
};

extern AppLink appLink;
