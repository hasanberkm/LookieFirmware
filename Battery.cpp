#include <Arduino.h>
#include "Battery.h"
#include "config.h"
#if SOC_USB_SERIAL_JTAG_SUPPORTED
#include "HWCDC.h"
#endif

Battery battery;

// Tek hücre LiPo'nun dinlenme gerilimi -> doluluk eğrisi (mV, %). Yük
// altında gerilim biraz düşer; Lookie ~40-80 mA çektiği için fark küçük.
static const struct { uint16_t mv; uint8_t pct; } LIPO_CURVE[] = {
  { 4200, 100 }, { 4150, 95 }, { 4110, 90 }, { 4020, 80 }, { 3950, 70 },
  { 3870, 60 },  { 3820, 50 }, { 3790, 40 }, { 3770, 30 }, { 3740, 20 },
  { 3680, 10 },  { 3450, 5 },  { 3300, 0 },
};

static uint8_t mvToPercent(float v) {
  const size_t n = sizeof(LIPO_CURVE) / sizeof(LIPO_CURVE[0]);
  if (v >= LIPO_CURVE[0].mv) return 100;
  if (v <= LIPO_CURVE[n - 1].mv) return 0;
  for (size_t i = 1; i < n; i++) {
    if (v >= LIPO_CURVE[i].mv) {
      float t = (v - LIPO_CURVE[i].mv) / float(LIPO_CURVE[i - 1].mv - LIPO_CURVE[i].mv);
      return (uint8_t)lroundf(LIPO_CURVE[i].pct + t * (LIPO_CURVE[i - 1].pct - LIPO_CURVE[i].pct));
    }
  }
  return 0;
}

bool Battery::measurable() const { return BATTERY_ADC_PIN >= 0; }

void Battery::begin() {
#if BATTERY_ADC_PIN >= 0
  analogReadResolution(12);
  analogSetPinAttenuation(BATTERY_ADC_PIN, ADC_11db);  // ~0-2,5 V ölçülebilir
#endif
#if CHARGE_STAT_PIN >= 0
  pinMode(CHARGE_STAT_PIN, INPUT_PULLUP);  // TP4056 CHRG: açık kollektör, şarjda LOW
#endif
#if USB_SENSE_PIN >= 0
  pinMode(USB_SENSE_PIN, INPUT);
#endif
  lastSample = millis() - BATTERY_SAMPLE_MS;  // ilk update() hemen ölçsün
  update();
}

void Battery::update() {
  if (millis() - lastSample < BATTERY_SAMPLE_MS) return;
  lastSample = millis();

  // ---- USB bağlantısı ----
#if USB_SENSE_PIN >= 0
  usb = digitalRead(USB_SENSE_PIN) == HIGH;
#elif SOC_USB_SERIAL_JTAG_SUPPORTED
  // Dahili USB: bilgisayar USB çerçevesi (SOF) gönderiyorsa bağlı. Sadece
  // şarj adaptörüne takılıyken false döner (veri yok).
  usb = HWCDC::isPlugged();
#else
  usb = false;
#endif

  // ---- Gerilim ----
#if BATTERY_ADC_PIN >= 0
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(BATTERY_ADC_PIN);
  float v = (sum / 8.0f) * BATTERY_DIVIDER_RATIO * BATTERY_CAL_FACTOR;
  // ~10 sn zaman sabitli yumuşatma: BLE yayını ve yük değişimlerindeki
  // anlık düşüşler yüzdeyi oynatmasın.
  if (filtMv <= 0) filtMv = v;
  else filtMv += (v - filtMv) * (BATTERY_SAMPLE_MS / 10000.0f);
  mv = (uint16_t)lroundf(filtMv);
  uint8_t p = mvToPercent(filtMv);
  // 1 puanlık histerezis: iki değer arasında titremesin.
  if (pct == BATTERY_PERCENT_UNKNOWN || abs((int)p - (int)pct) >= 2) pct = p;
#else
  mv = 0;
  pct = BATTERY_PERCENT_UNKNOWN;
#endif

  // ---- Şarj ----
#if CHARGE_STAT_PIN >= 0
  chg = digitalRead(CHARGE_STAT_PIN) == LOW;
#elif BATTERY_ADC_PIN >= 0
  // CHRG pini yok: USB'deyken pil dolu gerilimin altındaysa şarj oluyordur.
  // Histerezis, dolunca şarj çipinin açıp kapamasında yanıp sönmesin.
  if (!usb) chg = false;
  else if (filtMv < BATTERY_FULL_MV - 60) chg = true;
  else if (filtMv >= BATTERY_FULL_MV) chg = false;
#else
  chg = false;
#endif
}
