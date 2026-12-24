// WiFi de la maison : heure, météo (open-meteo.com, sans compte) et mise à jour depuis l'IDE.
#pragma once
#include "stockage.h"

void demarrerReseau(const Acces &a, const Config &c);
void gererReseau();  // à appeler dans loop()
void arreterReseau();
bool wifiConnecte();
Heure lireHeure();
Meteo lireMeteo();
