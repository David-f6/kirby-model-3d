#include "codeqr.h"
#include <qrcode.h>
#include <string.h>

static Qr *destination;

static void recopier(esp_qrcode_handle_t q) {
  const int n = esp_qrcode_get_size(q);
  if (n > 41) return;
  for (int y = 0; y < n; ++y)
    for (int x = 0; x < n; ++x)
      if (esp_qrcode_get_module(q, x, y)) destination->lignes[y][x / 32] |= 1u << (x % 32);
  destination->cote = n;
}

void genererQr(Qr &qr, const char *texte) {
  qr = Qr();
  destination = &qr;
  esp_qrcode_config_t c = {recopier, 6, ESP_QRCODE_ECC_LOW};
  if (esp_qrcode_generate(&c, texte) != ESP_OK) qr.cote = 0;
}
