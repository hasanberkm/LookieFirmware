#include <Arduino.h>
#include <math.h>
#include "IMU.h"
#include "config.h"
#include "Calibration.h"

#include <Wire.h>
#include <Adafruit_MPU6050.h>

Adafruit_MPU6050 mpu;
static Adafruit_QMC5883P qmcP;
IMU imu;

// ---------------------------------------------------------------------------
// I2C adresleri
// ---------------------------------------------------------------------------
static const uint8_t MPU_ADDR   = 0x68;
static const uint8_t QMC_ADDR   = 0x0D;
static const uint8_t HMC_ADDR   = 0x1E;
static const uint8_t QMC_P_ADDR = 0x2C;  // QMC5883P (QMC5883L'nin yeni halefi)

// ---------------------------------------------------------------------------
// Düşük seviye I2C yardımcıları
// ---------------------------------------------------------------------------
static void writeReg(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// Eksen haritası (MAG_MAP_* / IMU_MAP_*): bir çıkış ekseni için işaretli
// kaynak ekseni seç.
static float pickAxis(int map, float x, float y, float z) {
  switch (map) {
    case  1: return  x;  case -1: return -x;
    case  2: return  y;  case -2: return -y;
    case  3: return  z;  case -3: return -z;
  }
  return 0;
}

// ---------------------------------------------------------------------------
// Füzyon (Arduino MadgwickAHRS updateIMU, (c) SOH Madgwick, GPL)
// ---------------------------------------------------------------------------
static float invSqrt(float x) {
  float halfx = 0.5f * x;
  union { float f; uint32_t i; } u = { x };
  u.i = 0x5f3759df - (u.i >> 1);
  float y = u.f;
  y = y * (1.5f - (halfx * y * y));
  y = y * (1.5f - (halfx * y * y));
  return y;
}

void Madgwick6::update(float gx, float gy, float gz, float ax, float ay, float az) {
  float recipNorm;
  float s0, s1, s2, s3;
  float qDot1, qDot2, qDot3, qDot4;
  float _2q0, _2q1, _2q2, _2q3, _4q0, _4q1, _4q2, _8q1, _8q2, q0q0, q1q1, q2q2, q3q3;

  // °/s -> rad/s
  gx *= 0.0174533f;
  gy *= 0.0174533f;
  gz *= 0.0174533f;

  // Gyro'dan quaternion'ın değişim hızı
  qDot1 = 0.5f * (-q1 * gx - q2 * gy - q3 * gz);
  qDot2 = 0.5f * (q0 * gx + q2 * gz - q3 * gy);
  qDot3 = 0.5f * (q0 * gy - q1 * gz + q3 * gx);
  qDot4 = 0.5f * (q0 * gz + q1 * gy - q2 * gx);

  // İvme geri beslemesi sadece ölçüm geçerliyse (NaN'ı önler)
  if (!((ax == 0.0f) && (ay == 0.0f) && (az == 0.0f))) {
    recipNorm = invSqrt(ax * ax + ay * ay + az * az);
    ax *= recipNorm;
    ay *= recipNorm;
    az *= recipNorm;

    _2q0 = 2.0f * q0;
    _2q1 = 2.0f * q1;
    _2q2 = 2.0f * q2;
    _2q3 = 2.0f * q3;
    _4q0 = 4.0f * q0;
    _4q1 = 4.0f * q1;
    _4q2 = 4.0f * q2;
    _8q1 = 8.0f * q1;
    _8q2 = 8.0f * q2;
    q0q0 = q0 * q0;
    q1q1 = q1 * q1;
    q2q2 = q2 * q2;
    q3q3 = q3 * q3;

    // Gradyan inişi düzeltme adımı
    s0 = _4q0 * q2q2 + _2q2 * ax + _4q0 * q1q1 - _2q1 * ay;
    s1 = _4q1 * q3q3 - _2q3 * ax + 4.0f * q0q0 * q1 - _2q0 * ay - _4q1 + _8q1 * q1q1 + _8q1 * q2q2 + _4q1 * az;
    s2 = 4.0f * q0q0 * q2 + _2q0 * ax + _4q2 * q3q3 - _2q3 * ay - _4q2 + _8q2 * q1q1 + _8q2 * q2q2 + _4q2 * az;
    s3 = 4.0f * q1q1 * q3 - _2q1 * ax + 4.0f * q2q2 * q3 - _2q2 * ay;
    recipNorm = invSqrt(s0 * s0 + s1 * s1 + s2 * s2 + s3 * s3);
    s0 *= recipNorm;
    s1 *= recipNorm;
    s2 *= recipNorm;
    s3 *= recipNorm;

    qDot1 -= MADGWICK_BETA * s0;
    qDot2 -= MADGWICK_BETA * s1;
    qDot3 -= MADGWICK_BETA * s2;
    qDot4 -= MADGWICK_BETA * s3;
  }

  // Entegre et ve yeniden normalize et
  q0 += qDot1 * SAMPLE_TIME;
  q1 += qDot2 * SAMPLE_TIME;
  q2 += qDot3 * SAMPLE_TIME;
  q3 += qDot4 * SAMPLE_TIME;
  recipNorm = invSqrt(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
  q0 *= recipNorm;
  q1 *= recipNorm;
  q2 *= recipNorm;
  q3 *= recipNorm;
}

// ---------------------------------------------------------------------------
// begin
// ---------------------------------------------------------------------------
bool IMU::begin() {
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(I2C_FREQ);

  if (!mpu.begin(MPU_ADDR, &Wire))
    return false;

  mpu.setAccelerometerRange(ACCEL_RANGE);
  mpu.setGyroRange(GYRO_RANGE);
  mpu.setFilterBandwidth(FILTER_BANDWIDTH);

  // Ham LSB -> birim; az önce ayarlanan aralıklarla sabit (bkz. readMpu).
  switch (ACCEL_RANGE) {
    case MPU6050_RANGE_2_G:  accScale = 9.80665f / 16384.0f; break;
    case MPU6050_RANGE_4_G:  accScale = 9.80665f / 8192.0f;  break;
    case MPU6050_RANGE_8_G:  accScale = 9.80665f / 4096.0f;  break;
    default:                 accScale = 9.80665f / 2048.0f;  break;
  }
  switch (GYRO_RANGE) {
    case MPU6050_RANGE_250_DEG:  gyroScale = 1.0f / 131.0f; break;
    case MPU6050_RANGE_500_DEG:  gyroScale = 1.0f / 65.5f;  break;
    case MPU6050_RANGE_1000_DEG: gyroScale = 1.0f / 32.8f;  break;
    default:                     gyroScale = 1.0f / 16.4f;  break;
  }

  // GY-87: mag + barometre MPU'nun yardımcı I2C hattında. Ana hatta
  // görünsünler diye BYPASS'ı aç (INT_PIN_CFG bit1). MPU'nun I2C master
  // olarak çalışmadığından emin ol (USER_CTRL bit5 = 0).
  writeReg(MPU_ADDR, 0x6A, 0x00);  // USER_CTRL: I2C master kapalı
  writeReg(MPU_ADDR, 0x37, 0x02);  // INT_PIN_CFG: BYPASS_EN = 1
  delay(10);

#if USE_MAG
  if (i2cPresent(QMC_ADDR)) {
    mag = MAG_QMC5883L;
    writeReg(QMC_ADDR, 0x0B, 0x01);  // SET/RESET periyodu
    // 0x1D = OSR512 | RNG 8G | ODR 200Hz | sürekli
    writeReg(QMC_ADDR, 0x09, 0x1D);
  } else if (i2cPresent(HMC_ADDR)) {
    mag = MAG_HMC5883L;
    writeReg(HMC_ADDR, 0x00, 0x70);  // 8 örnek ortalama, 15 Hz, normal
    writeReg(HMC_ADDR, 0x01, 0x20);  // kazanç
    writeReg(HMC_ADDR, 0x02, 0x00);  // sürekli ölçüm
  } else if (i2cPresent(QMC_P_ADDR) && qmcP.begin(QMC_P_ADDR, &Wire)) {
    mag = MAG_QMC5883P;
    qmcP.setSetResetMode(QMC5883P_SETRESET_ON);
    qmcP.setRange(QMC5883P_RANGE_8G);
    qmcP.setOSR(QMC5883P_OSR_8);      // en çok oversampling = en az gürültü
    qmcP.setODR(QMC5883P_ODR_100HZ);  // UPDATE_RATE ile aynı, daha hızlısı gereksiz
    qmcP.setMode(QMC5883P_MODE_CONTINUOUS);
  } else {
    mag = MAG_NONE;
    // MPU6050 bypass açıkken bile bilinen mag adreslerinden hiçbiri cevap
    // vermedi. Tüm hattı tara; kötü bir bypass/lehim, sessiz ve açıklamasız
    // bir "none" yerine "kimse cevap vermiyor" olarak görünsün.
    Serial.println(F("Mag not found at 0x0D/0x1E/0x2C, scanning I2C bus:"));
    for (uint8_t addr = 1; addr < 127; addr++) {
      if (i2cPresent(addr)) {
        Serial.print(F("  found 0x"));
        Serial.println(addr, HEX);
      }
    }
  }
#else
  mag = MAG_NONE;
#endif

  return true;
}

// ---------------------------------------------------------------------------
// MPU6050 okuma
// ---------------------------------------------------------------------------
// Adafruit getEvent() her örnekte ivme ve gyro aralık register'larını da
// yeniden okuyor (1 yerine 3 I2C işlemi) ve gyro'yu bizim geri çevirmemiz
// için rad/s'ye çeviriyor. 14 veri baytını doğrudan oku.
bool IMU::readMpu(float g[3], float a[3]) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);  // ACCEL_XOUT_H: ivme(6) sıcaklık(2) gyro(6), big-endian
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_ADDR, 14) != 14) return false;
  uint8_t b[14];
  Wire.readBytes(b, 14);
  for (int i = 0; i < 3; i++) {
    a[i] = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]) * accScale;
    g[i] = (int16_t)((b[8 + 2 * i] << 8) | b[9 + 2 * i]) * gyroScale;
  }
  return true;
}

