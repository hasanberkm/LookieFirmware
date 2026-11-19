#include <Arduino.h>
#include <Update.h>
#include "mbedtls/sha256.h"
#include "OtaUpdate.h"

OtaUpdate ota;

static mbedtls_sha256_context shaCtx;

static const uint32_t OTA_TIMEOUT_MS = 15000;  // bu kadar veri gelmezse vazgeç
static const uint32_t RESTART_DELAY_MS = 800;  // "done" bildirimi uygulamaya ulaşsın

static int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

void OtaUpdate::fail(const char* why) {
  if (Update.isRunning()) Update.abort();
  strncpy(error, why, sizeof(error) - 1);
  error[sizeof(error) - 1] = 0;
  state = FAIL;
  Serial.printf("OTA: failed (%s)\n", why);
  changed();
}

void OtaUpdate::command(const char* cmd) {
  if (strncmp(cmd, "begin ", 6) == 0) {
    if (state == RX) Update.abort();
    char hex[65] = "";
    unsigned long n = 0;
    if (sscanf(cmd + 6, "%lu %64s", &n, hex) != 2 || strlen(hex) != 64 || n == 0) {
      fail("bad begin");
      return;
    }
    for (int i = 0; i < 32; i++) {
      int hi = hexNibble(hex[i * 2]), lo = hexNibble(hex[i * 2 + 1]);
      if (hi < 0 || lo < 0) { fail("bad sha"); return; }
      expected[i] = (uint8_t)(hi << 4 | lo);
    }
    // Yeni firmware'in alana sığdığını Update.begin denetler.
    if (!Update.begin(n, U_FLASH)) {
      fail("no space");
      return;
    }
    size = n;
    received = 0;
    error[0] = 0;
    mbedtls_sha256_init(&shaCtx);
    mbedtls_sha256_starts(&shaCtx, 0);
    sha = &shaCtx;
    lastData = millis();
    state = RX;
    Serial.printf("OTA: receiving %lu bytes\n", n);
    changed();
  } else if (strcmp(cmd, "end") == 0) {
    if (state == FAIL) { changed(); return; }  // asıl hata mesajı korunsun
    if (state != RX) { fail("not started"); return; }
    if (received != size) { fail("size mismatch"); return; }
    uint8_t digest[32];
    mbedtls_sha256_finish(&shaCtx, digest);
    mbedtls_sha256_free(&shaCtx);
    sha = nullptr;
    if (memcmp(digest, expected, 32) != 0) { fail("sha mismatch"); return; }
    // end(true): imajın kendi doğrulamasını da yapar ve yeni alanı seçer.
    if (!Update.end(true)) { fail("verify failed"); return; }
    state = DONE;
    restartAt = millis() + RESTART_DELAY_MS;
    Serial.println(F("OTA: done, restarting"));
    changed();
  } else if (strcmp(cmd, "abort") == 0) {
    if (state == RX) Update.abort();
    if (sha) { mbedtls_sha256_free(&shaCtx); sha = nullptr; }
    state = IDLE;
    changed();
  }
}

void OtaUpdate::data(const uint8_t* buf, size_t len) {
  if (state != RX || len == 0) return;
  if (received + len > size) { fail("too much data"); return; }
  if (Update.write(const_cast<uint8_t*>(buf), len) != len) { fail("write failed"); return; }
  mbedtls_sha256_update(&shaCtx, buf, len);
  received = received + len;
  lastData = millis();
}

void OtaUpdate::service() {
  // İşaretli fark: lastData BLE görevinde güncellenir. Ana döngü millis()'i
  // okuduktan hemen sonra daha yeni bir lastData yazılırsa işaretsiz fark
  // eksiye düşüp çok büyük bir sayıya taşıyor ve aktarım daha ilk
  // parçalarda "zaman aşımı" ile iptal ediliyordu.
  if (state == RX && (int32_t)(millis() - lastData) > (int32_t)OTA_TIMEOUT_MS) fail("timeout");
  if (state == DONE && restartAt && (int32_t)(millis() - restartAt) >= 0) {
    restartAt = 0;
    ESP.restart();
  }
}

void OtaUpdate::status(char* out, size_t len) const {
  static const char* names[] = { "idle", "rx", "done", "error" };
  snprintf(out, len, "%s,%lu,%lu,%s", names[state], (unsigned long)received, (unsigned long)size, error);
}
