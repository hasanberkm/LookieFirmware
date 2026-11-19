#include "BleGamepadManager.h"
#include "config.h"
#include "Settings.h"
#include "AppLink.h"
#include <BleGamepad.h>

BleGamepadManager gamepad;

// Kütüphane BLE sunucusunu kurup yayına başlamadan hemen önce onStarted'ı
// çağırır; Windows uygulamasının servisi burada gamepad'in yanına eklenir.
class LookieGamepad : public BleGamepad {
public:
  using BleGamepad::BleGamepad;
  void onStarted(NimBLEServer* server) override {
#if APPLINK_ENABLE
    appLink.begin(server);
#else
    (void)server;
#endif
  }
};

static LookieGamepad ble(DEVICE_NAME, MANUFACTURER_NAME, 100);

// İşaretli eksenler, merkez 0. Seri porttaki açılar doğruyken bir eksen en
// ufak harekette uca vuruyorsa önce Windows eksen kalibrasyonuna bak
// (joy.cpl / DirectInput "Calibration" kayıt anahtarı): dar aralıklı eski
// bir kalibrasyon burada RY'ye tam olarak bunu yaptı.
static const int16_t AXIS_MAX = 32767;

// Açıyı tam ölçekli eksen değerine çevir, ayarlı aralıkta sınırla.
static int16_t mapAxis(float angleDeg, float rangeDeg, bool invert) {
  // Merkezi sabit tut, ölü bölgeden sonra sıfırdan devam et. Sadece içini
  // sıfırlamak, kafa sınırı her geçtiğinde görüşü ölü bölge kadar
  // sıçratıyordu.
  const float dz = settings.s.axisDeadzone;
  if (fabsf(angleDeg) < dz)
    angleDeg = 0.0f;
  else
    angleDeg -= (angleDeg > 0 ? dz : -dz);

  float v = angleDeg / rangeDeg;

  if (v > 1.0f)  v = 1.0f;
  if (v < -1.0f) v = -1.0f;

  if (invert)
    v = -v;

  return (int16_t)(v * AXIS_MAX);
}

void BleGamepadManager::begin() {
  BleGamepadConfiguration cfg;
  cfg.setControllerType(CONTROLLER_TYPE_GAMEPAD);
  cfg.setAutoReport(false);
  cfg.setButtonCount(0);
  cfg.setHatSwitchCount(0);
  cfg.setAxesMin(-AXIS_MAX);
  cfg.setAxesMax(AXIS_MAX);
  // Sadece RX, RY (ve SEND_ROLL ise RZ). Eksen setini değiştirmek HID
  // tanımlayıcısını değiştirir: Windows cihazı yeni bir kumanda sayar,
  // oyundaki eksen atamaları ve ETS2 betiği yeniden yapılmalı.
  cfg.setWhichAxes(false, false, false, true, true, SEND_ROLL, false, false);
  ble.begin(&cfg);
}

bool BleGamepadManager::connected() {
  return ble.isConnected();
}

// Hazır eksen değerini (-1..1) sınırla ve tam ölçeğe çevir.
static int16_t toAxis(float v, bool invert) {
  if (v > 1.0f)  v = 1.0f;
  if (v < -1.0f) v = -1.0f;
  return (int16_t)((invert ? -v : v) * AXIS_MAX);
}

void BleGamepadManager::send(float yaw, float pitchAxis, float roll) {
  if (!ble.isConnected()) return;

  ble.setRX(mapAxis(yaw, YAW_RANGE_DEG, YAW_INVERT));
  ble.setRY(toAxis(pitchAxis, PITCH_INVERT));
#if SEND_ROLL
  ble.setRZ(mapAxis(roll, ROLL_RANGE_DEG, ROLL_INVERT));
#endif

  ble.sendReport();
}