// ---------------------------------------------------------------------------
// Manyetometre okuma
// ---------------------------------------------------------------------------
bool IMU::readMagRaw(float& x, float& y, float& z) {
  if (mag == MAG_QMC5883L) {
    Wire.beginTransmission(QMC_ADDR);
    Wire.write(0x00);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)QMC_ADDR, 6) != 6) return false;
    int16_t rx = Wire.read() | (Wire.read() << 8);   // little-endian
    int16_t ry = Wire.read() | (Wire.read() << 8);
    int16_t rz = Wire.read() | (Wire.read() << 8);
    x = rx; y = ry; z = rz;
    return true;
  }
  if (mag == MAG_HMC5883L) {
    Wire.beginTransmission(HMC_ADDR);
    Wire.write(0x03);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)HMC_ADDR, 6) != 6) return false;
    int16_t rx = (Wire.read() << 8) | Wire.read();   // big-endian, sıra X,Z,Y
    int16_t rz = (Wire.read() << 8) | Wire.read();
    int16_t ry = (Wire.read() << 8) | Wire.read();
    x = rx; y = ry; z = rz;
    return true;
  }
  if (mag == MAG_QMC5883P) {
    int16_t rx, ry, rz;
    if (!qmcP.getRawMagnetic(&rx, &ry, &rz)) return false;
    x = rx; y = ry; z = rz;
    return true;
  }
  return false;
}

