#include <Arduino.h>
#include <math.h>
#include "HeadTracker.h"
#include "IMU.h"
#include "BleGamepadManager.h"
#include "Calibration.h"
#include "config.h"

HeadTracker tracker;

// Quaternion'lar (w,x,y,z), sensör -> dünya, dünya Z yukarı.
static void qMul(const float a[4], const float b[4], float out[4]) {
  float w = a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3];
  float x = a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2];
  float y = a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1];
  float z = a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0];
  out[0] = w; out[1] = x; out[2] = y; out[3] = z;
}

static void qConj(const float q[4], float out[4]) {
  out[0] = q[0]; out[1] = -q[1]; out[2] = -q[2]; out[3] = -q[3];
}

// One Euro filtresi (Casiez vd.): kesim frekansı hızla artan bir alçak
// geçiren filtre. Sabit kafa güçlü yumuşatılır (ivmeyle düzeltilen pitch
// nabız/nefesten ~1-2° titriyor), gerçek dönüşler ise çevik kalır.
struct OneEuro {
  float x = 0, dx = 0;
  bool init = false;
  float update(float v, float dt) {
    if (!init) { x = v; init = true; return v; }
    float d = (v - x) / dt;
    float ad = alpha(SMOOTH_D_CUTOFF, dt);
    dx += ad * (d - dx);
    float a = alpha(SMOOTH_MIN_CUTOFF + SMOOTH_BETA * fabsf(dx), dt);
    x += a * (v - x);
    return x;
  }
  static float alpha(float cutoff, float dt) {
    float tau = 1.0f / (2.0f * PI * cutoff);
    return 1.0f / (1.0f + tau / dt);
  }
};
static OneEuro fYaw, fPitch, fRoll;

// v vektörünü q ile döndür (q * v * q^-1).
static void qRotate(const float q[4], const float v[3], float out[3]) {
  float p[4] = { 0, v[0], v[1], v[2] }, t[4], c[4], r[4];
  qMul(q, p, t);
  qConj(q, c);
  qMul(t, c, r);
  out[0] = r[1]; out[1] = r[2]; out[2] = r[3];
}

// Açıyı (-180, 180] aralığına sar.
// Sağ-sol baş açısını oyundaki bakış açısına çevir (config.h'te YAW_*):
// ±YAW_LINEAR_DEG içinde bire bir, sonra YAW_BLEND_DEG boyunca eğim 1'den
// YAW_FAR_GAIN'e doğrusal artar (eğri ve eğimi sürekli, sıçrama yok),
// ötesinde eğim YAW_FAR_GAIN.
static float yawCurve(float h) {
  const float L = YAW_LINEAR_DEG, W = YAW_BLEND_DEG, G = YAW_FAR_GAIN;
  float a = fabsf(h), v;
  if (a <= L) {
    v = a;
  } else if (a <= L + W) {
    float d = a - L;
    v = L + d + (G - 1.0f) * d * d / (2.0f * W);
  } else {
    v = L + W + (G - 1.0f) * W * 0.5f + G * (a - L - W);
  }
  return h < 0 ? -v : v;
}

static float wrap180(float a) {
  if (a > 180.0f) a -= 360.0f;
  if (a < -180.0f) a += 360.0f;
  return a;
}

