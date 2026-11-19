#pragma once
#include <stdint.h>
#include <stddef.h>

// Çalışırken değiştirilebilen kullanıcı ayarları. Varsayılanlar config.h'ten
// gelir; Windows uygulaması (ya da seri port) değerleri anında değiştirir,
// "save" komutu flash'a yazar. Yukarı-aşağı görüş ofseti ve hassasiyeti
// Calibration'da (ayar butonuyla paylaşıldığı için) durur.
//
// Burada olmayan ayarlar (pinler, eksen yönleri, YAW_RANGE_DEG, rapor hızı)
// bilerek derleme zamanında kalır: değişmeleri HID tanımını ya da oyundaki
// eksen bağlantısını bozar.

struct UserSettings {
  float    yawLinear;         // YAW_LINEAR_DEG
  float    yawBlend;          // YAW_BLEND_DEG
  float    yawFarGain;        // YAW_FAR_GAIN
  float    axisDeadzone;      // AXIS_DEADZONE_DEG
  float    pitchDeadzone;     // PITCH_DEADZONE_DEG
  uint8_t  autoCenter;        // AUTOCENTER_ENABLE
  float    acWindow;          // AUTOCENTER_WINDOW_DEG
  float    acTau;             // AUTOCENTER_TAU
  float    acMaxDps;          // AUTOCENTER_MAX_DPS
  uint16_t acCalmMs;          // AUTOCENTER_CALM_MS
  float    smoothMinCutoff;   // SMOOTH_MIN_CUTOFF
  float    smoothBeta;        // SMOOTH_BETA
  uint16_t recenterSettleMs;  // RECENTER_SETTLE_MS
};

class Settings {
public:
  UserSettings s;
  bool dirty = false;  // flash'a kaydedilmemiş değişiklik var

  void defaults();     // config.h değerleri (kaydetmez)
  void load();         // flash'tan; yoksa ya da biçim eskiyse varsayılanlar
  bool save();

  // Tek bir ayarı kısa anahtarıyla değiştirir (ör. "ygain"), değeri
  // izin verilen aralığa kırpar. Bilinmeyen anahtarda false.
  bool set(const char* key, float value);

  // Bütün ayarları JSON olarak yazar (Windows uygulaması bunu okur).
  size_t toJson(char* buf, size_t len) const;
};

extern Settings settings;