bool IMU::readMag(float& x, float& y, float& z) {
  float rx, ry, rz;
  if (!readMagRaw(rx, ry, rz)) return false;
  rawMx = rx; rawMy = ry; rawMz = rz;

  // Çip eksenlerini MPU ivme/gyro eksenine eşle.
  float ax = pickAxis(MAG_MAP_X, rx, ry, rz);
  float ay = pickAxis(MAG_MAP_Y, rx, ry, rz);
  float az = pickAxis(MAG_MAP_Z, rx, ry, rz);

  // Hard/soft iron'u çıkar.
  cal.applyMag(ax, ay, az);
  x = ax; y = ay; z = az;
  return true;
}

// ---------------------------------------------------------------------------
// update: sensörleri oku -> birleştir
// ---------------------------------------------------------------------------
void IMU::update() {
  // I2C hatasında filtreye çöp vermek yerine önceki yönelimi koru.
  float g[3], a[3];
  if (!readMpu(g, a)) return;

  // Gyro bias'ını çıkar (°/s).
  float gx = g[0], gy = g[1], gz = g[2];
  cal.applyGyro(gx, gy, gz);
  trackGyroBias(gx, gy, gz);
  dbgGx = gx; dbgGy = gy; dbgGz = gz;

  float ax = a[0], ay = a[1], az = a[2];
  dbgAx = ax; dbgAy = ay; dbgAz = az;

  // Kalibre edilmiş ivme/gyro'yu (ve aşağıda mag'i) çipin fiziksel montaj
  // yönünden yaw/pitch/roll hesabının beklediği kafa eksenine döndür.
  // Bkz. config.h'te IMU_MAP_*.
  float hgx = pickAxis(IMU_MAP_X, gx, gy, gz);
  float hgy = pickAxis(IMU_MAP_Y, gx, gy, gz);
  float hgz = pickAxis(IMU_MAP_Z, gx, gy, gz);
  float hax = pickAxis(IMU_MAP_X, ax, ay, az);
  float hay = pickAxis(IMU_MAP_Y, ax, ay, az);
  float haz = pickAxis(IMU_MAP_Z, ax, ay, az);

  filter.update(hgx, hgy, hgz, hax, hay, haz);

  if (mag != MAG_NONE && cal.hasMag() && readMag(mx, my, mz)) {
    float hmx = pickAxis(IMU_MAP_X, mx, my, mz);
    float hmy = pickAxis(IMU_MAP_Y, mx, my, mz);
    float hmz = pickAxis(IMU_MAP_Z, mx, my, mz);
    magYawCorrect(hgx, hgy, hgz, hmx, hmy, hmz);
  }
}

