// Interprète l'accéléromètre (en g) sans supposer comment la carte est orientée. Testable sur PC.
#pragma once
#include "donnees.h"

class DetecteurMouvement {
 public:
  Mouvement maj(uint32_t t, float x, float y, float z);

 private:
  bool initialise = false, reposConnu = false, retourne = false;
  float gx = 0, gy = 0, gz = 0;     // gravité filtrée
  float rx = 0, ry = 0, rz = 0;     // gravité quand la figurine est posée
  uint32_t calmeDepuis = 0, agiteDepuis = 0, retourneDepuis = 0, debutPics = 0, dernierPic = 0, silence = 0;
  int pics = 0;
  float px = 0, py = 0, pz = 0;     // dernier à-coup
};
