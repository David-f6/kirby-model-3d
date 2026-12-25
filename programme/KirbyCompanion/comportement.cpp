#include "comportement.h"
#include "config.h"
#include <math.h>

static bool atteint(uint32_t maintenant, uint32_t echeance) {
  return (int32_t)(maintenant - echeance) >= 0;  // correct même quand millis() reboucle
}

uint32_t Comportement::hasard(uint32_t n) {  // xorshift : suffisant pour varier les mimiques
  alea ^= alea << 13;
  alea ^= alea >> 17;
  alea ^= alea << 5;
  return alea % n;
}

void Comportement::demarrer(uint32_t t, uint32_t graine) {
  alea = graine ? graine : 1;
  dernierContact = t;
  prochaineMimique = t + 8000;
  forcer(STATE_HAPPY, IMG_CLIN, 1500, t);
  son = SON_BONJOUR;
}

void Comportement::forcer(Etat e, Image i, uint32_t duree, uint32_t t) {
  etat = e;
  image = i;
  fin = t + duree;
}

void Comportement::reveiller(uint32_t t) {
  dernierContact = t;
  if (etat == STATE_SLEEP || etat == STATE_YAWN) etat = STATE_IDLE;
}

// Sourire, avec une courte mimique de temps en temps et un air inquiet si on l'oublie.
Image Comportement::imageAuRepos(uint32_t t) {
  static const Image MIMIQUES[] = {IMG_PETIT_O, IMG_JOYEUX, IMG_CLIN, IMG_MALIN};
  if (atteint(t, prochaineMimique)) {
    mimique = MIMIQUES[hasard(4)];
    finMimique = t + 1500;
    prochaineMimique = t + 7000 + hasard(7000);
  }
  if (t - dernierContact > DELAI_ENNUI) return IMG_INQUIET;
  return atteint(t, finMimique) ? IMG_SOURIRE : mimique;
}

void Comportement::reagir(uint32_t t) {
  static const Image RIRES[] = {IMG_RIRE, IMG_JOYEUX, IMG_CLIN, IMG_ECLAT, IMG_FOU};
  enAttente = false;
  calin = true;

  if (etat == STATE_SLEEP) {
    forcer(STATE_HAPPY, IMG_JOYEUX, 1500, t);
    son = SON_REVEIL;
    nbTapes = 0;
    return;
  }
  if (etat == STATE_DIZZY) return;

  // 5 tapes en moins de 2,5 s : colère ; 5 de plus pendant la colère : étourdi
  for (int i = 4; i > 0; --i) tapes[i] = tapes[i - 1];
  tapes[0] = t;
  if (nbTapes < 5) ++nbTapes;
  const bool rafale = nbTapes == 5 && t - tapes[4] < 2500;
  if (rafale) nbTapes = 0;
  if (etat == STATE_ANGRY) {
    if (rafale) {
      forcer(STATE_DIZZY, IMG_ETOURDI, DUREE_ETOURDI, t);
      son = SON_ETOURDI;
    } else {
      image = IMG_GRIMACE;
    }
    return;
  }
  if (rafale) {
    forcer(STATE_ANGRY, IMG_FACHE, DUREE_COLERE, t);
    son = SON_GROGNE;
    return;
  }

  const float d = hypotf(x0 - TAILLE / 2, y0 - TAILLE / 2);
  if (d < 80) {
    forcer(STATE_BOOP, IMG_CHOC, DUREE_BOOP, t);
    son = SON_BOOP;
  } else {
    Image i;
    do i = RIRES[hasard(5)]; while (i == dernierRire);  // jamais deux fois le même de suite
    dernierRire = i;
    forcer(STATE_HAPPY, i, DUREE_CONTENT, t);
    son = SON_CONTENT;
  }
}

void Comportement::maj(uint32_t t, bool touche, int x, int y, bool reactions) {
  son = SON_AUCUN;
  maintenance = calin = false;

  if (touche) {
    vuEn = dernierContact = t;
    if (!presse) {
      presse = enAttente = true;
      bouge = maintenanceDemandee = false;
      debutAppui = t;
      x0 = xp = x;
      y0 = yp = y;
      chemin = 0;
      berce = false;
    } else {
      chemin += hypotf(x - xp, y - yp);
      xp = x;
      yp = y;
      const float d = hypotf(x - x0, y - y0);
      if (d > 45) bouge = true;
      if (d > 25) enAttente = false;  // glissement : ce n'est pas une tape
    }
  } else if (presse && t - vuEn > 100) {
    presse = false;  // 100 ms de tolérance si le tactile rate une lecture
  }
  if (enAttente && (t - debutAppui >= APPUI_REACTION || !presse)) {
    if (reactions) reagir(t);
    enAttente = false;
  }

  progression = 0;
  const bool puni = etat == STATE_ANGRY || etat == STATE_DIZZY;
  if (presse && !bouge) {
    const uint32_t duree = t - debutAppui;
    if (reactions && duree > APPUI_JOUES && !puni) forcer(STATE_BOOP, IMG_JOUES, 300, t);
    if (duree > APPUI_ANNEAU)
      progression = fminf(1, (duree - APPUI_ANNEAU) / float(APPUI_MAINTENANCE - APPUI_ANNEAU));
    if (duree >= APPUI_MAINTENANCE && !maintenanceDemandee) maintenance = maintenanceDemandee = true;
  } else if (reactions && presse && chemin > 250 && t - debutAppui > 600 && !berce) {  // caresse
    if (etat == STATE_ANGRY && t - debutAppui > 1500) {  // elle se laisse consoler
      forcer(STATE_HAPPY, IMG_CLIN, 1500, t);
      nbTapes = 0;
    } else if (!puni && t - debutAppui > CARESSE_DODO) {  // bercée
      forcer(STATE_YAWN, IMG_BAILLEMENT, DUREE_BAILLEMENT, t);
      berce = true;
    } else if (!puni) forcer(STATE_HAPPY, IMG_RIRE, 1200, t);
    if (etat == STATE_HAPPY && t - dernierRonron > 1300) {
      dernierRonron = t;
      calin = true;
      son = SON_RONRON;
    }
  }

  if (etat == STATE_YAWN && atteint(t, fin)) {
    forcer(STATE_SLEEP, IMG_SOMMEIL, 0, t);
    son = SON_DODO;
  } else if (etat != STATE_IDLE && etat != STATE_SLEEP && atteint(t, fin)) {
    etat = STATE_IDLE;
    finMimique = t;
    prochaineMimique = t + 5000;
  }
  if (etat == STATE_IDLE) {
    image = imageAuRepos(t);
    if (!presse && t - dernierContact > DELAI_SOMMEIL) forcer(STATE_YAWN, IMG_BAILLEMENT, DUREE_BAILLEMENT, t);
  }
}