void HeadTracker::begin() {
  Serial.begin(115200);
  // Debug yazıları asla bloklamasın: bir host USB portunu açıp okumayı
  // bırakınca her yazı TX zaman aşımını bekliyordu ve döngü o kadar
  // takılıyordu ki BLE raporu hiç gitmiyordu (oyunda görüş donuyordu).
  Serial.setTxTimeoutMs(0);
  delay(300);
  Serial.println();
  Serial.println(F("=== Lookie ==="));

  cal.load();

  if (!imu.begin()) {
    Serial.println(F("IMU (MPU6050) NOT found - check wiring/I2C pins!"));
  } else {
    Serial.print(F("IMU OK, magnetometer: "));

    switch (imu.magType()) {
      case MAG_QMC5883L: Serial.println(F("QMC5883L")); break;
      case MAG_HMC5883L: Serial.println(F("HMC5883L")); break;
      case MAG_QMC5883P: Serial.println(F("QMC5883P")); break;
      default: Serial.println(F("none (6DOF, yaw will drift)")); break;
    }

    if (imu.hasMag() && !cal.hasMag())
      Serial.println(F("!! Magnetometer NOT calibrated. Press 'm' to calibrate."));

    Serial.println(F("Keep device still..."));
    // Elde ya da takılıyken açılınca hiçbir pencere sabit değildir ve "en az
    // oynayan" bias birkaç °/s yanlış olabilir: görüş sürekli kayar ve
    // çalışma anındaki bias takibi (GYRO_STILL_DPS altını ister) hiç devreye
    // girmez. O durumda masada seri 'g' ile kaydedilmiş bias'a dön.
    float saved[3] = { cal.data.gyroBias[0], cal.data.gyroBias[1], cal.data.gyroBias[2] };
    bool haveSaved = saved[0] != 0 || saved[1] != 0 || saved[2] != 0;
    if (imu.calibrateGyro(2000)) {
      Serial.println(F("Gyro calibrated."));
    } else if (haveSaved) {
      for (int i = 0; i < 3; i++) cal.data.gyroBias[i] = saved[i];
      Serial.println(F("Gyro: never still, using the saved bias."));
    } else {
      Serial.println(F("Gyro: never still, using the stillest attempt."));
    }
  }

  gamepad.begin();

#if RECENTER_BTN_PIN >= 0
  pinMode(RECENTER_BTN_PIN, INPUT_PULLUP);
#endif
#if MAG_CAL_BTN_PIN >= 0
  pinMode(MAG_CAL_BTN_PIN, INPUT_PULLUP);
#endif
#if ADJUST_BTN_PIN >= 0
  pinMode(ADJUST_BTN_PIN, INPUT_PULLUP);
#endif
#if STATUS_LED_PIN >= 0
  pinMode(STATUS_LED_PIN, OUTPUT);
  setLed(false);
#endif

  imu.settle();

  autoCenter = AUTOCENTER_ENABLE;
  Serial.printf("View: offset %.3f  range %.0f deg\n", cal.data.pitchOffset, cal.data.pitchRange);
  Serial.println(F("Commands: [g]yro cal  [m]ag cal  [c]enter  [r]eset view  [x] clear cal  [s] status  [a]uto-center on/off"));
  bootMs = millis();
  lastUpdate = micros();
}

void HeadTracker::recenter() {
  autoYaw = 0;
  calmTicks = 0;

  imu.getQuat(qRef);

  // İleri = yukarı x sağ; sağ, takanın sağı olarak ayarlanan sensör
  // ekseninin (HEAD_RIGHT_AXIS) şu an dünyada gösterdiği yön.
  float e[3] = { 0, 0, 0 };
  int a = HEAD_RIGHT_AXIS;
  e[abs(a) - 1] = (a > 0) ? 1.0f : -1.0f;
  float right[3];
  qRotate(qRef, e, right);
  float fx = -right[1], fy = right[0];
  float psi = (fx * fx + fy * fy > 1e-4f) ? atan2f(fy, fx) : 0.0f;
  hRef[0] = cosf(psi * 0.5f); hRef[1] = 0; hRef[2] = 0; hRef[3] = sinf(psi * 0.5f);

  centered = true;
  // Yeni merkeze kayarak gitmek yerine yumuşatmayı orada yeniden başlat.
  fYaw.init = fPitch.init = fRoll.init = false;
  Serial.println(F("Recentered."));
}

