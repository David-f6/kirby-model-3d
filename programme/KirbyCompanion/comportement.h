// Humeurs du visage selon le toucher et l'attente. Aucune dépendance matérielle : testable sur PC.
#pragma once
#include <stdint.h>
#include "images.h"
#include "sons.h"

enum Etat : uint8_t { STATE_IDLE, STATE_HAPPY, STATE_BOOP, STATE_ANGRY, STATE_DIZZY, STATE_YAWN, STATE_SLEEP };

struct Comportement {
  Etat etat = STATE_IDLE;
  Image image = IMG_SOURIRE;
  Son son = SON_AUCUN;       // son à lancer après cet appel à maj()
  float progression = 0;     // 0..1 : appui long vers les réglages
  bool maintenance = false;  // passe à true une seule fois par appui
  bool calin = false;        // une tape ou une caresse vient d'être reçue

  void demarrer(uint32_t maintenant, uint32_t graine = 1);
  // reactions = false : seul l'appui long est suivi (un autre écran est affiché)
  void maj(uint32_t maintenant, bool touche, int x, int y, bool reactions = true);
  void forcer(Etat e, Image i, uint32_t duree, uint32_t maintenant);
  void reveiller(uint32_t maintenant);  // compte comme une activité, sans changer d'humeur
  uint32_t hasard(uint32_t n);

 private:
  Image imageAuRepos(uint32_t t);
  void reagir(uint32_t t);
  uint32_t fin = 0, dernierContact = 0, debutAppui = 0, vuEn = 0, dernierRonron = 0;
  uint32_t tapes[5] = {};
  uint8_t nbTapes = 0;
  uint32_t alea = 1, prochaineMimique = 0, finMimique = 0;
  Image mimique = IMG_SOURIRE, dernierRire = IMG_SOURIRE;
  bool berce = false;  // endormie par une longue caresse : attend que le doigt se lève
  bool presse = false, bouge = false, enAttente = false, maintenanceDemandee = false;
  int x0 = 0, y0 = 0, xp = 0, yp = 0;
  float chemin = 0;
};
