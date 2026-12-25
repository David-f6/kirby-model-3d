#pragma once
#include <stddef.h>
#include <stdint.h>
// Décode un JPEG et l'ajuste à un carré RGB565 de « cote » pixels.
bool decoderPochette(const uint8_t *jpeg, size_t taille, uint16_t *sortie, int cote);
