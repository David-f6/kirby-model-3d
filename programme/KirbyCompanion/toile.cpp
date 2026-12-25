#include "toile.h"
#include <math.h>
#include <string.h>

static inline float borne(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

void Toile::fond(uint16_t c) {
  uint32_t *q = (uint32_t *)p;
  const uint32_t cc = uint32_t(c) << 16 | c;
  for (int n = l * h / 2; n; --n) *q++ = cc;
}

void Toile::segment(int a, int b, int y, uint16_t c) {
  if (a < 0) a = 0;
  if (b > l) b = l;
  uint16_t *q = p + (y - y0) * l;
  for (int x = a; x < b; ++x) q[x] = c;
}

void Toile::melange(int x, int y, uint16_t c, int a) {
  if (x < 0 || x >= l || a <= 0) return;
  uint16_t &d = p[(y - y0) * l + x];
  if (a >= 255) {
    d = c;
    return;
  }
  a = (a + 4) >> 3;  // 0..32
  const uint32_t fd = (d | uint32_t(d) << 16) & 0x07E0F81F, fc = (c | uint32_t(c) << 16) & 0x07E0F81F;
  const uint32_t m = (fd + ((fc - fd) * a >> 5)) & 0x07E0F81F;
  d = m | m >> 16;
}

void Toile::disque(float cx, float cy, float r, uint16_t c, uint8_t opacite) {
  if (r <= 0 || !visible(cy - r - 1, cy + r + 1)) return;
  const int ya = fmaxf(y0, floorf(cy - r - 1)), yb = fminf(y0 + h - 1, ceilf(cy + r + 1));
  for (int y = ya; y <= yb; ++y) {
    const float dy = y - cy, ext = (r + .5f) * (r + .5f) - dy * dy, in = (r - .5f) * (r - .5f) - dy * dy;
    if (ext <= 0) continue;
    const float e = sqrtf(ext), i = r > .5f && in > 0 ? sqrtf(in) : -1;
    const int xa = ceilf(cx - e), xb = floorf(cx + e);
    const int ia = i >= 0 ? int(ceilf(cx - i)) : xb + 1, ib = i >= 0 ? int(floorf(cx + i)) : xb;
    for (int x = xa; x <= xb; ++x) {
      if (x == ia && ib >= ia) {
        if (opacite == 255) segment(ia, ib + 1, y, c);
        else for (int k = ia; k <= ib; ++k) melange(k, y, c, opacite);
        x = ib;
        continue;
      }
      const float d = sqrtf((x - cx) * (x - cx) + dy * dy);
      melange(x, y, c, borne(r + .5f - d, 0, 1) * opacite);
    }
  }
}

void Toile::trait(float xa, float ya, float xb, float yb, float r, uint16_t c) {
  const float haut = fminf(ya, yb) - r - 1, bas = fmaxf(ya, yb) + r + 1;
  if (!visible(haut, bas)) return;
  const float vx = xb - xa, vy = yb - ya, n = vx * vx + vy * vy;
  const int x0 = fmaxf(0, fminf(xa, xb) - r - 1), x1 = fminf(l - 1, fmaxf(xa, xb) + r + 1);
  for (int y = fmaxf(y0, haut); y <= fminf(y0 + h - 1, bas); ++y)
    for (int x = x0; x <= x1; ++x) {
      const float k = n > 0 ? borne(((x - xa) * vx + (y - ya) * vy) / n, 0, 1) : 0;
      const float ex = x - xa - k * vx, ey = y - ya - k * vy, d2 = ex * ex + ey * ey;
      if (d2 >= (r + .5f) * (r + .5f)) continue;
      melange(x, y, c, borne(r + .5f - sqrtf(d2), 0, 1) * 255);
    }
}

void Toile::rectangle(float x, float y, float w, float ht, float r, uint16_t c) {
  if (w <= 0 || ht <= 0 || !visible(y - 1, y + ht + 1)) return;
  r = fminf(r, fminf(w, ht) / 2);
  for (int j = fmaxf(y0, floorf(y)); j <= fminf(y0 + h - 1, ceilf(y + ht) - 1); ++j) {
    const float e = fmaxf(fmaxf(y + r - j - .5f, j + .5f - (y + ht - r)), 0);  // entrée dans un coin arrondi
    const float marge = r - sqrtf(fmaxf(0, r * r - e * e));
    const float a = x + marge, b = x + w - marge;
    const int ia = ceilf(a), ib = floorf(b);
    segment(ia, ib, j, c);
    melange(ia - 1, j, c, (ia - a) * 255);
    melange(ib, j, c, (b - ib) * 255);
  }
}

void Toile::arc(float cx, float cy, float r, float e, float fraction, uint16_t c) {
  if (fraction <= 0 || !visible(cy - r - e, cy + r + e)) return;
  const bool plein = fraction >= 1;
  const float ext = r + e / 2 + .5f, in = r - e / 2 - .5f, a = fraction * 6.2831853f;
  const float fx = sinf(a), fy = -cosf(a);
  const float pleinMin = (in + 1) * (in + 1), pleinMax = (ext - 1) * (ext - 1);  // cœur opaque, sans racine carrée
  for (int y = fmaxf(y0, ceilf(cy - ext)); y <= fminf(y0 + h - 1, floorf(cy + ext)); ++y) {
    const float dy = y - cy, we = sqrtf(fmaxf(0, ext * ext - dy * dy));
    const float wi = in * in > dy * dy ? sqrtf(in * in - dy * dy) : 0;
    for (int x = ceilf(cx - we); x <= cx + we; ++x) {
      if (wi > 0 && x > cx - wi && x < cx + wi) {
        x = ceilf(cx + wi) - 1;
        continue;
      }
      const float dx = x - cx;
      if (!plein) {
        const bool droite = dx >= 0, avant = fx * dy - fy * dx <= 0;  // avant la fin de l'arc
        if (fraction <= .5f ? !(droite && avant) : !(droite || avant)) continue;
      }
      const float d2 = dx * dx + dy * dy;
      if (d2 >= pleinMin && d2 <= pleinMax) {
        segment(x, x + 1, y, c);
        continue;
      }
      const float d = sqrtf(d2);
      melange(x, y, c, borne(fminf(ext - d, d - in), 0, 1) * 255);
    }
  }
  if (!plein) {  // extrémités rondes
    disque(cx, cy - r, e / 2, c);
    disque(cx + r * fx, cy + r * fy, e / 2, c);
  }
}

void Toile::photo(int x, int y, int cote, const uint16_t *source) {
  for (int j = y < y0 ? y0 - y : 0; j < cote && y + j < y0 + h; ++j)
    for (int i = x < 0 ? -x : 0; i < cote && x + i < l; ++i) p[(y + j - y0) * l + x + i] = source[j * cote + i];
}

// ---------- Visages ----------

struct Zone { int16_t x0, x1, y0, y1; };
// Zone des yeux (sans les joues ni la bouche) des visages qui clignent.
static Zone zoneYeux(Image i) {
  switch (i) {
    case IMG_SOURIRE: return {160, 318, 122, 212};
    case IMG_PETIT_O: return {152, 318, 104, 186};
    case IMG_JOYEUX:  return {158, 308, 90, 196};
    default:          return {0, 0, 0, 0};
  }
}

void Toile::image(Image i, const Transformation &t) {
  const ImageRle &im = IMAGES[i];
  const uint16_t couleurFond = im.donnees[1];
  const int c = l / 2;
  const Zone z = zoneYeux(i);
  const bool cligne = t.yeux < .99f && z.x1 > 0;
  fond(couleurFond);

  const bool tire = t.tireX != 0 || t.tireY != 0;
  constexpr float RAYON = 100;
  for (int y = y0; y < y0 + h; ++y) {
    float poids = 0;  // 1 à la hauteur du point tiré, 0 loin de lui
    if (tire) {
      const float n = (y - t.tireCy - t.tireY) / RAYON;
      poids = expf(-n * n);
    }
    const float decale = t.tireX * poids;
    const auto tirer = [&](int x) {  // les bouts d'un trait glissent d'autant plus qu'ils sont près du point
      const float n = (x - t.tireCx) / RAYON;
      return x + int(lroundf(decale * expf(-n * n)));
    };
    const int source = lroundf(c + (y - t.dy - .6f * t.tireY * poids - c) / t.echelleY);
    if (source < 0 || source >= l) continue;
    const int dx = lroundf(t.dx + (t.vague != 0 ? t.vague * sinf(y * .035f + t.phase) : 0));
    const bool dansYeux = cligne && source >= z.y0 && source < z.y1;

    const uint16_t *q = im.donnees + im.lignes[source];
    for (int x = 0; x < l; x += q[0], q += 2) {
      if (q[1] == couleurFond) continue;
      const int a = x, b = x + q[0];
      if (!dansYeux) {
        if (fabsf(decale) > .5f) segment(tirer(a) + dx, tirer(b) + dx, y, q[1]);
        else segment(a + dx, b + dx, y, q[1]);
      } else {  // autour des yeux seulement
        if (a < z.x0) segment(a + dx, (b < z.x0 ? b : z.x0) + dx, y, q[1]);
        if (b > z.x1) segment((a > z.x1 ? a : z.x1) + dx, b + dx, y, q[1]);
      }
    }
    if (!dansYeux) continue;
    const float milieu = z.y0 + (z.y1 - z.y0) * .6f;
    const int oeil = lroundf(milieu + (source - milieu) / fmaxf(t.yeux, .07f));
    if (oeil < z.y0 || oeil >= z.y1) continue;
    q = im.donnees + im.lignes[oeil];
    for (int x = 0; x < l; x += q[0], q += 2) {
      const int a = x < z.x0 ? z.x0 : x, b = x + q[0] > z.x1 ? z.x1 : x + q[0];
      if (q[1] != couleurFond && b > a) segment(a + dx, b + dx, y, q[1]);
    }
  }
}

// ---------- Texte ----------

static uint16_t suivant(const char *&s) {  // décode un caractère UTF-8 (jusqu'à 3 octets)
  const uint8_t a = *s++;
  if (a < 0x80) return a;
  if ((a & 0xE0) == 0xC0 && (*s & 0xC0) == 0x80) return (a & 0x1F) << 6 | (*s++ & 0x3F);
  if ((a & 0xF0) == 0xE0 && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80) {
    const uint16_t c = (a & 0x0F) << 12 | (s[0] & 0x3F) << 6 | (s[1] & 0x3F);
    s += 2;
    return c;
  }
  while ((*s & 0xC0) == 0x80) ++s;  // emoji ou octet invalide : ignoré
  return 0;
}

static const Glyphe *trouver(const Police &f, uint16_t code) {
  int a = 0, b = f.nb - 1;
  while (a <= b) {
    const int m = (a + b) / 2;
    if (f.glyphes[m].code == code) return &f.glyphes[m];
    if (f.glyphes[m].code < code) a = m + 1;
    else b = m - 1;
  }
  return nullptr;
}

int Toile::largeurTexte(const char *s, const Police &f, const char *fin) {
  int w = 0;
  while (*s && (!fin || s < fin))
    if (const Glyphe *g = trouver(f, suivant(s))) w += g->avance;
  return w;
}

void Toile::ligne(float cx, int y, const char *s, const char *fin, const Police &f, uint16_t c) {
  if (!visible(y - 4, y + f.ligne + 4)) return;
  int x = lroundf(cx - largeurTexte(s, f, fin) / 2.0f);
  while (*s && (!fin || s < fin)) {
    const Glyphe *g = trouver(f, suivant(s));
    if (!g) continue;
    const int haut = y + g->dy;
    for (int j = haut < y0 ? y0 - haut : 0; j < g->h && haut + j < y0 + h; ++j)
      for (int i = 0; i < g->l; ++i) {
        const uint32_t n = uint32_t(j) * g->l + i;
        const uint8_t o = f.points[g->debut + n / 2], a = n & 1 ? o & 15 : o >> 4;
        if (a) melange(x + g->dx + i, haut + j, c, a * 17);
      }
    x += g->avance;
  }
}

void Toile::texte(float cx, int y, const char *s, const Police &f, uint16_t c) { ligne(cx, y, s, nullptr, f, c); }

void Toile::paragraphe(int cx, int cy, int largeurMax, int lignesMax, const char *s, const Police &f, uint16_t c) {
  const char *debuts[8], *fins[8];
  int n = 0;
  if (lignesMax > 8) lignesMax = 8;
  while (*s && n < lignesMax) {
    while (*s == ' ') ++s;
    if (!*s) break;
    const char *fin = nullptr, *q = s;
    while (true) {  // avance mot par mot tant que la ligne tient
      const char *mot = q;
      while (*mot == ' ') ++mot;
      while (*mot && *mot != ' ') ++mot;
      if (fin && largeurTexte(s, f, mot) > largeurMax) break;
      fin = q = mot;
      if (!*mot) break;
    }
    debuts[n] = s;
    fins[n++] = fin;
    s = fin;
  }
  int y = cy - n * f.ligne / 2;
  for (int i = 0; i < n; ++i, y += f.ligne) ligne(cx, y, debuts[i], fins[i], f, c);
}
