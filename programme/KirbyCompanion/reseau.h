// WiFi de la maison : heure, météo (open-meteo.com, sans compte) et mise à jour depuis l'IDE.
#pragma once
#include "stockage.h"

void demarrerReseau(const Acces &a, const Config &c);
void gererReseau();  // à appeler dans loop()
void arreterReseau();
bool wifiConnecte();
struct EtatWifi { int signal, canal; uint32_t coupures; int raison; };  // signal en dBm, raison : code ESP-IDF
EtatWifi etatWifi();
Heure lireHeure();
Meteo lireMeteo();
