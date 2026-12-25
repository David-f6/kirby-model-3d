#include "pochette.h"
#include <Arduino.h>
#include <esp32s3/rom/tjpgd.h>  // décodeur JPEG déjà présent dans la puce

struct Decodage {
  const uint8_t *p, *fin;
  uint8_t *rvb;  // image entière, 3 octets par pixel
  int largeur;
};

static UINT lire(JDEC *j, BYTE *tampon, UINT n) {
  Decodage &d = *(Decodage *)j->device;
  n = min<size_t>(n, d.fin - d.p);
  if (tampon) memcpy(tampon, d.p, n);
  d.p += n;
  return n;
}

static UINT ecrire(JDEC *j, void *pixels, JRECT *r) {
  Decodage &d = *(Decodage *)j->device;
  const uint8_t *s = (const uint8_t *)pixels;
  const int n = (r->right - r->left + 1) * 3;
  for (int y = r->top; y <= r->bottom; ++y, s += n) memcpy(d.rvb + (y * d.largeur + r->left) * 3, s, n);
  return 1;
}

bool decoderPochette(const uint8_t *jpeg, size_t taille, uint16_t *sortie, int cote) {
  constexpr size_t TRAVAIL = 4096;
  void *travail = malloc(TRAVAIL);
  JDEC j;
  Decodage d = {jpeg, jpeg + taille, nullptr, 0};
  bool ok = travail && jd_prepare(&j, lire, travail, TRAVAIL, &d) == JDR_OK && j.width >= 16 && j.width <= 640 &&
            j.height >= 16 && j.height <= 640;
  if (ok) {
    d.largeur = j.width;
    d.rvb = (uint8_t *)heap_caps_malloc(j.width * j.height * 3, MALLOC_CAP_SPIRAM);
    ok = d.rvb && jd_decomp(&j, ecrire, 0) == JDR_OK;
  }
  if (ok) {
    // Chaque pixel de sortie est la moyenne des pixels qu'il recouvre.
    for (int y = 0; y < cote; ++y) {
      const int ya = y * j.height / cote, yb = max<int>(ya + 1, (y + 1) * j.height / cote);
      for (int x = 0; x < cote; ++x) {
        const int xa = x * j.width / cote, xb = max<int>(xa + 1, (x + 1) * j.width / cote);
        uint32_t s[3] = {}, n = 0;
        for (int v = ya; v < yb; ++v)
          for (int u = xa; u < xb; ++u, ++n)
            for (int k = 0; k < 3; ++k) s[k] += d.rvb[(v * j.width + u) * 3 + k];
        sortie[y * cote + x] = (s[0] / n >> 3) << 11 | (s[1] / n >> 2) << 5 | s[2] / n >> 3;
      }
    }
  }
  free(d.rvb);
  free(travail);
  return ok;
}
