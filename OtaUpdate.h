#pragma once
#include <stdint.h>
#include <stddef.h>

// Bluetooth üzerinden firmware güncellemesi (OTA).
//
// Kart iki uygulama alanıyla bölümlenmiş (app0 / app1). Yeni firmware
// kullanılmayan alana yazılır; çalışan firmware'e dokunulmaz. Bütün dosya
// gelince boyut ve SHA-256 doğrulanır, ancak ondan sonra yeni alan bir
// sonraki açılış için seçilir. Aktarım yarıda kalırsa ya da doğrulama
// tutmazsa cihaz eski firmware'le çalışmaya devam eder.
//
// Protokol (AppLink'in OTA kontrol ve veri özellikleri, uygulama tarafı
// app/lookie_app.py DeviceLink.ota):
//   kontrol <- "begin <boyut> <sha256 hex>"   alanı hazırla
//   veri    <- ikili parçalar (yanıtlı yazma: bir parça flash'a yazılmadan
//              sonraki gelmez, ayrı akış denetimi gerekmez)
//   kontrol <- "end"                          doğrula, etkinleştir, yeniden başlat
//   kontrol <- "abort"                        vazgeç
//   kontrol -> "<durum>,<alınan>,<boyut>,<hata>" (okuma / bildirim)
//              durum: idle | rx | done | error

class OtaUpdate {
public:
  // BLE görevinden çağrılır.
  void command(const char* cmd);
  void data(const uint8_t* buf, size_t len);
  // Ana döngüden çağrılır: zaman aşımı ve başarıdan sonra yeniden başlatma.
  void service();

  bool active() const { return state == RX; }
  // "<durum>,<alınan>,<boyut>,<hata>"
  void status(char* out, size_t len) const;

  // Durum değişince çağrılır (AppLink bildirim gönderir).
  void (*onChange)() = nullptr;

private:
  enum State : uint8_t { IDLE, RX, DONE, FAIL };
  void fail(const char* why);
  void changed() { if (onChange) onChange(); }

  volatile State state = IDLE;
  uint32_t size = 0;
  volatile uint32_t received = 0;
  uint8_t expected[32] = { 0 };
  char error[24] = "";
  volatile uint32_t lastData = 0;
  volatile uint32_t restartAt = 0;
  void* sha = nullptr;  // mbedtls_sha256_context (başlıkta mbedtls'e bağımlılık olmasın)
};

extern OtaUpdate ota;
