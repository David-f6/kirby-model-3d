#pragma once
#include "compagnon.h"
#include "toile.h"

void dessinerScene(Toile &g, const Compagnon &c);

struct EcranReglages {  // affiché pendant la configuration au téléphone
  char reseau[24], cle[12];
  bool ok;
  int coteQr;           // 0 : pas de QR code
  bool (*module)(int x, int y);
};
void dessinerReglages(Toile &g, const EcranReglages &e);
void dessinerAttente(Toile &g, const char *titre, const char *texte, int pourcent);  // pourcent < 0 : sans barre
