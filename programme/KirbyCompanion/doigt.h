// Reconnaît ce que fait le doigt sur le visage : frotter, chatouiller, tourner, étirer une joue, cacher les yeux.
// Aucune dépendance matérielle : testable sur PC.
#pragma once
#include <stdint.h>

struct Doigt {
  // actif = false : le toucher sert à autre chose (question, message), il est ignoré.
  void maj(uint32_t t, bool touche, int x, int y, bool actif);

  float frottement = 0;    // 0..1 : grands allers-retours rapides
  float chatouille = 0;    // 0..1 : petits allers-retours rapides
  bool unTour = false;     // vrai une fois : le doigt a tourné un tour et demi autour du visage
  bool etire = false;      // une joue est pincée
  bool lache = false;      // vrai une fois : la joue vient d'être lâchée
  bool surYeux = false;    // les yeux sont cachés
  bool decouvre = false;   // vrai une fois : les yeux viennent d'être découverts
  bool prisEnCharge = false;  // ce toucher est un de ces gestes : ne pas changer d'écran
  float tireX = 0, tireY = 0;  // étirement en pixels, avec le rebond après le lâcher
  int x0 = 0, y0 = 0, x = 0, y = 0;

 private:
  struct Axe {  // allers-retours sur un axe
    int extreme = 0, sens = 0;
    uint32_t quand[4] = {};
    int ampleur[4] = {};
    int nb = 0;
    void debut(int v);
    void suivre(uint32_t t, int v);
    float force(uint32_t t, int mini, int maxi, uint32_t duree) const;
  } ax, ay;
  void finir(uint32_t t);
  bool presse = false, compte = false;
  uint32_t debut = 0, vu = 0, tLache = 0, tPrecedent = 0;
  float lacheX = 0, lacheY = 0, angle = 0, tours = 0, loin = 0;
};