// Sensör bir süre sabit kaldığında gyro bias'ını kalan okumaya doğru biraz
// kaydır; böylece hafif yanlış bir açılış bias'ı (ya da sıcaklık kayması)
// 6DOF yaw'ı kaydırmayı bırakır. Hızların ayrıntısı config.h'te (Gyro bias).
void IMU::trackGyroBias(float gx, float gy, float gz) {
  if (upTicks < GYRO_BIAS_BOOT_S * UPDATE_RATE) upTicks++;
  float m = fmaxf(fabsf(gx), fmaxf(fabsf(gy), fabsf(gz)));
  if (m < GYRO_DESK_DPS) { if (deskTicks < UPDATE_RATE) deskTicks++; }
  else deskTicks = 0;

  if (m < GYRO_STILL_DPS) {
    if (stillTicks < UPDATE_RATE / 2) { stillTicks++; return; }
    // Hızlı oran sadece yavaş bir baş dönüşü olamayacaksa (bkz. config.h).
    bool fast = deskTicks >= UPDATE_RATE || upTicks < GYRO_BIAS_BOOT_S * UPDATE_RATE;
    float k = fast ? GYRO_BIAS_RATE : GYRO_BIAS_RATE_WORN;
    cal.data.gyroBias[0] += k * gx;
    cal.data.gyroBias[1] += k * gy;
    cal.data.gyroBias[2] += k * gz;
  } else {
    stillTicks = 0;
  }
}

