#include "Calibration.h"
#include <Preferences.h>

Calibration cal;

static Preferences prefs;
// Ad alanı projenin eski adından kalma; değiştirilirse cihazlardaki kayıtlı
// kalibrasyon ve görüş ayarları okunamaz.
static const char* NS = "headtrack";

void Calibration::load() {
  prefs.begin(NS, true);  // salt okunur
  data.gyroBias[0] = prefs.getFloat("gbx", 0);
  data.gyroBias[1] = prefs.getFloat("gby", 0);
  data.gyroBias[2] = prefs.getFloat("gbz", 0);

  data.magOffset[0] = prefs.getFloat("mox", 0);
  data.magOffset[1] = prefs.getFloat("moy", 0);
  data.magOffset[2] = prefs.getFloat("moz", 0);

  data.magScale[0] = prefs.getFloat("msx", 1);
  data.magScale[1] = prefs.getFloat("msy", 1);
  data.magScale[2] = prefs.getFloat("msz", 1);

  data.magValid = prefs.getBool("mok", false);
  data.pitchRange  = prefs.getFloat("prng", PITCH_RANGE_DEG);
  data.pitchOffset = prefs.getFloat("poff", PITCH_OFFSET_AXIS);
  prefs.end();
}

void Calibration::save() {
  prefs.begin(NS, false);  // okuma-yazma
  prefs.putFloat("gbx", data.gyroBias[0]);
  prefs.putFloat("gby", data.gyroBias[1]);
  prefs.putFloat("gbz", data.gyroBias[2]);

  prefs.putFloat("mox", data.magOffset[0]);
  prefs.putFloat("moy", data.magOffset[1]);
  prefs.putFloat("moz", data.magOffset[2]);

  prefs.putFloat("msx", data.magScale[0]);
  prefs.putFloat("msy", data.magScale[1]);
  prefs.putFloat("msz", data.magScale[2]);

  prefs.putBool("mok", data.magValid);
  prefs.end();
  saveView();
}

void Calibration::saveView() {
  prefs.begin(NS, false);
  prefs.putFloat("prng", data.pitchRange);
  prefs.putFloat("poff", data.pitchOffset);
  prefs.end();
}

void Calibration::loadView() {
  prefs.begin(NS, true);
  data.pitchRange  = prefs.getFloat("prng", PITCH_RANGE_DEG);
  data.pitchOffset = prefs.getFloat("poff", PITCH_OFFSET_AXIS);
  prefs.end();
}

void Calibration::resetView() {
  data.pitchRange  = PITCH_RANGE_DEG;
  data.pitchOffset = PITCH_OFFSET_AXIS;
}

void Calibration::clear() {
  prefs.begin(NS, false);
  prefs.clear();
  prefs.end();
  data = CalData{};
}

void Calibration::applyGyro(float& gx, float& gy, float& gz) const {
  gx -= data.gyroBias[0];
  gy -= data.gyroBias[1];
  gz -= data.gyroBias[2];
}

void Calibration::applyMag(float& mx, float& my, float& mz) const {
  mx = (mx - data.magOffset[0]) * data.magScale[0];
  my = (my - data.magOffset[1]) * data.magScale[1];
  mz = (mz - data.magOffset[2]) * data.magScale[2];
}
