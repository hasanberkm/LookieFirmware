#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "Settings.h"
#include "config.h"

Settings settings;

static Preferences sp;
static const char* NS = "settings";
// Yapı değişince artır: eski biçimdeki kayıt okunmaz, varsayılanlar kullanılır.
static const uint16_t VERSION = 1;

// Kısa anahtar, alanın adresi, tipi ve izin verilen aralık.
enum FieldType : uint8_t { F_FLOAT, F_U8, F_U16 };
struct Field {
  const char* key;
  size_t      offset;
  FieldType   type;
  float       minV, maxV;
};

#define FIELD(k, m, t, lo, hi) { k, offsetof(UserSettings, m), t, lo, hi }
static const Field FIELDS[] = {
  FIELD("ylin",   yawLinear,        F_FLOAT, 0.0f,  45.0f),
  FIELD("yblend", yawBlend,         F_FLOAT, 0.0f,  45.0f),
  FIELD("ygain",  yawFarGain,       F_FLOAT, 1.0f,  12.0f),
  FIELD("adz",    axisDeadzone,     F_FLOAT, 0.0f,  5.0f),
  FIELD("pdz",    pitchDeadzone,    F_FLOAT, 0.0f,  30.0f),
  FIELD("ac",     autoCenter,       F_U8,    0.0f,  1.0f),
  FIELD("acw",    acWindow,         F_FLOAT, 1.0f,  30.0f),
  FIELD("act",    acTau,            F_FLOAT, 2.0f,  120.0f),
  FIELD("acd",    acMaxDps,         F_FLOAT, 1.0f,  30.0f),
  FIELD("acm",    acCalmMs,         F_U16,   0.0f,  10000.0f),
  FIELD("smc",    smoothMinCutoff,  F_FLOAT, 0.05f, 10.0f),
  FIELD("smb",    smoothBeta,       F_FLOAT, 0.0f,  1.0f),
  FIELD("rsm",    recenterSettleMs, F_U16,   0.0f,  2000.0f),
};
#undef FIELD

static float getField(const UserSettings& u, const Field& f) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&u) + f.offset;
  switch (f.type) {
    case F_FLOAT: { float v; memcpy(&v, p, sizeof(v)); return v; }
    case F_U8:    return *p;
    default:      { uint16_t v; memcpy(&v, p, sizeof(v)); return v; }
  }
}

static void putField(UserSettings& u, const Field& f, float v) {
  uint8_t* p = reinterpret_cast<uint8_t*>(&u) + f.offset;
  switch (f.type) {
    case F_FLOAT: memcpy(p, &v, sizeof(v)); break;
    case F_U8:    *p = (uint8_t)lroundf(v); break;
    default:      { uint16_t x = (uint16_t)lroundf(v); memcpy(p, &x, sizeof(x)); } break;
  }
}

void Settings::defaults() {
  s.yawLinear        = YAW_LINEAR_DEG;
  s.yawBlend         = YAW_BLEND_DEG;
  s.yawFarGain       = YAW_FAR_GAIN;
  s.axisDeadzone     = AXIS_DEADZONE_DEG;
  s.pitchDeadzone    = PITCH_DEADZONE_DEG;
  s.autoCenter       = AUTOCENTER_ENABLE ? 1 : 0;
  s.acWindow         = AUTOCENTER_WINDOW_DEG;
  s.acTau            = AUTOCENTER_TAU;
  s.acMaxDps         = AUTOCENTER_MAX_DPS;
  s.acCalmMs         = AUTOCENTER_CALM_MS;
  s.smoothMinCutoff  = SMOOTH_MIN_CUTOFF;
  s.smoothBeta       = SMOOTH_BETA;
  s.recenterSettleMs = RECENTER_SETTLE_MS;
  dirty = true;
}

void Settings::load() {
  defaults();
  dirty = false;
  sp.begin(NS, true);
  UserSettings tmp;
  if (sp.getUShort("ver", 0) == VERSION && sp.getBytesLength("s") == sizeof(tmp) &&
      sp.getBytes("s", &tmp, sizeof(tmp)) == sizeof(tmp)) {
    // Kayıtlı değerleri de aralık kontrolünden geçir.
    for (const Field& f : FIELDS) {
      float v = getField(tmp, f);
      if (isfinite(v)) putField(s, f, constrain(v, f.minV, f.maxV));
    }
  }
  sp.end();
}

bool Settings::save() {
  sp.begin(NS, false);
  bool ok = sp.putBytes("s", &s, sizeof(s)) == sizeof(s) && sp.putUShort("ver", VERSION) == sizeof(uint16_t);
  sp.end();
  if (ok) dirty = false;
  return ok;
}

bool Settings::set(const char* key, float value) {
  if (!isfinite(value)) return false;
  for (const Field& f : FIELDS) {
    if (strcmp(key, f.key) == 0) {
      putField(s, f, constrain(value, f.minV, f.maxV));
      dirty = true;
      return true;
    }
  }
  return false;
}

size_t Settings::toJson(char* buf, size_t len) const {
  size_t n = 0;
  auto add = [&](const char* fmt, auto... args) {
    if (n < len) n += snprintf(buf + n, len - n, fmt, args...);
  };
  add("{");
  for (size_t i = 0; i < sizeof(FIELDS) / sizeof(FIELDS[0]); i++)
    add("%s\"%s\":%g", i ? "," : "", FIELDS[i].key, (double)getField(s, FIELDS[i]));
  add("}");
  return n < len ? n : len - 1;
}
