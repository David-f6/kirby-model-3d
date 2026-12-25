#include "doigt.h"
#include <math.h>
#include <stdlib.h>
#include "config.h"

constexpr int C = TAILLE / 2;
// Trajets du doigt en pixels (10 pixels = 1 mm) : petits, elle est chatouillée ; grands, son visage ondule.
constexpr int PETIT = 14, GRAND = 210, MARGE = 35;
constexpr float TOUR = 1.15f;    // un peu plus d'un tour pour l'étourdir
constexpr float TIRE_MAX = 80;  // au-delà, le dessin se replierait sur lui-même

void Doigt::Axe::debut(int v) {
  extreme = v;
  sens = nb = 0;
}

void Doigt::Axe::suivre(uint32_t t, int v) {
  if (!sens) {
    if (abs(v - extreme) > 10) sens = v > extreme ? 1 : -1;
    else return;
  }
  // Tant qu'on avance dans le même sens, l'extrême suit ; un recul de 10 pixels est un demi-tour.
  if ((v - extreme) * sens > 0) {
    ampleur[0] += abs(v - extreme);
    extreme = v;
  } else if (abs(v - extreme) > 10) {
    for (int i = 3; i > 0; --i) quand[i] = quand[i - 1], ampleur[i] = ampleur[i - 1];
    quand[0] = t;
    ampleur[0] = abs(v - extreme);
    if (nb < 4) ++nb;
    sens = -sens;
    extreme = v;
  }
}

// 1 si les 3 derniers demi-tours sont récents et de la bonne ampleur
float Doigt::Axe::force(uint32_t t, int mini, int maxi, uint32_t duree) const {
  if (nb < 3 || t - quand[2] > duree || t - quand[0] > 350) return 0;
  const int moyenne = (ampleur[1] + ampleur[2]) / 2;  // les deux derniers trajets complets
  return moyenne >= mini && moyenne < maxi ? 1 : 0;
}

void Doigt::finir(uint32_t t) {
  if (etire) {
    lache = true;
    lacheX = tireX, lacheY = tireY;
    tLache = t;
  }
  decouvre = surYeux;
  etire = surYeux = compte = false;
  frottement = chatouille = 0;
}

void Doigt::maj(uint32_t t, bool touche, int px, int py, bool actif) {
  const float dt = t - tPrecedent;
  tPrecedent = t;
  unTour = lache = decouvre = false;
  float frotte = 0, chatouilles = 0;

  if (touche && actif) {
    vu = t;
    x = px, y = py;
    if (!presse) {
      presse = compte = true;
      prisEnCharge = false;
      debut = t;
      x0 = x, y0 = y;
      tours = loin = 0;
      ax = ay = Axe();
      ax.debut(x), ay.debut(y);
      angle = atan2f(y - C, x - C);
    }
  } else if (presse && (!actif || t - vu > 100)) {  // 100 ms de tolérance si le tactile rate une lecture
    finir(t);
    presse = false;
  }

  if (presse && compte) {
    const uint32_t duree = t - debut;
    const float d = hypotf(x - x0, y - y0);
    loin = fmaxf(loin, d);
    ax.suivre(t, x), ay.suivre(t, y);
    if (!surYeux) {
      const float r = hypotf(x - C, y - C), a = atan2f(y - C, x - C);
      if (r > 50) {
        float da = a - angle;
        if (da > 3.14159f) da -= 6.28319f;
        if (da < -3.14159f) da += 6.28319f;
        if (fabsf(da) < 1.2f) tours += da / 6.28319f;  // sinon : passage par le centre
        angle = a;
      }
      if (etire && fabsf(tours) > .15f) {  // elle suivait un cercle, pas une joue qu'on tire
        etire = false;
        lacheX = tireX, lacheY = tireY;
        tLache = t;
      }
      if (fabsf(tours) >= TOUR) {
        unTour = prisEnCharge = true;
        compte = false;  // une fois par toucher
      }
      if (!etire && fabsf(tours) < .6f) {  // un cercle fait aussi des allers-retours sur chaque axe
        // Le geste en cours garde la main : il faut dépasser franchement la limite pour passer à l'autre.
        const int limite = frottement > .3f ? GRAND - MARGE : chatouille > .3f ? GRAND + MARGE : GRAND;
        frotte = fmaxf(ax.force(t, limite, 900, 1100), ay.force(t, limite, 900, 1100));
        chatouilles = frotte > 0 ? 0 : fmaxf(ax.force(t, PETIT, limite, 900), ay.force(t, PETIT, limite, 900));
      }
      const bool demiTour = ax.nb || ay.nb;
      const bool joue = hypotf(abs(x0 - C) - 140, y0 - 210) < 55;
      if (joue && !demiTour && !unTour && fabsf(tours) < .1f && duree >= 300 && d > 12 && d < 45)  // plus vite, c'est une caresse ou un changement d'écran
        etire = prisEnCharge = true;
      const bool yeux = abs(x0 - 238) < 95 && y0 > 95 && y0 < 200;
      if (yeux && duree >= 500 && loin < 25) surYeux = prisEnCharge = true;
    }
    if (surYeux && d > 60) finir(t), compte = false;
    if (frotte > 0 || chatouilles > 0) prisEnCharge = true;
  }
  frottement += (1 - expf(-dt / (frotte > frottement ? 90 : 160))) * (frotte - frottement);
  chatouille += (1 - expf(-dt / (chatouilles > chatouille ? 90 : 160))) * (chatouilles - chatouille);

  if (etire) {
    const float dx = x - x0, dy = y - y0, d = hypotf(dx, dy), k = d > 1 ? TIRE_MAX * tanhf(d / 110) / d : 0;  // résiste de plus en plus
    tireX = k * dx, tireY = k * dy;
  } else if (tLache && t - tLache < 1300) {  // la joue rebondit comme de la gelée
    const float a = expf(-float(t - tLache) / 260) * cosf((t - tLache) / 42.0f);
    tireX = lacheX * a, tireY = lacheY * a;
  } else {
    tireX = tireY = 0;
    tLache = 0;
  }
}
