// Logique des états, sans dépendance matérielle (testable sur PC).
#pragma once
#include <stdint.h>
#include "images.h"
#include "sons.h"

enum Etat : uint8_t { STATE_IDLE, STATE_HAPPY, STATE_BOOP, STATE_ANGRY, STATE_DIZZY, STATE_YAWN, STATE_SLEEP };

struct Comportement {
  Etat etat = STATE_IDLE;
  Image image = IMG_SOURIRE;
  Son son = SON_AUCUN;       // son à lancer après cet appel à maj()
  float progression = 0;     // 0..1 : appui long vers la maintenance
  bool maintenance = false;  // passe à true une seule fois par appui

  void demarrer(uint32_t maintenant, uint32_t graine = 1);
  void maj(uint32_t maintenant, bool touche, int x, int y);
  void forcer(Etat e, Image i, uint32_t duree, uint32_t maintenant);

 private:
  uint32_t hasard(uint32_t n);
  Image imageAuRepos(uint32_t t);
  void appui(uint32_t t, int x, int y);
  uint32_t fin = 0, dernierContact = 0, debutAppui = 0, vuEn = 0, dernierRonron = 0;
  uint32_t tapes[5] = {};
  uint8_t nbTapes = 0;
  uint32_t alea = 1, prochaineMimique = 0, finMimique = 0;
  Image mimique = IMG_SOURIRE, dernierRire = IMG_SOURIRE;
  bool presse = false, bouge = false, maintenanceDemandee = false;
  int x0 = 0, y0 = 0, xp = 0, yp = 0;
  float chemin = 0;
};
