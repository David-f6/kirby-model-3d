#pragma once
#include "compagnon.h"
#include "stockage.h"

// Point d'accès + page web : réglages et envoi d'un .bin. Ne rend pas la main : redémarre.
// toucher() renvoie true quand un doigt est posé sur l'écran.
[[noreturn]] void modeReglages(Compagnon &c, Acces &a, bool (*toucher)());

// Confirme que le nouveau programme fonctionne ; sinon la carte reprend l'ancien.
void validerProgramme();
