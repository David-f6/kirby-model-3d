#include "souffle.h"
#include <math.h>
#include "config.h"

float DetecteurSouffle::maj(const int16_t *bloc, int n, bool muet) {
  constexpr float K = 6.2831853f * 100 / FREQ_AUDIO;  // filtre passe-bas à 100 Hz, sous la voix
  float total = 0, bas = 0;
  for (int i = 0; i < n; ++i) {
    const float x = bloc[i];
    a += K * (x - a);
    b += K * (a - b);
    total += x * x;
    bas += b * b;
  }
  niveau = sqrtf(total / n);
  grave = total > 0 ? bas / total : 0;
  lisse += .3f * (niveau - lisse);  // un souffle tremble beaucoup d'un bloc à l'autre
  lisseGrave += .3f * (grave - lisseGrave);
  if (muet) {
    compteur = 0;
    return 0;
  }
  const float seuil = fmaxf(mini > 0 ? mini : SOUFFLE_MINI, 3 * bruit);
  const float graves = mini > 0 ? partGraves : SOUFFLE_GRAVE;
  if (lisse > seuil && lisseGrave > graves) {
    if (compteur < 22) ++compteur;
  } else {
    compteur = compteur > 2 ? compteur - 2 : 0;
    bruit += (niveau < bruit ? .05f : .004f) * (niveau - bruit);  // s'adapte à la pièce
  }
  if (compteur < 12) return 0;  // environ 0,2 s de souffle
  return fminf(1, .35f + .25f * log2f(fmaxf(1, lisse / seuil)));
}
