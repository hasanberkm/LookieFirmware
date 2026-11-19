#pragma once
#include <stdint.h>

// Pil durumu: gerilim (direnç bölücü + ADC), USB bağlantısı ve şarj.
//
// Donanım henüz bağlı değilse (config.h'te pinler -1) modül yine çalışır:
//   - yüzde "bilinmiyor" (BATTERY_PERCENT_UNKNOWN) döner,
//   - USB bağlantısı ESP32-C3'ün dahili USB'sinden yazılımla algılanır,
//   - şarj durumu şarj çipinin CHRG pini yoksa gerilimden tahmin edilir
//     (o da yoksa false).
// Ölçüm saniyede bir yapılır ve yumuşatılır; update() her döngüde
// çağrılabilir, bloklamaz.

static const uint8_t BATTERY_PERCENT_UNKNOWN = 0xFF;

class Battery {
public:
  void begin();
  void update();

  // 0..100, ölçüm yoksa BATTERY_PERCENT_UNKNOWN.
  uint8_t percent() const { return pct; }
  // Pil gerilimi (mV), ölçüm yoksa 0.
  uint16_t millivolts() const { return mv; }
  bool usbConnected() const { return usb; }
  bool charging() const { return chg; }
  bool measurable() const;

private:
  uint32_t lastSample = 0;
  float    filtMv = 0;   // yumuşatılmış gerilim
  uint16_t mv = 0;
  uint8_t  pct = BATTERY_PERCENT_UNKNOWN;
  bool     usb = false;
  bool     chg = false;
};

extern Battery battery;
