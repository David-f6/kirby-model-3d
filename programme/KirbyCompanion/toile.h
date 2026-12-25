// Dessin lissé dans une bande de l'écran (RGB565). Aucune dépendance matérielle : testable sur PC.
// Chaque scène est redessinée pour chaque bande ; tout ce qui sort de la bande est ignoré.
#pragma once
#include <stdint.h>
#include "images.h"
#include "polices.h"

constexpr uint16_t rgb(uint8_t r, uint8_t v, uint8_t b) { return (r >> 3) << 11 | (v >> 2) << 5 | b >> 3; }

struct Transformation {
  float dx = 0, dy = 0;
  float echelleY = 1;             // écrasement vertical autour du centre
  float vague = 0, phase = 0;     // ondulation horizontale en pixels
  float yeux = 1;                 // 1 : ouverts, 0 : fermés (clignement)
  float tireX = 0, tireY = 0, tireCx = 0, tireCy = 0;  // peau tirée autour d'un point
};

class Toile {
 public:
  Toile(uint16_t *points, int largeur) : p(points), l(largeur) {}
  void bande(int y, int hauteur) { y0 = y, h = hauteur; }

  void fond(uint16_t c);
  void disque(float cx, float cy, float r, uint16_t c, uint8_t opacite = 255);
  void trait(float xa, float ya, float xb, float yb, float r, uint16_t c);
  void rectangle(float x, float y, float w, float ht, float r, uint16_t c);
  // Arc de largeur e, depuis le haut dans le sens horaire. fraction : 0..1
  void arc(float cx, float cy, float r, float e, float fraction, uint16_t c);
  void photo(int x, int y, int cote, const uint16_t *source);  // carré RGB565, sans transformation
  void image(Image i, const Transformation &t);
  // Texte centré sur cx ; y est le haut de la ligne. Encodage UTF-8.
  void texte(float cx, int y, const char *s, const Police &f, uint16_t c);
  // Texte centré, coupé entre les mots, centré verticalement sur cy.
  void paragraphe(int cx, int cy, int largeurMax, int lignesMax, const char *s, const Police &f, uint16_t c);
  static int largeurTexte(const char *s, const Police &f, const char *fin = nullptr);

 private:
  void segment(int x0, int x1, int y, uint16_t c);
  void melange(int x, int y, uint16_t c, int a);
  void ligne(float cx, int y, const char *s, const char *fin, const Police &f, uint16_t c);
  bool visible(float haut, float bas) const { return bas >= y0 && haut < y0 + h; }
  uint16_t *p;
  int l, y0 = 0, h = 0;
};
