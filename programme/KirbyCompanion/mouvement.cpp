#include "mouvement.h"
#include <math.h>

Mouvement DetecteurMouvement::maj(uint32_t t, float x, float y, float z) {
  if (!initialise) {
    gx = x, gy = y, gz = z;
    calmeDepuis = t;
    initialise = true;
  }
  const float k = .12f;
  gx += k * (x - gx), gy += k * (y - gy), gz += k * (z - gz);
  const float d = sqrtf((x - gx) * (x - gx) + (y - gy) * (y - gy) + (z - gz) * (z - gz));

  const bool calme = d < .05f;
  if (!calme) calmeDepuis = t;
  const uint32_t dureeCalme = t - calmeDepuis;

  // Angle entre la gravité actuelle et la position posée
  float angle = 0;
  if (reposConnu) {
    const float n = sqrtf((gx * gx + gy * gy + gz * gz) * (rx * rx + ry * ry + rz * rz));
    const float c = n > .01f ? (gx * rx + gy * ry + gz * rz) / n : 1;
    angle = acosf(c > 1 ? 1 : c < -1 ? -1 : c) * 57.3f;
  }

  Mouvement m = MVT_AUCUN;

  // Secousse : au moins 5 à-coups francs de sens opposé en 1,2 s
  if (d > .7f) {
    const float ex = x - gx, ey = y - gy, ez = z - gz;
    if (t - dernierPic > 400) px = py = pz = 0, pics = 0, debutPics = t;
    if (pics == 0 || ex * px + ey * py + ez * pz < 0) {
      if (t - debutPics > 1200) pics = 0, debutPics = t;
      px = ex, py = ey, pz = ez;
      dernierPic = t;
      if (++pics >= 5 && t - silence > 1500) {
        m = MVT_SECOUE;
        pics = 0;
        silence = t;
      }
    }
  }

  // Retournée : tête en bas pendant une demi-seconde
  if (angle < 110) retourneDepuis = t;
  if (!retourne && t - retourneDepuis > 500) {
    retourne = true;
    silence = t;
    m = MVT_RETOURNE;
  } else if (retourne && angle < 60) {
    retourne = false;
    silence = t;
    m = MVT_REDRESSE;
  }

  // Soulevée : bouge pendant 0,3 s et penche, alors qu'elle était posée
  if (d < .08f && angle < 8) agiteDepuis = t;
  if (m == MVT_AUCUN && reposConnu && !retourne && angle > 14 && t - agiteDepuis > 300 && t - silence > 6000) {
    silence = t;
    m = MVT_SOULEVE;
  }

  // Posée et immobile depuis 3 s : c'est la nouvelle position de repos (sauf tête en bas)
  if (dureeCalme > 3000 && (!reposConnu || angle < 60)) {
    rx = gx, ry = gy, rz = gz;
    reposConnu = true;
  }
  return m;
}