void HeadTracker::loop() {
  handleSerial();
  handleButtons();
  serviceLed();

  // Füzyonu sabit hızda çalıştır (Madgwick sabit örnekleme süresi varsayar).
  const uint32_t period = 1000000UL / UPDATE_RATE;
  uint32_t behind = micros() - lastUpdate;
  if (behind < period) {
    // Beklerken dönmek yerine uyu: boşta görevi CPU'yu bir sonraki
    // kesmeye kadar durdurur (pil) ve çekirdeği BLE yığını kullanır.
    // FreeRTOS tick'i 1 ms, o yüzden adımı zamanında yakalamak için son
    // kısımda dön.
    if (period - behind > 2000) delay(1);
    return;
  }
  // Bloklayan bir kalibrasyondan sonra takvim saniyelerce geride kalır; o
  // adımları arka arkaya tekrar oynatmak, hiç geçmemiş bir süre boyunca
  // anlık gyro hızını entegre eder (ve bu sırada raporları durdurur). Kısa
  // takılmalar (flash yazma) yine telafi edilir.
  if (behind > 500000UL) lastUpdate += behind;
  else lastUpdate += period;

  imu.update();

  // Filtre oturduktan sonra bir kez otomatik ortala.
  if (!centered && millis() - bootMs > BOOT_CENTER_MS)
    recenter();

  // Ortalamadan beri kafa hareketi, DÜNYA eksenindeki bir dönüş olarak
  // (q * qRef^-1): sensörün montaj eğikliği sadeleşir, kulaklıkta nasıl
  // durursa dursun baş çevirmek gerçek düşey etrafında saf bir dönüş olur.
  // Euler açılarını çıkarmak ise sensör düz değilken yaw'ı pitch/roll'a
  // karıştırıyordu. Sonra ortalamadaki "ileri" yönden bakıp yaw -> pitch ->
  // roll sırasıyla ayır.
  float q[4], c[4], d[4], h[4];
  imu.getQuat(q);
  qConj(qRef, c);
  qMul(q, c, d);
  qConj(hRef, c);
  qMul(c, d, h);
  qMul(h, hRef, d);

  const float R2D = 57.29578f;
  float y = atan2f(2.0f * (d[0] * d[3] + d[1] * d[2]), 1.0f - 2.0f * (d[2] * d[2] + d[3] * d[3])) * R2D;
  float sp = 2.0f * (d[0] * d[2] - d[1] * d[3]);
  if (sp > 1.0f) sp = 1.0f;
  if (sp < -1.0f) sp = -1.0f;
  float p = asinf(sp) * R2D;
  float r = atan2f(2.0f * (d[0] * d[1] + d[2] * d[3]), 1.0f - 2.0f * (d[1] * d[1] + d[2] * d[2])) * R2D;

  // Koltuk telafisi (otomatik ortalama). Takanın altında dönen koltuk
  // (pedal, vites) tüm gövdeyi döndürür; sensör bunu doğru olarak baş
  // dönüşü diye okur: 21 dakikalık bir sürüşte dinlenme yönü dakikada
  // ~1,2° sola kaydı, çoğunlukla 1-3,6°'lik adımlarla, ve 3-7° kayınca elle
  // ortalandı. Kafa merkeze yakın dinlenirken merkezi yavaşça ona çek.
  // Görüşü dünya düşeyi etrafında döndürmek yaw -> pitch -> roll
  // ayrımında sadece yaw'ı kaydırır, pitch/roll etkilenmez.
  y = wrap180(y - autoYaw);
#if AUTOCENTER_ENABLE
  {
    float gr = sqrtf(imu.dbgGx * imu.dbgGx + imu.dbgGy * imu.dbgGy + imu.dbgGz * imu.dbgGz);
    if (gr < AUTOCENTER_MAX_DPS) { if (calmTicks < 60000) calmTicks++; }
    else calmTicks = 0;
    if (autoCenter && centered && !adjusting &&
        calmTicks >= AUTOCENTER_CALM_MS * UPDATE_RATE / 1000 && fabsf(y) < AUTOCENTER_WINDOW_DEG)
      autoYaw = wrap180(autoYaw + y * (SAMPLE_TIME / AUTOCENTER_TAU));
  }
#endif

  y = fYaw.update(y, SAMPLE_TIME);
  p = fPitch.update(p, SAMPLE_TIME);
  r = fRoll.update(r, SAMPLE_TIME);
  lastP = p; lastR = r;

  float pAxis;
  if (adjusting) {
    // Kafa ayar düğmesi gibi: başı eğmek düz bakıştaki görüşü kaydırır
    // (canlı görünür), sağ omza yatırmak (+roll) yukarı-aşağıyı daha hassas
    // yapar (küçük aralık), sol daha az.
    float off = adjOffset0 + (p - adjP0) * ADJUST_VIEW_PER_DEG;
    cal.data.pitchOffset = constrain(off, -1.0f, 1.0f);
    float rng = adjRange0 / powf(2.0f, (r - adjR0) / ADJUST_SENS_ROLL_DEG);
    cal.data.pitchRange = constrain(rng, 30.0f, 30000.0f);
    pAxis = cal.data.pitchOffset;
  } else {
    // Küçük baş eğmelerini yok say; ölü bölgeden sonra sıfırdan devam et
    // (sıçrama yok).
    float pd = p;
    if (fabsf(pd) < PITCH_DEADZONE_DEG) pd = 0;
    else pd -= (pd > 0 ? PITCH_DEADZONE_DEG : -PITCH_DEADZONE_DEG);
    pAxis = cal.data.pitchOffset + pd / cal.data.pitchRange;
  }

  // BLE'ye füzyon hızında değil REPORT_RATE'te rapor gönder: her adımda
  // bildirim göndermek BLE bağlantı aralığını aşıp yığının bildirim
  // kuyruğunu doldurabiliyor; PC canlı hareket yerine eski yönelimlerden
  // oluşan bir kuyruğu oynatıyor. Füzyon adımıyla sayılıyor: 10 ms'lik adım
  // ızgarası üstünde millis() ile zamanlamak, iki saatin yuvarlaması
  // uyuşmayınca raporu bir sonraki adıma kaydırıyordu (20 yerine 30 ms).
  static uint8_t reportDiv = 0;
  if (++reportDiv >= UPDATE_RATE / REPORT_RATE) {
    reportDiv = 0;
    if (centered) gamepad.send(yawCurve(y), pAxis, r);
  }

  // Eksen/kalibrasyon analizi için ham sensör akışı (çip ekseni):
  // D,ms,gx,gy,gz (°/s, bias çıkarılmış),ax,ay,az (m/s^2),mx,my,mz (ham mag)
  static uint8_t streamDiv = 0;
  if (rawStream) {
    if (++streamDiv >= 2) {
      streamDiv = 0;
      Serial.printf("D,%lu,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.0f,%.0f,%.0f\n", (unsigned long)millis(),
                    imu.dbgGx, imu.dbgGy, imu.dbgGz, imu.dbgAx, imu.dbgAy, imu.dbgAz,
                    imu.rawMx, imu.rawMy, imu.rawMz);
    }
    return;
  }

#if DEBUG_SERIAL
  if (millis() - lastDebug > 100) {
    lastDebug = millis();
    printStatus(y, p, r, pAxis);
  }
#endif
}

