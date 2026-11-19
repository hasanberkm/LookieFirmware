#pragma once
#include <stdint.h>
#include "config.h"

// Sensör kalibrasyonunu ve görüş ayarını saklar, uygular:
//   - gyro bias (°/s)             -> sabitken gyro kaymasını giderir
//   - mag hard-iron ofseti        -> mag küresini merkezler
//   - mag soft-iron ölçeği        -> mag küresini yuvarlaklaştırır
//   - yukarı-aşağı görüş/hassasiyet (ayar butonuyla)
// Preferences ile NVS flash'ta tutulur, yeniden başlatmada korunur.

struct CalData {
  float gyroBias[3] = {0, 0, 0};
  float magOffset[3] = {0, 0, 0};
  float magScale[3]  = {1, 1, 1};
  bool  magValid = false;
  // Yukarı-aşağı çıkış ayarı, ayar butonuyla değişir.
  float pitchRange  = PITCH_RANGE_DEG;    // tam eksen için kafa açısı (derece)
  float pitchOffset = PITCH_OFFSET_AXIS;  // düz bakarken eksen değeri
};

class Calibration {
public:
  void load();
  void save();
  void clear();
  void saveView();   // sadece pitchRange/pitchOffset
  void loadView();   // sadece pitchRange/pitchOffset, flash'tan
  void resetView();  // config.h varsayılanlarına dön (kaydetmez)

  // Gyro bias'ını yerinde çıkar (°/s).
  void applyGyro(float& gx, float& gy, float& gz) const;
  // Bir mag örneğinden hard/soft iron'u yerinde çıkar.
  void applyMag(float& mx, float& my, float& mz) const;

  bool hasMag() const { return data.magValid; }

  CalData data;
};

extern Calibration cal;
