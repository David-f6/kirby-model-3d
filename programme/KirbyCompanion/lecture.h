// Lit la réponse « état de lecture » de Spotify. Testable sur PC.
#pragma once
#include <stddef.h>
#include "donnees.h"
// Remplit le titre, l'artiste, l'album et la position ; image : adresse de la pochette (vide si aucune).
bool lireLecture(const char *json, EtatSpotify &e, char *image, size_t taille);
