// Affichage et commande de Spotify par son interface officielle (compte Premium).
// Le mot de passe Spotify n'est jamais connu : seule une autorisation, révocable, est gardée dans la carte.
#pragma once
#include "donnees.h"

void demarrerSpotify();              // si l'écran Spotify est activé dans les réglages
void gererSpotify(bool visible);     // dans loop() : page de liaison
void lireSpotify(EtatSpotify &e);
void commanderSpotify(CommandeSpotify c);
void oublierSpotify();
