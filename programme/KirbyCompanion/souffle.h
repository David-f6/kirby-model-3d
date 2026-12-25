// Reconnaît un souffle sur le micro : un bruit grave, fort et continu. Testable sur PC.
// Seul le niveau est calculé : aucun son n'est enregistré ni envoyé.
#pragma once
#include <stdint.h>

class DetecteurSouffle {
 public:
  // bloc : échantillons mono (environ 16 ms). muet : le haut-parleur joue, ne pas écouter.
  // Renvoie la force du souffle, de 0 (rien) à 1.
  float maj(const int16_t *bloc, int n, bool muet);
  volatile float mini = 0, partGraves = 0;   // seuils mesurés avec un vrai souffle, 0 : ceux de config.h
  float niveau = 0, bruit = 200, grave = 0;  // pour le réglage : volume, bruit de fond, part de graves

 private:
  float a = 0, b = 0, lisse = 0, lisseGrave = 0;
  int compteur = 0;
};
