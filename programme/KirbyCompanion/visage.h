#pragma once
#include <Arduino_GFX_Library.h>
#include "comportement.h"

// Dessine une image complète du visage. progression > 0 ajoute l'anneau d'appui long.
void dessinerVisage(Arduino_GFX *g, Etat etat, Image image, uint32_t maintenant, float progression);
