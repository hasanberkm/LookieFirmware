#pragma once

// ESP32-BLE-Gamepad kütüphanesini sarar. Kafa açılarını (derece, ortalama
// referansına göre) gamepad eksenlerine eşleyip gönderir:
//   yaw   -> RX  (sağa / sola bak)
//   pitch -> RY  (yukarı / aşağı bak)
//   roll  -> RZ  (kafa yatırma, isteğe bağlı: SEND_ROLL)
// Oyunda "sağa/sola bak" ve "yukarı/aşağı bak"ı bu eksenlere bağla.

class BleGamepadManager {
public:
  void begin();
  bool connected();

  // yaw oyundaki bakış açısı (eğri uygulanmış), roll kafa açısı; ikisi de
  // merkeze göre derece. pitch zaten eksen değeri (-1..1, ofset
  // ve hassasiyet HeadTracker sınıfında uygulanmış).
  void send(float yaw, float pitchAxis, float roll);
};

extern BleGamepadManager gamepad;
