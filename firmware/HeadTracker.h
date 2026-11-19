#pragma once
#include <stdint.h>

// Lookie'nin üst seviye yapıştırıcısı: IMU'yu sabit hızda çalıştırır, ortalama
// referansını tutar, açıları BLE gamepad'e akıtır ve kalibrasyonu seri menü
// ya da fiziksel butonlar üzerinden sunar (PC gerekmez).

class HeadTracker {
public:
  void begin();
  void loop();

  // O anki yönelimi yeni "ileri" olarak alır.
  void recenter();

private:
  void handleSerial();
  void handleButtons();
  void calibrateMagAndSave();  // bloklayan 20 sn mag kalibrasyonu (seri 'm' ve buton)
  void printStatus(float y, float p, float r, float pAxis);
  void setLed(bool on);
  void blink(int n);           // n kez yanıp sön (bloklamaz, serviceLed sürer)
  void handleApp();            // Windows uygulamasından gelen komutlar
  void handleCommand(const char* cmd);
  void serviceLed();

  // Son ortalamadaki yönelim ve o anki "ileri" yönü: dünya X'ini takanın
  // ilerisine çeviren, sadece düşey eksen etrafındaki bir yön dönüşü.
  float qRef[4] = { 1, 0, 0, 0 };
  float hRef[4] = { 1, 0, 0, 0 };
  bool  centered = false;
  // Son yumuşatılmış göreli pitch/roll (derece) ve ayar modunun başlangıç
  // durumu.
  float lastP = 0, lastR = 0;
  // Koltuk telafisi: görüşten çıkarılan dünya-yaw düzeltmesi (derece);
  // kafanın dinlendiği yöne doğru çekilir (ayarlar Settings'te).
  float    autoYaw = 0;
  uint16_t calmTicks = 0;
  bool  adjusting = false;
  float adjP0 = 0, adjR0 = 0, adjOffset0 = 0, adjRange0 = 0;
  // Bloklamayan LED yanıp sönmesi: kalan yarım periyot sayısı ve zamanı.
  uint8_t  blinkLeft = 0;
  uint32_t blinkAt = 0;
  uint32_t bootMs = 0;
  uint32_t lastUpdate = 0;
  uint32_t lastDebug = 0;
  bool rawStream = false;  // seri 'd': 50 Hz ham gyro/ivme/mag satırları
};

extern HeadTracker tracker;
