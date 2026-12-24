// Envoi des images à l'écran : bandes composées en RAM interne pendant que l'autre cœur transmet,
// et seules les bandes qui ont changé sont envoyées.
#pragma once
#include "toile.h"

using Dessin = void (*)(Toile &, const void *);

bool demarrerAffichage(uint8_t rotation);
void afficher(Dessin dessin, const void *donnees);
void reglerLuminosite(uint8_t valeur);
uint32_t bandesEnvoyees();  // depuis le démarrage, pour le diagnostic