void HeadTracker::handleButtons() {
#if RECENTER_BTN_PIN >= 0
  // Bas-bırak = ortalama, bıraktıktan RECENTER_SETTLE_MS sonra; RESET_HOLD_MS
  // basılı tutmak = görüş varsayılana döner (bırakınca ortalama da yapılır).
  // Basma anında değil: buton kafanın üstünde ve basmak kafayı/cihazı ~2°
  // döndürüyordu (her elle ortalama 1,2-2,9° kayık başlıyordu); merkez, el
  // çekilip kafa durulunca alınır.
  static uint32_t pressStart = 0, releaseMs = 0;
  static bool down = false, resetDone = false, pending = false;
  const uint32_t now = millis();
  if (digitalRead(RECENTER_BTN_PIN) == LOW) {
    if (!down && now - releaseMs > 150) {  // bırakma sıçramasını yok say
      down = true; resetDone = false; pending = false;
      pressStart = now;
    } else if (down && !resetDone && now - pressStart > RESET_HOLD_MS) {
      resetDone = true;
      cal.resetView();
      cal.saveView();
      Serial.println(F("View reset to defaults."));
      blink(3);
    }
  } else if (down && now - pressStart > 50) {  // basma sıçramasını yok say
    down = false;
    releaseMs = now;
    pending = true;
  }
  if (pending && !down && now - releaseMs >= RECENTER_SETTLE_MS) {
    pending = false;
    recenter();
  }
#endif
#if ADJUST_BTN_PIN >= 0
  static uint32_t adjChange = 0;
  bool held = digitalRead(ADJUST_BTN_PIN) == LOW;
  if (held != adjusting && millis() - adjChange > 50 && centered) {  // 50 ms debounce
    adjChange = millis();
    adjusting = held;
    if (held) {
      adjP0 = lastP; adjR0 = lastR;
      adjOffset0 = cal.data.pitchOffset;
      adjRange0 = cal.data.pitchRange;
      blinkLeft = 0;
      setLed(true);
      Serial.println(F("Adjust: nod = view, tilt head = sensitivity. Release to save."));
    } else {
      cal.saveView();
      setLed(false);
      blink(1);
      Serial.printf("Saved view: offset %.3f  range %.0f deg\n", cal.data.pitchOffset, cal.data.pitchRange);
    }
  }
#endif
#if MAG_CAL_BTN_PIN >= 0
  static uint32_t lastMagPress = 0;
  if (digitalRead(MAG_CAL_BTN_PIN) == LOW && millis() - lastMagPress > 400) {
    lastMagPress = millis();
    calibrateMagAndSave();
  }
#endif
}

