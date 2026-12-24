// Réglages gardés en mémoire flash. Aucun mot de passe n'est écrit dans le code :
// ils se saisissent sur la page du mode maintenance.
#pragma once
#include <Arduino.h>

struct Reglages {
  String ssid, motDePasse, motDePasseOta;
  uint8_t rotation = 0;  // 0..3, quarts de tour
  uint8_t volume = 70;

  void charger();
  void enregistrer() const;
};
