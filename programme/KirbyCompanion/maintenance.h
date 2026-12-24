#pragma once
#include <Arduino_GFX_Library.h>
#include "reglages.h"

// WiFi de la maison + mise à jour depuis l'IDE Arduino (ArduinoOTA), sans bloquer le visage.
void demarrerWifi(const Reglages &r, Arduino_GFX *toile);
void gererWifi();

// Point d'accès + page web (réglages et envoi d'un .bin). Ne rend pas la main : redémarre.
[[noreturn]] void modeMaintenance(Reglages &r, Arduino_GFX *toile);

// Confirme que le nouveau programme fonctionne ; sinon la carte reprend l'ancien.
void validerProgramme();