void HeadTracker::calibrateMagAndSave() {
  if (!imu.hasMag()) {
    Serial.println(F("No magnetometer."));
    return;
  }
  Serial.println(F("Mag cal: slowly rotate device in ALL directions for 20s..."));
  imu.calibrateMag(20000);
  cal.save();
  imu.settle();
  Serial.println(F("Mag calibration saved. Recentering."));
  recenter();
}

void HeadTracker::handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case 'g':
      Serial.println(F("Gyro cal: hold device STILL for 2s..."));
      imu.calibrateGyro(2000);
      cal.save();
      Serial.println(F("Gyro bias saved."));
      break;
    case 'm':
      calibrateMagAndSave();
      break;
    case 'c':
      recenter();
      break;
    case 'r':
      cal.resetView();
      cal.saveView();
      Serial.println(F("View reset to defaults."));
      break;
    case 'x':
      cal.clear();
      Serial.println(F("Calibration cleared. Reboot recommended."));
      break;
    case 'd':
      rawStream = !rawStream;
      break;
    case 'a':
#if AUTOCENTER_ENABLE
      autoCenter = !autoCenter;
      Serial.printf("Auto-center %s (correction now %.2f deg)\n", autoCenter ? "on" : "off", autoYaw);
#else
      Serial.println(F("Auto-center is disabled in config.h (AUTOCENTER_ENABLE 0)."));
#endif
      break;
    case 's':
      Serial.print(F("BLE connected: "));
      Serial.println(gamepad.connected() ? F("yes") : F("no"));
      break;
    default: break;
  }
}

void HeadTracker::setLed(bool on) {
#if STATUS_LED_PIN >= 0
  digitalWrite(STATUS_LED_PIN, (on ^ STATUS_LED_ACTIVE_LOW) ? HIGH : LOW);
#endif
}

// Onay olarak n kez yanıp sön (80 ms yanık / 80 ms sönük). Bloklamaz:
// eskiden delay() ile yapılıyordu ve 3 yanıp sönme döngüyü ~0,5 sn
// durduruyordu; ardından kaçan adımlar art arda tekrar oynatılıyordu.
void HeadTracker::blink(int n) {
  blinkLeft = n * 2;
  blinkAt = millis() - 80;  // ilk yanış hemen
}

void HeadTracker::serviceLed() {
  if (!blinkLeft || millis() - blinkAt < 80) return;
  blinkAt = millis();
  blinkLeft--;
  // Tek sayı kaldıysa yanık; bitince ayar modundaysa yanık kal.
  setLed(blinkLeft ? (blinkLeft & 1) : adjusting);
}

void HeadTracker::printStatus(float y, float p, float r, float pAxis) {
  Serial.print(F("Y:"));
  Serial.print(y, 1);
  Serial.print(F("\tP:"));
  Serial.print(p, 1);
  Serial.print(F("\tR:"));
  Serial.print(r, 1);
  Serial.print(F("\tPA:"));
  Serial.print(pAxis, 3);
  Serial.print(F("\tG:"));
  Serial.print(imu.dbgGx, 0);
  Serial.print(',');
  Serial.print(imu.dbgGy, 0);
  Serial.print(',');
  Serial.print(imu.dbgGz, 0);
  Serial.print(F("\tBLE:"));
  Serial.print(gamepad.connected() ? '1' : '0');
  if (imu.hasMag()) {
    Serial.print(F("\tM:"));
    Serial.print(imu.mx, 0);
    Serial.print(',');
    Serial.print(imu.my, 0);
    Serial.print(',');
    Serial.print(imu.mz, 0);
  }
  Serial.println();
}