// Mag'den yavaş yön düzeltmesi. Tam 9DOF Madgwick (sabit beta 0.1) yönü
// saniyeler içinde mag'e çekiyordu; her mag hatası, tutulan bir baş
// dönüşünden sonra görüşün geri kayması olarak görünüyordu.
void IMU::magYawCorrect(float gx, float gy, float gz, float mx, float my, float mz) {
  float n = sqrtf(mx * mx + my * my + mz * mz);
  if (n < 1e-3f) return;
  if (!magInit) magNorm = n;
  else magNorm += 0.002f * (n - magNorm);

  // Dünya eksenindeki mag (mevcut düzeltme uygulanmış).
  float q[4];
  getQuat(q);
  float ux = q[1], uy = q[2], uz = q[3], w = q[0];
  float tx = 2 * (uy * mz - uz * my), ty = 2 * (uz * mx - ux * mz), tz = 2 * (ux * my - uy * mx);
  float wx = mx + w * tx + (uy * tz - uz * ty);
  float wy = my + w * ty + (uz * tx - ux * tz);
  if (wx * wx + wy * wy < 1e-6f) return;
  float e = atan2f(wy, wx);  // dünya +X'e göre yön hatası

  if (!magInit) {
    yawCorr -= e;  // settle() sonrası ilk örnek: doğrudan atla
    magInit = true;
  } else {
    float rate = sqrtf(gx * gx + gy * gy + gz * gz);
    if (rate > MAG_GATE_DPS || fabsf(n / magNorm - 1.0f) > MAG_GATE_NORM) return;
    yawCorr -= e * (SAMPLE_TIME / MAG_YAW_TAU);
  }
  if (yawCorr > PI) yawCorr -= 2 * PI;
  if (yawCorr < -PI) yawCorr += 2 * PI;
}

void IMU::getQuat(float q[4]) {
  q[0] = filter.q0; q[1] = filter.q1; q[2] = filter.q2; q[3] = filter.q3;
  if (yawCorr == 0.0f) return;  // USE_MAG 0 iken hep böyle

  // Mag yön düzeltmesini uygula: dünya Z etrafında döndür (qz * q).
  float cz = cosf(yawCorr * 0.5f), sz = sinf(yawCorr * 0.5f);
  float w0 = q[0], x0 = q[1], y0 = q[2], z0 = q[3];
  q[0] = cz * w0 - sz * z0;
  q[1] = cz * x0 - sz * y0;
  q[2] = cz * y0 + sz * x0;
  q[3] = cz * z0 + sz * w0;
}

void IMU::settle() {
  // Kafa ekseninde ~0,5 sn'lik ivmenin (ve mag'in) ortalamasını al.
  float sa[3] = { 0, 0, 0 }, sm[3] = { 0, 0, 0 };
  int na = 0, nm = 0;
  for (int i = 0; i < 50; i++) {
    float g[3], a[3];
    if (readMpu(g, a)) {
      sa[0] += pickAxis(IMU_MAP_X, a[0], a[1], a[2]);
      sa[1] += pickAxis(IMU_MAP_Y, a[0], a[1], a[2]);
      sa[2] += pickAxis(IMU_MAP_Z, a[0], a[1], a[2]);
      na++;
    }
    if (mag != MAG_NONE && cal.hasMag() && readMag(mx, my, mz)) {
      sm[0] += pickAxis(IMU_MAP_X, mx, my, mz);
      sm[1] += pickAxis(IMU_MAP_Y, mx, my, mz);
      sm[2] += pickAxis(IMU_MAP_Z, mx, my, mz);
      nm++;
    }
    delay(10);
  }
  if (!na) return;  // MPU cevap vermiyor
  for (int i = 0; i < 3; i++) sa[i] /= na;
  if (nm) for (int i = 0; i < 3; i++) sm[i] /= nm;

  // Gyro sıfır: her geçiş sadece ivme/mag düzeltme adımını uygular.
  for (int i = 0; i < SETTLE_ITERATIONS; i++) {
    filter.update(0, 0, 0, sa[0], sa[1], sa[2]);
  }
  // Yön: bir sonraki güncellemede mag'e atla (bkz. magYawCorrect).
  magInit = false;
}

