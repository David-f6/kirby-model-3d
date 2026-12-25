#include "sons.h"
#include "config.h"
#include <math.h>

// Un pas = un glissement de f0 à f1 (Hz) pendant ms. tremolo en Hz, grain = harmoniques (0..1), 2 = souffle.
struct Pas { uint16_t f0, f1, ms; float volume, tremolo, grain; };

// ms == 0 termine la séquence ; volume == 0 fait un silence.
static const Pas BONJOUR[] = {{420, 640, 130, .7f, 0, .2f}, {0, 0, 50, 0, 0, 0},
                              {560, 500, 90, .6f, 0, .2f}, {500, 930, 210, .8f, 0, .2f}, {}};
static const Pas CONTENT[] = {{700, 1050, 90, .7f, 0, .1f}, {0, 0, 35, 0, 0, 0},
                              {820, 1240, 130, .8f, 18, .1f}, {}};
static const Pas BOOP[]    = {{950, 480, 70, .8f, 0, .3f}, {480, 720, 80, .6f, 0, .3f}, {}};
static const Pas RONRON[]  = {{300, 330, 550, .6f, 24, .6f}, {330, 290, 600, .6f, 22, .6f}, {}};
static const Pas GROGNE[]  = {{340, 260, 220, .8f, 32, .9f}, {0, 0, 60, 0, 0, 0},
                              {310, 220, 380, .8f, 36, .9f}, {}};
static const Pas DODO[]    = {{620, 430, 420, .5f, 5, .1f}, {0, 0, 140, 0, 0, 0},
                              {470, 310, 650, .4f, 4, .1f}, {}};
static const Pas REVEIL[]  = {{330, 390, 200, .5f, 0, .2f}, {390, 860, 230, .7f, 9, .2f}, {}};
static const Pas ETOURDI[] = {{880, 520, 380, .7f, 11, .2f}, {700, 380, 380, .6f, 9, .2f},
                              {520, 260, 520, .5f, 7, .2f}, {}};
static const Pas POP[]     = {{600, 1500, 45, .7f, 0, .1f}, {}};
static const Pas RATE[]    = {{260, 150, 160, .7f, 40, .8f}, {}};
static const Pas GAGNE[]   = {{610, 610, 90, .7f, 0, .3f}, {0, 0, 30, 0, 0, 0}, {770, 770, 90, .7f, 0, .3f},
                              {0, 0, 30, 0, 0, 0}, {690, 1380, 320, .8f, 14, .3f}, {}};
static const Pas NOTIF[]   = {{740, 760, 130, .6f, 0, .15f}, {0, 0, 60, 0, 0, 0}, {990, 960, 260, .5f, 6, .15f}, {}};
static const Pas ALARME[]  = {{820, 980, 160, .8f, 0, .4f}, {0, 0, 70, 0, 0, 0}, {820, 980, 160, .8f, 0, .4f},
                              {0, 0, 70, 0, 0, 0}, {980, 1240, 300, .9f, 10, .4f}, {}};
static const Pas FETE[]    = {{520, 700, 120, .7f, 0, .3f}, {0, 0, 40, 0, 0, 0}, {620, 840, 120, .7f, 0, .3f},
                              {0, 0, 40, 0, 0, 0}, {740, 1000, 120, .8f, 0, .3f}, {0, 0, 90, 0, 0, 0},
                              {1000, 760, 160, .7f, 0, .3f}, {760, 1320, 420, .8f, 12, .3f}, {}};
static const Pas PAGE_[]   = {{900, 1020, 28, .3f, 0, 0}, {}};
static const Pas ROULE[]   = {{190, 300, 90, .6f, 0, .7f}, {0, 0, 45, 0, 0, 0}, {240, 340, 90, .6f, 0, .7f}, {0, 0, 60, 0, 0, 0},
                              {210, 280, 80, .5f, 0, .7f}, {0, 0, 90, 0, 0, 0}, {180, 240, 80, .4f, 0, .7f}, {}};
static const Pas CROQUE[]  = {{900, 500, 60, .7f, 0, 2}, {0, 0, 90, 0, 0, 0}, {800, 450, 60, .6f, 0, 2}, {0, 0, 110, 0, 0, 0},
                              {850, 480, 60, .6f, 0, 2}, {0, 0, 110, 0, 0, 0}, {700, 420, 60, .5f, 0, 2}, {}};
