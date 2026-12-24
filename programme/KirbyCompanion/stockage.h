// Lecture et écriture des réglages en mémoire flash. Aucun mot de passe n'est écrit dans le code.
#pragma once
#include <Arduino.h>
#include "donnees.h"

struct Acces {  // identifiants, gardés à part des autres réglages
  String ssid, motDePasse, motDePasseOta;
  bool aVerifier = false;  // le WiFi vient d'être changé : dire si la connexion marche
};

void chargerTout(Config &c, Souvenirs &s, Acces &a);
void enregistrerConfig(const Config &c);
void enregistrerSouvenirs(const Souvenirs &s);
void enregistrerAcces(const Acces &a);
