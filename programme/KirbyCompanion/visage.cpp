#include "visage.h"
#include "config.h"
#include <math.h>

static const int CX = TAILLE / 2, CY = TAILLE / 2;
static const uint16_t BLANC = 0xFFFF;

// Copie un visage compressé, décalé de (dx, dy). Le fond est uni : on ne trace que le reste.
static void dessinerImage(Arduino_GFX *g, Image image, int dx, int dy) {
  const uint16_t *p = IMAGES[image];
  const uint16_t fond = p[1];
  g->fillScreen(fond);
  for (uint32_t pos = 0; pos < uint32_t(TAILLE) * TAILLE; p += 2) {
    uint32_t reste = p[0];
    while (reste) {  // une suite peut continuer sur la ligne suivante
      const uint32_t x = pos % TAILLE, n = reste < TAILLE - x ? reste : TAILLE - x;
      if (p[1] != fond) g->drawFastHLine(x + dx, pos / TAILLE + dy, n, p[1]);
      pos += n;
      reste -= n;
    }
  }
}

void dessinerVisage(Arduino_GFX *g, Etat etat, Image image, uint32_t t, float progression) {
  int dx = 0, dy = lroundf(3 * sinf(t / 900.0f));  // respiration
  switch (etat) {
    case STATE_HAPPY: dy = lroundf(5 * sinf(t / 110.0f)); break;   // sautille
    case STATE_ANGRY: dx = (t / 60) % 2 ? 3 : -3; break;           // tremble
    case STATE_DIZZY: dx = lroundf(12 * sinf(t / 260.0f)); break;  // tangue
    case STATE_SLEEP: dy = lroundf(5 * sinf(t / 1100.0f)); break;
    default: break;
  }
  dessinerImage(g, image, dx, dy);

  if (etat == STATE_SLEEP) {  // trois bulles qui montent en grossissant
    for (int i = 0; i < 3; ++i) {
      const float p = fmodf(t / 4200.0f + i / 3.0f, 1);
      const int x = CX + 140 + 15 * p + 8 * sinf(p * 12), y = CY - 50 - 100 * p, r = 5 + 13 * p;
      g->fillCircle(x, y, r, BLANC);
      g->fillCircle(x, y, r - 3, IMAGES[image][1]);
    }
  }
  if (progression > 0) {  // points sur le bord, dans le sens horaire depuis le haut
    const int n = lroundf(progression * 48);
    for (int i = 0; i < n; ++i) {
      const float a = i * 6.2831853f / 48;
      g->fillCircle(CX + 215 * sinf(a), CY - 215 * cosf(a), 7, BLANC);
    }
  }
}