static const Pas SOUFFLE[] = {{300, 1400, 350, .7f, 0, 2}, {1400, 500, 650, .7f, 0, 2}, {}};
static const Pas BOING[]   = {{260, 620, 70, .8f, 0, .3f}, {620, 330, 90, .7f, 0, .3f}, {330, 520, 90, .5f, 0, .3f},
                              {520, 380, 90, .4f, 0, .3f}, {380, 440, 90, .25f, 0, .3f}, {}};
static const Pas RIRE[]    = {{780, 980, 65, .7f, 0, .15f}, {0, 0, 40, 0, 0, 0}, {860, 1080, 65, .7f, 0, .15f}, {0, 0, 40, 0, 0, 0},
                              {800, 1010, 65, .7f, 0, .15f}, {0, 0, 40, 0, 0, 0}, {900, 1160, 90, .7f, 0, .15f}, {}};
// Gamme de cinq notes : tout ce qu'on joue au hasard sonne juste.
static const Pas NOTE0[]   = {{330, 330, 260, .7f, 0, .25f}, {}};
static const Pas NOTE1[]   = {{370, 370, 260, .7f, 0, .25f}, {}};
static const Pas NOTE2[]   = {{440, 440, 260, .7f, 0, .25f}, {}};
static const Pas NOTE3[]   = {{495, 495, 260, .7f, 0, .25f}, {}};
static const Pas NOTE4[]   = {{587, 587, 260, .7f, 0, .25f}, {}};
static const Pas NOTE5[]   = {{659, 659, 260, .7f, 0, .25f}, {}};
static const Pas NOTE6[]   = {{740, 740, 260, .7f, 0, .25f}, {}};
static const Pas NOTE7[]   = {{880, 880, 260, .7f, 0, .25f}, {}};

static const Pas *const TABLE[NB_SONS] = {nullptr, BONJOUR, CONTENT, BOOP, RONRON, GROGNE, DODO, REVEIL,
                                          ETOURDI, POP, RATE, GAGNE, NOTIF, ALARME, FETE, PAGE_, ROULE, CROQUE, SOUFFLE, BOING, RIRE,
                                          NOTE0, NOTE1, NOTE2, NOTE3, NOTE4, NOTE5, NOTE6, NOTE7};

void Synthe::jouer(Son s) {
  pas = s < NB_SONS ? TABLE[s] : nullptr;
  n = 0;
  phase = 0;
}

int16_t Synthe::echantillon() {
  if (!pas) return 0;
  constexpr float DEUX_PI = 6.2831853f;
  const uint32_t total = uint32_t(pas->ms) * FREQ_AUDIO / 1000;
  const float t = float(n) / total;

  phase += (pas->f0 + (pas->f1 - pas->f0) * t) / FREQ_AUDIO;
  if (phase >= 1) phase -= 1;
  const float a = DEUX_PI * phase;
  float v;
  if (pas->grain >= 2) {  // bruit filtré autour de la fréquence
    alea = alea * 1664525u + 1013904223u;
    bruit += fminf(1, DEUX_PI * (pas->f0 + (pas->f1 - pas->f0) * t) / FREQ_AUDIO) * (int32_t(alea) / 2147483648.0f - bruit);
    v = bruit * 1.6f;
    v = fmaxf(-1, fminf(1, v));
  } else {
    v = sinf(a) + pas->grain * (0.5f * sinf(2 * a) + 0.33f * sinf(3 * a));
    v /= 1 + 0.83f * pas->grain;
  }
  if (pas->tremolo > 0) v *= 0.65f + 0.35f * sinf(DEUX_PI * pas->tremolo * n / FREQ_AUDIO);

  // 8 ms d'attaque et 25 ms de chute : pas de claquement entre deux pas
  const float attaque = n / (0.008f * FREQ_AUDIO), chute = (total - n) / (0.025f * FREQ_AUDIO);
  v *= pas->volume * fminf(1, fminf(attaque, chute));

  if (++n >= total) {
    n = 0;
    if ((++pas)->ms == 0) pas = nullptr;
  }
  return int16_t(v * 26000);
}