// ---------------------------------------------------------------------------
// Kalibrasyon rutinleri
// ---------------------------------------------------------------------------
bool IMU::calibrateGyro(uint16_t ms) {
  // USE_MAG=0 iken yaw saf gyro entegrasyonudur; kafa hareket ederken
  // ölçülmüş bir bias (ör. takılıyken yeniden başlatma) görüşün sürekli
  // kaymasına dönüşür. Pencere gerçekten sabit olana kadar tekrar dene;
  // hiç olmazsa en sabit denemeyi tut.
  float bestVar = 1e9f;
  for (int attempt = 0; attempt < GYRO_CAL_TRIES; attempt++) {
    const uint32_t t0 = millis();
    double s[3] = { 0, 0, 0 }, ss[3] = { 0, 0, 0 };
    uint32_t n = 0;
    while (millis() - t0 < ms) {
      float v[3], a[3];
      if (readMpu(v, a)) {
        for (int i = 0; i < 3; i++) { s[i] += v[i]; ss[i] += v[i] * v[i]; }
        n++;
      }
      delay(2);
    }
    if (!n) return false;
    float var = 0;
    for (int i = 0; i < 3; i++) {
      double m = s[i] / n;
      var += ss[i] / n - m * m;
    }
    if (var < bestVar) {
      bestVar = var;
      for (int i = 0; i < 3; i++) cal.data.gyroBias[i] = s[i] / n;
    }
    if (var < GYRO_STILL_VAR) return true;
    Serial.println(F("Gyro cal: moving, retrying - keep the device still"));
  }
  return false;
}

// n x n doğrusal sistemi yerinde çöz (Gauss eliminasyonu, kısmi
// pivotlama). Tekilse false döner.
static bool solveLinear(double A[6][7], int n, double out[6]) {
  for (int c = 0; c < n; c++) {
    int piv = c;
    for (int r = c + 1; r < n; r++)
      if (fabs(A[r][c]) > fabs(A[piv][c])) piv = r;
    if (fabs(A[piv][c]) < 1e-12) return false;
    if (piv != c)
      for (int k = 0; k <= n; k++) { double t = A[c][k]; A[c][k] = A[piv][k]; A[piv][k] = t; }
    for (int r = 0; r < n; r++) {
      if (r == c) continue;
      double f = A[r][c] / A[c][c];
      for (int k = c; k <= n; k++) A[r][k] -= f * A[c][k];
    }
  }
  for (int i = 0; i < n; i++) out[i] = A[i][n] / A[i][i];
  return true;
}

