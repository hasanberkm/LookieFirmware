#pragma once
#include <stdint.h>
#include <Adafruit_QMC5883P.h>

// MPU6050'yi (ivme + gyro) ve kart üstü manyetometreyi (QMC5883L, QMC5883P
// ya da HMC5883L) okur, gyro + ivmeyi Madgwick 6DOF filtresiyle birleştirir
// ve mutlak kafa yönelimini quaternion olarak verir.

enum MagType { MAG_NONE, MAG_QMC5883L, MAG_HMC5883L, MAG_QMC5883P };

// Madgwick 6DOF (gyro + ivme) filtresi: Arduino MadgwickAHRS kütüphanesinin
// updateIMU()'su; quaternion doğrudan okunabilsin diye burada. Kütüphane
// onu gizli tutuyordu; bu yüzden her adımda Euler açılarından yeniden
// kurulup (3 ters trigonometri + 6 sin/cos, FPU'suz ESP32-C3'te hepsi
// yazılımla) hemen ardından tekrar açılara çevriliyordu.
struct Madgwick6 {
  float q0 = 1, q1 = 0, q2 = 0, q3 = 0;  // sensör -> dünya
  // Gyro °/s, ivme herhangi bir birimde; SAMPLE_TIME'lık tek adım.
  void update(float gx, float gy, float gz, float ax, float ay, float az);
};

class IMU {
public:
  bool begin();
  void update();

  // Birim quaternion (w,x,y,z) olarak yönelim, sensör -> dünya, dünya Z yukarı.
  void getQuat(float q[4]);

  // Bloklar: sabit bir örneğin ortalamasını alır ve filtreyi onun üzerinde
  // çalıştırarak hemen oturmasını sağlar (config.h'te SETTLE_ITERATIONS).
  void settle();

  MagType magType() { return mag; }
  bool    hasMag()  { return mag != MAG_NONE; }

  // Bloklayan kalibrasyon yardımcıları (seri menüden).
  // Gyro için cihaz tamamen sabit dursun; mag için her yöne ("8" çizerek)
  // döndürülsün. calibrateGyro sabit bir pencere bulunursa true döner
  // (bias güvenilir).
  bool calibrateGyro(uint16_t ms = 2000);
  void calibrateMag(uint16_t ms = 20000);

  // Son (kalibre edilmiş) manyetometre örneği, debug/ayar için.
  float mx = 0, my = 0, mz = 0;

  // Son bias'ı çıkarılmış gyro hızları (°/s), IMU_MAP montaj haritasından
  // ÖNCE - IMU_MAP_X/Y/Z'yi deneyerek bulmak için (config.h): belli bir baş
  // hareketinde hangisi fırlıyorsa o hareketin gerçekten döndüğü ham eksen
  // odur, hiçbir kütüphane kabulüne bağlı değildir.
  float dbgGx = 0, dbgGy = 0, dbgGz = 0;
  // Son güncellemenin çip eksenindeki ivmesi (m/s^2) ve ham mag'i (çip
  // eksenleri, kalibrasyonsuz); seri 'd' ham akışı için.
  float dbgAx = 0, dbgAy = 0, dbgAz = 0, rawMx = 0, rawMy = 0, rawMz = 0;

private:
  bool  readMag(float& x, float& y, float& z);   // eşlenmiş + kalibre edilmiş
  bool  readMagRaw(float& x, float& y, float& z); // çip eksenleri, kalibrasyonsuz
  void  trackGyroBias(float gx, float gy, float gz);

  // İvme + gyro'nun tek seferde okunması: g °/s, a m/s^2, çip ekseni,
  // kalibrasyonsuz. I2C hatasında false (g/a'ya dokunulmaz).
  bool  readMpu(float g[3], float a[3]);

  Madgwick6 filter;
  MagType   mag = MAG_NONE;
  float accScale = 0, gyroScale = 0;  // ham LSB -> m/s^2, °/s

  int   stillTicks = 0;
  // Bias takibi: GYRO_DESK_DPS altında ardışık adımlar, açılıştan beri adım.
  int   deskTicks = 0, upTicks = 0;
  // 6DOF filtrenin üstüne uygulanan dünya-Z yön düzeltmesi (radyan); mag
  // yönüne doğru yavaşça çekilir. Bkz. MAG_YAW_TAU.
  float yawCorr = 0, magNorm = 0;
  bool  magInit = false;
  void  magYawCorrect(float gx, float gy, float gz, float mx, float my, float mz);
};

extern IMU imu;