void IMU::calibrateMag(uint16_t ms) {
  if (mag == MAG_NONE) return;

  // En küçük kareler, eksen hizalı elipsoid uydurma
  //   x^2 + B y^2 + C z^2 + D x + E y + F z + G = 0
  // ("= 1" biçimi orijinden geçen bir elipsoidi gösteremez; ilk, sabit
  // örneklere göre merkezlemek orijini tam üstüne koyar), 6x6 normal
  // denklemler olarak biriktirilir (örnek tamponu yok). Eski min/max
  // kutusunun aksine her eksenin iki uca kadar süpürülmesini gerektirmez:
  // bu kartta 30 sn elle döndürme kutuda %20 alan şiddeti sapması verdi
  // (onlarca derece yön hatası, baş dönüşünden sonra görüş kaydı), elipsoid
  // %5. Kareler iyi koşullu kalsın diye değerler önce merkezlenir. Uydurma
  // başarısız olursa kutuya düşer.
  float mn[3] = { 1e9f, 1e9f, 1e9f };
  float mx3[3] = { -1e9f, -1e9f, -1e9f };
  static float buf[3][64];  // biriktirmeden önce merkezlemek için ilk örnekler
  double N[6][7];
  memset(N, 0, sizeof(N));
  float ctr[3] = { 0, 0, 0 };
  int count = 0;
  auto accum = [&](float x, float y, float z) {
    double p[3] = { (x - ctr[0]) / 1000.0, (y - ctr[1]) / 1000.0, (z - ctr[2]) / 1000.0 };
    double row[6] = { p[1] * p[1], p[2] * p[2], p[0], p[1], p[2], 1.0 };
    double tgt = -p[0] * p[0];
    for (int i = 0; i < 6; i++) {
      N[i][6] += row[i] * tgt;
      for (int j = 0; j < 6; j++) N[i][j] += row[i] * row[j];
    }
  };

  const uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    float rx, ry, rz;
    if (readMagRaw(rx, ry, rz)) {
      float v[3] = {
        pickAxis(MAG_MAP_X, rx, ry, rz),
        pickAxis(MAG_MAP_Y, rx, ry, rz),
        pickAxis(MAG_MAP_Z, rx, ry, rz)
      };
      for (int i = 0; i < 3; i++) {
        if (v[i] < mn[i]) mn[i] = v[i];
        if (v[i] > mx3[i]) mx3[i] = v[i];
      }
      if (count < 64) {
        for (int i = 0; i < 3; i++) buf[i][count] = v[i];
        if (count == 63)
          for (int i = 0; i < 3; i++) {
            double sum = 0;
            for (int k = 0; k < 64; k++) sum += buf[i][k];
            ctr[i] = sum / 64;
          }
      }
      if (count == 63)
        for (int k = 0; k < 64; k++) accum(buf[0][k], buf[1][k], buf[2][k]);
      else if (count > 63)
        accum(v[0], v[1], v[2]);
      count++;
    }
    delay(10);
  }

  // Kutu sonucu (yedek).
  float off[3], rad[3];
  for (int i = 0; i < 3; i++) {
    off[i] = (mx3[i] + mn[i]) * 0.5f;
    rad[i] = (mx3[i] - mn[i]) * 0.5f;
  }

  double sol[6];
  bool ok = count > 200 && solveLinear(N, 6, sol);
  if (ok) {
    double B = sol[0], C = sol[1];
    if (B > 0 && C > 0) {
      double o[3] = { -sol[2] / 2, -sol[3] / (2 * B), -sol[4] / (2 * C) };
      double g = o[0] * o[0] + B * o[1] * o[1] + C * o[2] * o[2] - sol[5];
      if (g > 0) {
        double r[3] = { sqrt(g), sqrt(g / B), sqrt(g / C) };
        for (int i = 0; i < 3; i++) {
          off[i] = ctr[i] + o[i] * 1000.0;
          rad[i] = r[i] * 1000.0;
        }
      } else ok = false;
    } else ok = false;
  }
  Serial.printf("Mag cal (%s, %d samples): offset %.0f %.0f %.0f  radius %.0f %.0f %.0f\n",
                ok ? "ellipsoid" : "box fallback", count, off[0], off[1], off[2], rad[0], rad[1], rad[2]);

  float avgRad = (rad[0] + rad[1] + rad[2]) / 3.0f;
  for (int i = 0; i < 3; i++) {
    cal.data.magOffset[i] = off[i];
    cal.data.magScale[i]  = (rad[i] > 1.0f) ? (avgRad / rad[i]) : 1.0f;
  }
  cal.data.magValid = true;
}
