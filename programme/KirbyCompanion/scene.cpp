#include "scene.h"
#include "config.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int C = TAILLE / 2;
static const uint16_t FOND = rgb(34, 22, 44), CREME = rgb(255, 243, 230), ROSE = rgb(255, 174, 201),
                      CORAIL = rgb(255, 110, 125), MENTHE = rgb(130, 225, 200), GRIS = rgb(165, 145, 180),
                      SOMBRE = rgb(66, 48, 80), OR = rgb(255, 205, 90), BLEU = rgb(120, 185, 255), BLANC = 0xFFFF;

static uint32_t melanger(uint32_t n) {  // nombre pseudo-aléatoire fixe pour chaque flocon ou confetti
  n = (n ^ 61) ^ (n >> 16);
  n *= 9;
  n ^= n >> 4;
  n *= 0x27d4eb2d;
  return n ^ n >> 15;
}

static void coeur(Toile &g, float x, float y, float s, uint16_t c) {
  g.disque(x - s * .5f, y, s * .56f, c);
  g.disque(x + s * .5f, y, s * .56f, c);
  for (int i = 0; i <= 6; ++i) {
    const float k = i / 6.0f, w = s * .92f * (1 - k);
    g.trait(x - w, y + s * (.22f + .85f * k), x + w, y + s * (.22f + .85f * k), s * .14f, c);
  }
}

static void lune(Toile &g, float x, float y, float r, uint16_t c, uint16_t fond) {
  g.disque(x, y, r, c);
  g.disque(x + r * .45f, y - r * .28f, r * .84f, fond);
}

static void points(Toile &g, const Compagnon &c) {
  int n = 0, k = 0;
  for (int i = 0; i < NB_PAGES; ++i) n += c.pageVisible(i);
  for (int i = 0; i < NB_PAGES; ++i) {
    if (!c.pageVisible(i)) continue;
    g.disque(C + (k++ - (n - 1) / 2.0f) * 17, 424, i == c.page ? 5 : 3, i == c.page ? ROSE : SOMBRE);
  }
}

static void dessinerQr(Toile &g, const Qr &q, int cy, int taille) {
  if (!q.cote) return;
  const int m = taille / (q.cote + 4), cote = m * q.cote, x0 = C - cote / 2, y0 = cy - cote / 2;
  g.rectangle(x0 - 2 * m, y0 - 2 * m, cote + 4 * m, cote + 4 * m, 8, BLANC);
  for (int y = 0; y < q.cote; ++y)
    for (int x = 0; x < q.cote; ++x)
      if (q.noir(x, y)) g.rectangle(x0 + x * m, y0 + y * m, m, m, 0, 0x0000);
}

static void note(Toile &g, float x, float y, float s, uint16_t c) {
  g.disque(x - 9 * s, y + 12 * s, 7 * s, c);
  g.disque(x + 11 * s, y + 8 * s, 7 * s, c);
  g.trait(x - 3.5f * s, y + 12 * s, x - 3.5f * s, y - 14 * s, 2 * s, c);
  g.trait(x + 16.5f * s, y + 8 * s, x + 16.5f * s, y - 18 * s, 2 * s, c);
  g.trait(x - 3.5f * s, y - 14 * s, x + 16.5f * s, y - 18 * s, 3.5f * s, c);
}

// Petits plats centrés sur (x, y), environ 44 pixels de haut pour s = 1.
static void plat(Toile &g, int quoi, float x, float y, float s) {
  static const uint16_t ROUGE = rgb(235, 60, 75), VERT = rgb(90, 175, 95), ORANGE = rgb(250, 145, 50),
                        BRUN = rgb(150, 95, 60), BLOND = rgb(225, 170, 105), JAUNE = rgb(255, 215, 95), VANILLE = rgb(255, 236, 205);
  const auto D = [&](float a, float b, float r, uint16_t c) { g.disque(x + a * s, y + b * s, r * s, c); };
  const auto T = [&](float a, float b, float d, float e, float r, uint16_t c) { g.trait(x + a * s, y + b * s, x + d * s, y + e * s, r * s, c); };
  const auto R = [&](float a, float b, float w, float h, float r, uint16_t c) { g.rectangle(x + a * s, y + b * s, w * s, h * s, r * s, c); };
  switch (quoi) {
    case FRAISE:
      for (int i = 0; i < 5; ++i) D(0, -4 + 5 * i, 16 - 2.7f * i, ROUGE);
      T(-9, -17, 0, -13, 3, VERT), T(9, -17, 0, -13, 3, VERT), T(0, -22, 0, -13, 2.5f, VERT);
      D(-7, -4, 1.6f, JAUNE), D(6, -5, 1.6f, JAUNE), D(0, 3, 1.6f, JAUNE), D(-5, 9, 1.6f, JAUNE), D(6, 8, 1.6f, JAUNE);
      break;
    case POMME:
      D(-7, 3, 14, VERT), D(7, 3, 14, VERT);
      T(0, -10, 3, -20, 2, BRUN), T(5, -16, 13, -19, 3, rgb(60, 130, 70)), D(-12, -3, 3, BLANC);
      break;
    case CAROTTE:
      for (int i = 0; i < 7; ++i) D(-10 + 4 * i, -8 + 4 * i, 10 - 1.3f * i, ORANGE);
      T(-15, -14, -22, -16, 3, VERT), T(-14, -15, -17, -23, 3, VERT), T(-15, -14, -23, -22, 3, VERT);
      break;
    case BISCUIT:
      D(0, 0, 20, BLOND);
      D(-8, -7, 3.5f, BRUN), D(7, -9, 3, BRUN), D(9, 5, 3.5f, BRUN), D(-3, 4, 3, BRUN), D(-10, 10, 2.5f, BRUN), D(3, 13, 2.5f, BRUN);
      break;
    case GLACE:
      for (int i = 0; i < 6; ++i) T(-10 + 2 * i, 2 + 4 * i, 10 - 2 * i, 2 + 4 * i, 2.4f, BLOND);
      D(0, -8, 13, VANILLE), D(-8, 0, 5, VANILLE), D(8, 0, 5, VANILLE), D(0, -21, 4.5f, ROUGE);
      break;
    case GATEAU:
      R(-19, -4, 38, 21, 5, BLOND), R(-19, -8, 38, 11, 5, VANILLE), R(-19, 6, 38, 4, 1, ROUGE), D(0, -14, 6, ROUGE);
      break;
    case PASTEQUE:
      for (int i = 0; i < 6; ++i) T(-18 + 3.2f * i, 6 - 4.6f * i, 18 - 3.2f * i, 6 - 4.6f * i, 2.8f, ROUGE);
      T(-19, 11, 19, 11, 3, BLANC), T(-19, 15, 19, 15, 3, VERT);
      D(-6, 1, 1.8f, FOND), D(6, 1, 1.8f, FOND), D(0, -8, 1.8f, FOND);
      break;
    default:
      for (int i = 0; i < 6; ++i) T(-18 + 5.4f * i, -5 - 2 * i, 18, -5 - 2 * i, 2, JAUNE);
      R(-20, -5, 40, 20, 3, JAUNE);
      D(-9, 5, 4, ORANGE), D(6, 1, 3, ORANGE), D(9, 9, 3.5f, ORANGE);
  }
}

static void bulleTexte(Toile &g, const char *s, int y) {
  const int l = Toile::largeurTexte(s, PETITE) + 44;
  g.rectangle(C - l / 2, y, l, 46, 23, BLANC);
  g.texte(C, y + 5, s, PETITE, FOND);
}

// ---------- Visage ----------

static void visage(Toile &g, const Compagnon &c) {
  const uint32_t t = c.t;
  Transformation v;
  v.dx = c.regardX, v.dy = c.regardY;
  v.yeux = c.yeux;
  switch (c.cerveau.etat) {
    case STATE_HAPPY: v.dy += 5 * sinf(t / 110.0f); break;
    case STATE_ANGRY: v.dx += (t / 60) % 2 ? 3 : -3; break;
    case STATE_DIZZY: v.vague = 13, v.phase = t / 170.0f; break;
    case STATE_SLEEP: v.dy += 5 * sinf(t / 1100.0f); break;
    default:          v.dy += 3 * sinf(t / 900.0f);
  }
  Image image = c.cerveau.image;
  v.dx += 7 * c.doigt.chatouille * sinf(t / 22.0f);  // elle se tortille
  v.tireX = c.doigt.tireX, v.tireY = c.doigt.tireY;
  v.tireCx = c.doigt.x0, v.tireCy = c.doigt.y0;
  if (c.vent > .05f) {  // le souffle la fait onduler et reculer
    v.vague = 20 * c.vent, v.phase = t / 60.0f;
    v.echelleY = 1 - .08f * c.vent;
  }
  const uint32_t age = t - c.changementImage;
  if (age < 170 && c.vent <= .05f) {  // petit rebond : l'ancien visage s'écrase, le nouveau se déplie
    if (age < 70) image = c.imagePrecedente;
    v.echelleY = 1 - .22f * sinf(3.14159f * age / 170);
  }
  g.image(image, v);

  if (c.cerveau.etat == STATE_SLEEP && !c.alerte[0]) {
    for (int i = 0; i < 3; ++i) {
      const float p = fmodf(t / 4200.0f + i / 3.0f, 1), x = C + 140 + 15 * p + 8 * sinf(p * 12), r = 5 + 13 * p;
      g.disque(x, C - 50 - 100 * p, r, BLANC);
      g.disque(x, C - 50 - 100 * p, r - 3, ROSE);
    }
    if (c.entree.heure.valide) {
      char s[8];
      snprintf(s, sizeof s, "%02d:%02d", c.entree.heure.h, c.entree.heure.m);
      g.texte(C, 325, s, GRANDE, BLANC);
    }
  }
  if (c.neige)
    for (int i = 0; i < 34; ++i) {
      const uint32_t n = melanger(i + 1);
      const float r = 2 + (n >> 8) % 4, y = fmodf(t * (.02f + r * .008f) + n % 500, 500) - 15;
      g.disque(n % 466 + 14 * sinf(t / 900.0f + i), y, r, BLANC);
    }
  if (c.fete) {
    static const uint16_t COULEURS[] = {OR, MENTHE, BLEU, CORAIL, BLANC};
    for (int i = 0; i < 36; ++i) {
      const uint32_t n = melanger(i + 77);
      const float y = fmodf(t * (.05f + (n >> 6) % 5 * .012f) + n % 500, 500) - 15, x = n % 466 + 20 * sinf(t / 500.0f + i);
      const float a = t / 200.0f + i;
      g.trait(x - 6 * cosf(a), y - 6 * sinf(a), x + 6 * cosf(a), y + 6 * sinf(a), 2.5f, COULEURS[i % 5]);
    }
  }
  if (c.minuteurMarche)  // le minuteur continue pendant qu'on joue avec elle
    g.arc(C, C, 226, 7, c.minuteurReste / float(c.minuteurTotal), c.minuteurPause ? MENTHE : CORAIL);
  if ((c.vent > .05f && !c.ventDoigt) || (c.souffleRetour && t - c.souffleRetour < 1300)) {  // traits de vent, aller ou retour
    const bool retourne = c.vent <= .05f;
    const float force = retourne ? .8f : c.vent;
    for (int i = 0; i < 12; ++i) {
      const uint32_t n = melanger(i + 40);
      float p = fmodf(t / (520.0f - 250 * force) + (n % 100) / 100.0f, 1);
      if (!retourne) p = 1 - p;  // vers elle, ou depuis elle
      const float a = (n >> 8) % 628 / 100.0f, r = 90 + 170 * p, l = 20 + 26 * force;
      g.trait(C + r * cosf(a), C + r * sinf(a), C + (r + l) * cosf(a), C + (r + l) * sinf(a), 2 + 2 * force, BLANC);
    }
  }
  if (c.bulleFaim()) {  // elle pense à manger : toucher la bulle ouvre le repas
    g.disque(C + 66, 134, 7, BLANC);
    g.disque(C + 82, 117, 11, BLANC);
    g.disque(C + 113, 82, 38, BLANC);
    plat(g, c.jeux.prefere, C + 113, 83 + 2 * sinf(t / 300.0f), 1.05f);
  }
  if (c.entree.spotify && c.entree.spotify->phase == EtatSpotify::PRET && c.entree.spotify->joue && !c.alerte[0])
    for (int i = 0; i < 3; ++i) {  // elle écoute la musique avec toi
      const float p = fmodf(t / 3600.0f + i / 3.0f, 1);
      note(g, (i & 1 ? C - 165 : C + 160) + 12 * sinf(p * 9 + i), 190 - 120 * p, .55f + .35f * p, BLANC);
    }
  if (int32_t(c.coeursJusqua - t) > 0)  // des cœurs montent du doigt qui la caresse
    for (int i = 0; i < 5; ++i) {
      const float p = fmodf(t / 1500.0f + i / 5.0f, 1);
      coeur(g, c.doigt.x + (i - 2) * 26 + 9 * sinf(p * 8 + i), c.doigt.y - 30 - 120 * p, 13 * sinf(3.14159f * p), CORAIL);
    }
  if (c.question) {
    g.rectangle(C - 165, 286, 330, 48, 24, BLANC);
    g.texte(C, 292, c.question->texte, PETITE, FOND);
    g.rectangle(C - 150, 344, 144, 52, 26, MENTHE);
    g.rectangle(C + 6, 344, 144, 52, 26, CORAIL);
    g.texte(C - 78, 352, c.question->a, PETITE, FOND);
    g.texte(C + 78, 352, c.question->b, PETITE, FOND);
  }
  if (c.nuit && !c.alerte[0]) {  // rappel : les sons sont coupés
    g.disque(C, 34, 17, FOND);
    lune(g, C - 1, 35, 10, OR, FOND);
  }
  if (c.alerte[0]) {
    g.rectangle(C - 153, 328, 306, 82, 32, BLANC);
    g.paragraphe(C, 369, 280, 2, c.alerte, PETITE, FOND);
  }
}

// ---------- Horloge ----------

static void horloge(Toile &g, const Compagnon &c) {
  static const char *const JOURS[] = {"dimanche", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi"};
  static const char *const MOIS[] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet",
                                     "août", "septembre", "octobre", "novembre", "décembre"};
  g.fond(FOND);
  const Heure &h = c.entree.heure;
  if (!h.valide) {
    g.texte(C, 130, "--:--", ENORME, SOMBRE);
    g.paragraphe(C, 310, 330, 3, "Pour avoir l'heure, connecte-moi au WiFi : garde le doigt 8 secondes.", PETITE, CREME);
    return;
  }
  char s[48];
  snprintf(s, sizeof s, "%s %d %s", JOURS[h.jsem % 7], h.jour, MOIS[(h.mois + 11) % 12]);
  g.texte(C, 118, s, PETITE, ROSE);
  snprintf(s, sizeof s, "%02d:%02d", h.h, h.m);
  g.texte(C, 150, s, ENORME, CREME);
  if (c.entree.meteo.valide) {
    snprintf(s, sizeof s, "%ld° à %s", lroundf(c.entree.meteo.temperature), c.entree.meteo.ville);
    g.paragraphe(C, 318, 300, 1, s, PETITE, GRIS);
  }
  if (c.config.reveilActif) {
    snprintf(s, sizeof s, "Réveil à %d:%02d", c.config.reveilH, c.config.reveilM);
    g.texte(C, 345, s, PETITE, GRIS);
  }
  g.arc(C, C, 220, 6, 1, SOMBRE);
  g.arc(C, C, 220, 6, (h.s + 1) / 60.0f, ROSE);
}

// ---------- Météo ----------

static void nuage(Toile &g, float x, float y, float s, uint16_t c) {
  g.disque(x - 34 * s, y + 6 * s, 22 * s, c);
  g.disque(x - 4 * s, y - 12 * s, 32 * s, c);
  g.disque(x + 34 * s, y + 4 * s, 24 * s, c);
  g.rectangle(x - 56 * s, y + 2 * s, 114 * s, 27 * s, 13 * s, c);
}

static void soleil(Toile &g, float x, float y, float s, float a) {
  for (int i = 0; i < 8; ++i) {
    const float b = a + i * .7854f;
    g.trait(x + 42 * s * cosf(b), y + 42 * s * sinf(b), x + 54 * s * cosf(b), y + 54 * s * sinf(b), 4 * s, OR);
  }
  g.disque(x, y, 31 * s, OR);
}

static void meteo(Toile &g, const Compagnon &c) {
  g.fond(FOND);
  const Meteo &m = c.entree.meteo;
  if (!m.valide) {
    nuage(g, C, 140, 1.2f, SOMBRE);
    g.paragraphe(C, 270, 330, 4, c.config.ville[0] ? "La météo arrive dès que le WiFi est connecté."
                 : "Pour la météo, indique ta ville dans les réglages : garde le doigt 8 secondes.", PETITE, CREME);
    return;
  }
  const float a = c.t / 4000.0f, y = 112;
  const int k = m.code;
  const char *quoi;
  if (k <= 2) {
    quoi = k == 0 ? (m.jour ? "Grand soleil" : "Ciel dégagé") : "Éclaircies";
    if (m.jour) {
      soleil(g, k ? C + 24 : C, k ? y - 14 : y, 1, a);
    } else {
      g.disque(C, y, 38, CREME);
      g.disque(C + 17, y - 11, 32, FOND);
    }
    if (k) nuage(g, C - 16, y + 18, .9f, CREME);
  } else {
    nuage(g, C, y, 1.2f, k == 3 || k == 45 || k == 48 ? CREME : GRIS);
    const bool flocons = (k >= 71 && k <= 77) || k == 85 || k == 86;
    if (k == 3) quoi = "Couvert";
    else if (k == 45 || k == 48) {
      quoi = "Brouillard";
      for (int i = 0; i < 2; ++i) g.trait(C - 55 + 12 * i, y + 48 + 14 * i, C + 45 + 12 * i, y + 48 + 14 * i, 4, GRIS);
    } else {
      quoi = flocons ? "Neige" : k >= 95 ? "Orage" : k >= 80 ? "Averses" : k >= 61 ? "Pluie" : "Bruine";
      for (int i = 0; i < 4; ++i) {
        const float p = fmodf(c.t / (flocons ? 1800.0f : 700.0f) + i * .37f, 1), x = C - 45 + 30 * i;
        if (flocons) g.disque(x, y + 42 + 26 * p, 5, BLANC);
        else g.trait(x, y + 42 + 24 * p, x - 4, y + 52 + 24 * p, 3, BLEU);
      }
      if (k >= 95) {
        g.trait(C + 8, y + 26, C - 10, y + 52, 5, OR);
        g.trait(C - 10, y + 52, C + 10, y + 50, 5, OR);
        g.trait(C + 10, y + 50, C - 8, y + 78, 5, OR);
      }
    }
  }
  char s[64];
  snprintf(s, sizeof s, "%ld°", lroundf(m.temperature));
  g.texte(C + 8, 180, s, ENORME, CREME);
  g.texte(C, 306, quoi, MOYENNE, ROSE);
  snprintf(s, sizeof s, "%d° / %d°", m.mini, m.maxi);
  g.texte(C, 352, s, PETITE, GRIS);
  g.paragraphe(C, 398, 250, 1, m.ville, PETITE, GRIS);
}

// ---------- Minuteur ----------

static void minuteur(Toile &g, const Compagnon &c) {
  g.fond(FOND);
  const uint16_t couleur = c.minuteurPause ? MENTHE : CORAIL;
  g.arc(C, C, 212, 16, 1, SOMBRE);
  g.arc(C, C, 212, 16, c.minuteurReste / float(c.minuteurTotal), couleur);
  const uint32_t s = (c.minuteurReste + 999) / 1000;
  char texte[12];
  snprintf(texte, sizeof texte, "%02lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
  g.texte(C, 118, c.minuteurPause ? "Pause" : "Concentration", MOYENNE, couleur);
  g.texte(C, 158, texte, ENORME, CREME);
  if (c.minuteurMarche) g.texte(C, 318, "Touche : arrêter", PETITE, GRIS);
  else {
    g.texte(C, 308, "Touche : lancer", PETITE, GRIS);
    if (!c.minuteurPause) g.texte(C, 342, "Glisse : durée", PETITE, GRIS);
  }
}

// ---------- Messages ----------

static void messages(Toile &g, const Compagnon &c) {
  g.fond(FOND);
  coeur(g, C, 86, 24 + 2 * sinf(c.t / 300.0f), CORAIL);
  const char *m = c.message[0] ? c.message : "Ajoute tes messages dans les réglages.";
  const bool court = Toile::largeurTexte(m, MOYENNE) < 1150;
  g.paragraphe(C, 240, 360, court ? 5 : 7, m, court ? MOYENNE : PETITE, CREME);
  g.texte(C, 382, "Touche : un autre", PETITE, GRIS);
}

// ---------- Mini-jeu ----------

static void bulles(Toile &g, const Compagnon &c) {
  char s[40];
  if (c.jeu == Compagnon::JEU_PARTIE) {
    for (const Bulle &b : c.bulles) {
      const uint16_t couleur = b.type == 1 ? OR : b.type == 2 ? GRIS : MENTHE;
      if (b.eclatee) {
        const float p = (c.t - b.eclatee) / 220.0f;
        for (int i = 0; i < 8 && p < 1; ++i)
          g.disque(b.x + (b.r + 28 * p) * cosf(i * .785f), b.y + (b.r + 28 * p) * sinf(i * .785f), 5 * (1 - p), couleur);
        continue;
      }
      if (b.type == 2)
        for (int i = 0; i < 10; ++i) {
          const float a = i * .628f + c.t / 900.0f;
          g.trait(b.x + b.r * .8f * cosf(a), b.y + b.r * .8f * sinf(a), b.x + (b.r + 7) * cosf(a), b.y + (b.r + 7) * sinf(a), 3, GRIS);
        }
      g.disque(b.x, b.y, b.r, couleur);
      if (b.type != 2) {
        g.disque(b.x, b.y, b.r - 5, FOND);
        g.disque(b.x, b.y, b.r - 5, couleur, 90);
        g.disque(b.x - b.r * .35f, b.y - b.r * .35f, b.r * .16f, BLANC);
      }
    }
    snprintf(s, sizeof s, "%d", c.score);
    g.texte(C, 28, s, GRANDE, CREME);
    g.arc(C, C, 226, 8, c.jeuReste / 30000.0f, ROSE);
    return;
  }
  if (c.jeu == Compagnon::JEU_ACCUEIL) {
    g.texte(C, 92, "Pluie de bulles", MOYENNE, ROSE);
    g.disque(C - 95, 190, 24, MENTHE);
    g.disque(C, 190, 24, OR);
    g.disque(C + 95, 190, 24, GRIS);
    for (int i = 0; i < 10; ++i) g.trait(C + 95 + 20 * cosf(i * .628f), 190 + 20 * sinf(i * .628f), C + 95 + 31 * cosf(i * .628f), 190 + 31 * sinf(i * .628f), 3, GRIS);
    g.texte(C - 95, 222, "+1", PETITE, CREME);
    g.texte(C, 222, "+3", PETITE, CREME);
    g.texte(C + 95, 222, "-2", PETITE, CREME);
  } else {
    g.texte(C, 92, c.nouveauRecord ? "Nouveau record !" : "Terminé !", MOYENNE, c.nouveauRecord ? OR : ROSE);
    snprintf(s, sizeof s, "%d", c.score);
    g.texte(C, 135, s, ENORME, CREME);
  }
  snprintf(s, sizeof s, "Record : %u", c.souvenirs.record);
  g.texte(C, 290, s, PETITE, GRIS);
  g.texte(C, 335, c.jeu == Compagnon::JEU_ACCUEIL ? "Touche : jouer" : "Touche : rejouer", PETITE, CREME);
}

// ---------- Autres activités ----------

static const uint16_t VIOLET = rgb(190, 150, 255);
static const uint16_t TOUCHES[] = {CORAIL, OR, MENTHE, BLEU, VIOLET, rgb(240, 90, 160), rgb(255, 150, 70), rgb(80, 190, 190)};

static void de(Toile &g, float x, float y, float r, int v, uint16_t fond, uint16_t point) {  // r : demi-côté
  g.rectangle(x - r, y - r, 2 * r, 2 * r, r * .32f, fond);
  const float d = r * .52f, p = r * .17f;
  if (v & 1) g.disque(x, y, p, point);
  if (v >= 2) g.disque(x - d, y - d, p, point), g.disque(x + d, y + d, p, point);
  if (v >= 4) g.disque(x + d, y - d, p, point), g.disque(x - d, y + d, p, point);
  if (v == 6) g.disque(x - d, y, p, point), g.disque(x + d, y, p, point);
}

static void eclair(Toile &g, float x, float y, float s, uint16_t c) {
  g.trait(x + 7 * s, y - 22 * s, x - 9 * s, y + 3 * s, 4 * s, c);
  g.trait(x - 9 * s, y + 3 * s, x + 9 * s, y - 2 * s, 4 * s, c);
  g.trait(x + 9 * s, y - 2 * s, x - 7 * s, y + 23 * s, 4 * s, c);
}

static void menu(Toile &g) {
  static const char *const NOMS[] = {"", "Bulles", "Écho", "Réflexe", "Boule", "Dés", "Musique", "Repas"};
  g.texte(C, 16, "On joue ?", PETITE, ROSE);
  for (int i = 0; i < NB_ACTIVITES - 1; ++i) {
    int a, x, y;
    Jeux::placeTuile(i, a, x, y);
    g.disque(x, y, 40, SOMBRE);
    switch (a) {
      case ACT_BULLES:
        g.disque(x - 7, y + 5, 18, MENTHE);
        g.disque(x - 7, y + 5, 14, SOMBRE);
        g.disque(x + 15, y - 13, 10, OR);
        break;
      case ACT_ECHO:
        for (int k = 0; k < 4; ++k) g.disque(x + (k & 1 ? 12 : -12), y + (k & 2 ? 12 : -12), 10, TOUCHES[k]);
        break;
      case ACT_REFLEXE: eclair(g, x, y, .9f, OR); break;
      case ACT_BOULE:
        g.disque(x, y, 24, VIOLET);
        g.disque(x - 8, y - 9, 5, BLANC);
        break;
      case ACT_DES: de(g, x, y, 21, 5, CREME, FOND); break;
      case ACT_REPAS: plat(g, FRAISE, x, y + 2, 1.15f); break;
      default: note(g, x - 3, y + 3, 1.05f, BLEU);
    }
    g.texte(x, y + 38, NOMS[a], PETITE, CREME);
  }
}

static void retour(Toile &g, uint16_t fond, uint16_t trait) {
  g.disque(C, RETOUR_Y, 21, fond);
  g.trait(C + 4, RETOUR_Y - 9, C - 6, RETOUR_Y, 2.5f, trait);
  g.trait(C - 6, RETOUR_Y, C + 4, RETOUR_Y + 9, 2.5f, trait);
}

static void echo(Toile &g, const Compagnon &c) {
  const Jeux &j = c.jeux;
  char s[40];
  if (j.phase == Jeux::ACCUEIL) {
    g.texte(C, 80, "Écho", MOYENNE, ROSE);
    for (int i = 0; i < 4; ++i) g.disque(C + (i - 1.5f) * 58, 165, 21, TOUCHES[i]);
    g.paragraphe(C, 245, 330, 2, "Regarde la suite de couleurs, puis répète-la.", PETITE, CREME);
    if (c.souvenirs.echo) {
      snprintf(s, sizeof s, "Record : %u", c.souvenirs.echo);
      g.texte(C, 296, s, PETITE, GRIS);
    }
    g.texte(C, 338, "Touche : jouer", PETITE, CREME);
    return;
  }
  for (int i = 0; i < 4; ++i) {
    const float x = C + (i & 1 ? 92 : -92), y = C + (i & 2 ? 92 : -92);
    const bool oui = j.allume == i;
    g.disque(x, y, oui ? 80 : 74, TOUCHES[i]);
    if (!oui) g.disque(x, y, 74, FOND, 150);
  }
  if (j.phase == Jeux::FIN) {
    g.rectangle(C - 150, C - 66, 300, 132, 40, FOND);
    g.texte(C, C - 58, j.nouveauRecord ? "Nouveau record !" : "Perdu !", PETITE, j.nouveauRecord ? OR : ROSE);
    snprintf(s, sizeof s, j.longueur > 1 ? "%d couleurs" : "%d couleur", j.longueur);
    g.texte(C, C - 27, s, MOYENNE, CREME);
    g.texte(C, C + 25, "Touche : rejouer", PETITE, GRIS);
  } else {
    snprintf(s, sizeof s, "%d", j.longueur);
    g.texte(C, C - 25, s, MOYENNE, CREME);
    g.texte(C, 28, j.phase == Jeux::MONTRE ? "Regarde…" : "À toi !", PETITE, CREME);
  }
}

static void reflexe(Toile &g, const Compagnon &c) {
  const Jeux &j = c.jeux;
  char s[40];
  if (j.phase == Jeux::MONTRE) {
    g.disque(C, C, 60 + 4 * sinf(c.t / 260.0f), SOMBRE);
    g.texte(C, C - 18, "Attends…", PETITE, CREME);
    return;
  }
  if (j.phase == Jeux::ATTEND) {
    g.fond(MENTHE);
    g.texte(C, C - 24, "Touche !", MOYENNE, FOND);
    return;
  }
  if (j.phase == Jeux::ACCUEIL) {
    g.texte(C, 80, "Réflexe", MOYENNE, ROSE);
    eclair(g, C, 170, 1.4f, OR);
    g.paragraphe(C, 250, 330, 2, "Touche l'écran dès qu'il devient vert.", PETITE, CREME);
  } else if (j.duree > 0) {
    snprintf(s, sizeof s, "%d", j.duree);
    g.texte(C, 80, j.nouveauRecord ? "Nouveau record !" : j.duree < 260 ? "Un éclair !" : j.duree < 400 ? "Bien joué !" : "Tranquille…", MOYENNE,
            j.nouveauRecord ? OR : ROSE);
    g.texte(C, 128, s, ENORME, CREME);
    g.texte(C, 255, "millisecondes", PETITE, GRIS);
  } else {
    g.texte(C, 150, j.duree == -1 ? "Trop tôt !" : "Tu dors ?", MOYENNE, CORAIL);
    g.paragraphe(C, 230, 300, 2, j.duree == -1 ? "Attends que l'écran devienne vert." : "L'écran était vert…", PETITE, CREME);
  }
  if (c.souvenirs.reflexe) {
    snprintf(s, sizeof s, "Record : %u ms", c.souvenirs.reflexe);
    g.texte(C, 296, s, PETITE, GRIS);
  }
  g.texte(C, 338, j.phase == Jeux::ACCUEIL ? "Touche : jouer" : "Touche : rejouer", PETITE, CREME);
}

static void boule(Toile &g, const Compagnon &c) {
  const Jeux &j = c.jeux;
  const bool brasse = j.phase == Jeux::MONTRE;
  const float x = C + (brasse ? 7 * sinf(c.t / 28.0f) : 0), y = 212 + (brasse ? 5 * cosf(c.t / 23.0f) : 0);
  g.disque(x, y, 168, SOMBRE);
  g.disque(x, y, 160, VIOLET);
  g.disque(x, y, 132, FOND);
  for (int i = 0; i < 12; ++i) {  // poussière d'étoiles
    const uint32_t n = melanger(i + 5);
    const float a = n % 628 / 100.0f + c.t / (brasse ? 160.0f : 4000.0f), r = 40 + (n >> 10) % 82;
    g.disque(x + r * cosf(a), y + r * sinf(a), 2 + n % 3, i % 3 ? SOMBRE : VIOLET);
  }
  g.disque(x - 100, y - 104, 9, BLANC);
  if (j.phase == Jeux::ACCUEIL) g.paragraphe(C, 212, 215, 4, "Pose une question à voix haute, puis secoue-moi.", PETITE, CREME);
  else if (j.phase == Jeux::FIN) g.paragraphe(C, 212, 220, 4, Jeux::texteReponse(j.reponse), MOYENNE, OR);
}

static void des(Toile &g, const Compagnon &c) {
  const Jeux &j = c.jeux;
  const bool roule = j.phase == Jeux::MONTRE;
  const float r = j.des == 1 ? 82 : 64;
  for (int i = 0; i < j.des; ++i) {
    const float x = j.des == 1 ? C : C + (i ? 82 : -82), p = c.t / 45.0f + i * 2;
    const int v = roule ? 1 + (c.t / 70 + i * 3) % 6 : j.valeurs[i];
    de(g, x + (roule ? 10 * sinf(p) : 0), 195 - (roule ? 16 * fabsf(cosf(p)) : 0), r, v, i ? ROSE : CREME, FOND);
  }
  char s[24];
  if (j.phase == Jeux::FIN) {
    if (j.des == 2) snprintf(s, sizeof s, "Total : %d", j.valeurs[0] + j.valeurs[1]);
    else snprintf(s, sizeof s, "%d !", j.valeurs[0]);
    g.texte(C, 290, s, MOYENNE, OR);
  } else {
    g.texte(C, 295, roule ? "Ça roule…" : "Secoue ou touche", PETITE, CREME);
  }
  g.texte(C, 345, j.des == 1 ? "Glisse en haut : 2 dés" : "Glisse en haut : 1 dé", PETITE, GRIS);
}

static void musique(Toile &g, const Compagnon &c) {
  const Jeux &j = c.jeux;
  const uint32_t age = c.t - j.allumeEn;
  Transformation v;
  if (j.allumeEn && age < 1500) {  // elle danse sur la dernière note
    const float k = 1 - age / 1500.0f;
    v.dy = -12 * k * fabsf(sinf(age / 120.0f));
    v.dx = 10 * k * sinf(age / 170.0f) * (j.allume & 1 ? 1 : -1);
    v.vague = j.rejoue ? 7 * k : 0;
    v.phase = c.t / 150.0f;
  }
  g.image(j.visage, v);
  for (int i = 0; i < NB_NOTES; ++i) {
    const float a = (i + .5f) * 6.2831853f / NB_NOTES, x = C + 194 * sinf(a), y = C - 194 * cosf(a);
    const bool oui = j.allume == i;
    g.disque(x, y, oui ? 37 : 31, BLANC);
    g.disque(x, y, oui ? 33 : 26, TOUCHES[i]);
  }
  const char *s = c.nuit ? "Chut, c'est la nuit" : j.rejoue ? "À moi !" : !j.allumeEn ? "Touche les ronds" : nullptr;
  if (s) {
    g.rectangle(C - 120, 316, 240, 44, 22, BLANC);
    g.texte(C, 320, s, PETITE, FOND);
  }
}

static void repas(Toile &g, const Compagnon &c) {
  const Jeux &j = c.jeux;
  const uint32_t age = c.t - j.debut;
  const bool mange = j.phase == Jeux::MONTRE;
  Transformation v;
  v.dy = -14 + (mange ? 7 * fabsf(sinf(age / 75.0f)) : 3 * sinf(c.t / 500.0f));  // remonte un peu pour laisser la place
  if (mange) v.echelleY = 1 - .05f * fabsf(sinf(age / 75.0f));
  if (j.tenu >= 0) v.dx = (j.doigtX - C) * .08f, v.dy += (j.doigtY - C) * .05f;
  g.image(j.visage, v);
  g.arc(C, C, 226, 8, 1, BLANC);
  g.arc(C, C, 226, 8, c.souvenirs.satiete / 100.0f, CORAIL);
  if (mange) {
    for (int i = 0; i < 9; ++i) {  // miettes
      const uint32_t n = melanger(i + 11);
      const float p = fmodf(age / 450.0f + i / 9.0f, 1), a = 3.5f + n % 240 / 100.0f;
      g.disque(C + 95 * p * cosf(a), 262 + 60 * p * sinf(a) + 95 * p * p, 5 * (1 - p), i % 2 ? OR : CORAIL);
    }
  }
  for (int i = 0; i < NB_CHOIX; ++i) {
    int x, y;
    Jeux::placePlat(i, x, y);
    g.disque(x, y, 37, BLANC);
    if (i != j.tenu && !(mange && i == j.plat())) plat(g, j.choix[i], x, y, 1.15f);
  }
  if (j.mot[0]) bulleTexte(g, j.mot, 38);
  if (j.tenu >= 0) plat(g, j.choix[j.tenu], j.doigtX, j.doigtY - 12, 1.8f);
}

static void jeux(Toile &g, const Compagnon &c) {
  g.fond(FOND);
  switch (c.jeux.act) {
    case ACT_MENU:    menu(g); return;
    case ACT_BULLES:  bulles(g, c); break;
    case ACT_ECHO:    echo(g, c); break;
    case ACT_REFLEXE: reflexe(g, c); break;
    case ACT_BOULE:   boule(g, c); break;
    case ACT_DES:     des(g, c); break;
    case ACT_REPAS:   repas(g, c); break;
    default:          musique(g, c);
  }
  const bool cache = c.jeux.act == ACT_BULLES ? c.jeu == Compagnon::JEU_PARTIE : c.jeux.act == ACT_REFLEXE && c.jeux.actif();
  const bool clair = c.jeux.act == ACT_MUSIQUE || c.jeux.act == ACT_REPAS;
  if (!cache) retour(g, clair ? BLANC : SOMBRE, clair ? FOND : CREME);
}

// ---------- Spotify ----------

static void ligneCoupee(Toile &g, int y, int largeur, const char *s, const Police &f, uint16_t c) {  // finit par … si trop long
  if (Toile::largeurTexte(s, f) <= largeur) {
    g.texte(C, y, s, f, c);
    return;
  }
  char b[110];
  int n = snprintf(b, sizeof b - 4, "%s", s);
  if (n > int(sizeof b) - 5) n = sizeof b - 5;
  do {
    while (n > 0 && (b[n - 1] & 0xC0) == 0x80) --n;
    if (n > 0) --n;
    while (n > 0 && b[n - 1] == ' ') --n;
    strcpy(b + n, "…");
  } while (n > 0 && Toile::largeurTexte(b, f) > largeur);
  g.texte(C, y, b, f, c);
}

static void spotify(Toile &g, const Compagnon &c) {
  static const uint16_t VERT = rgb(30, 215, 96);
  g.fond(FOND);
  static const EtatSpotify VIDE;
  const EtatSpotify &e = c.entree.spotify ? *c.entree.spotify : VIDE;
  g.texte(C, 10, "Spotify", PETITE, VERT);
  if (e.phase == EtatSpotify::A_LIER) {
    g.paragraphe(C, 82, 305, 2, e.message[0] ? e.message : "Scanne, avec ton téléphone sur le même WiFi", PETITE, CREME);
    dessinerQr(g, e.qr, 236, 210);
    g.paragraphe(C, 372, 300, 1, e.adresse, PETITE, GRIS);
    return;
  }
  if (e.phase != EtatSpotify::PRET) {
    note(g, C - 4, 150, 2.4f, SOMBRE);
    g.paragraphe(C, 280, 330, 4,
                 e.message[0] ? e.message
                 : e.phase == EtatSpotify::RIEN ? "Lance une musique sur Spotify, elle s'affichera ici."
                                                : "J'attends la connexion au WiFi…", PETITE, CREME);
    return;
  }
  const int haut = 46, x0 = C - COTE_POCHETTE / 2;
  if (e.pochette) {
    g.photo(x0, haut, COTE_POCHETTE, e.pochette);
  } else {
    g.rectangle(x0, haut, COTE_POCHETTE, COTE_POCHETTE, 0, SOMBRE);
    note(g, C - 5, haut + COTE_POCHETTE / 2, 2.4f, GRIS);
  }
  ligneCoupee(g, 238, 390, e.titre, MOYENNE, CREME);
  ligneCoupee(g, 281, 390, e.artiste, PETITE, ROSE);
  if (e.message[0]) g.paragraphe(C, 325, 380, 1, e.message, PETITE, OR);
  else ligneCoupee(g, 309, 370, e.album, PETITE, GRIS);
  uint32_t p = e.progres + (e.joue ? c.t - e.recu : 0);
  if (p > e.duree) p = e.duree;
  g.rectangle(C - 150, 346, 300, 6, 3, SOMBRE);
  if (e.duree) g.rectangle(C - 150, 346, fmaxf(6, 300.0f * p / e.duree), 6, 3, VERT);
  const int y = 382;
  g.disque(C, y, 24, CREME);
  if (e.joue) {
    g.rectangle(C - 9, y - 10, 6, 20, 2, FOND);
    g.rectangle(C + 3, y - 10, 6, 20, 2, FOND);
  } else {
    for (int i = 0; i < 9; ++i) g.trait(C - 6 + 2 * i, y - 10 + 1.2f * i, C - 6 + 2 * i, y + 10 - 1.2f * i, 1.5f, FOND);
  }
  for (int s = -1; s <= 1; s += 2) {
    const float x = C + s * 82;
    for (int i = 0; i < 8; ++i) g.trait(x + s * (-8 + 2 * i), y - 10 + 1.3f * i, x + s * (-8 + 2 * i), y + 10 - 1.3f * i, 1.5f, CREME);
    g.trait(x + s * 10, y - 10, x + s * 10, y + 10, 2, CREME);
  }
}

// ---------- Nous ----------

static void nous(Toile &g, const Compagnon &c) {
  g.fond(FOND);
  const uint32_t n = c.souvenirs.calins;
  const int niveau = n >= 2000 ? 4 : n >= 700 ? 3 : n >= 200 ? 2 : n >= 50 ? 1 : 0;
  static const char *const NOMS[] = {"On fait connaissance", "Copains", "Très copains", "Complices", "Inséparables"};
  static const int SEUILS[] = {0, 50, 200, 700, 2000};
  for (int i = 0; i < 5; ++i) coeur(g, C + (i - 2) * 46, 104, 15, i <= niveau ? CORAIL : SOMBRE);
  g.texte(C, 138, NOMS[niveau], MOYENNE, ROSE);
  char s[64];
  snprintf(s, sizeof s, "%lu", (unsigned long)n);
  g.texte(C, 186, s, GRANDE, CREME);
  g.texte(C, 262, n > 1 ? "câlins" : "câlin", PETITE, GRIS);
  if (niveau < 4) {
    const float k = (n - SEUILS[niveau]) / float(SEUILS[niveau + 1] - SEUILS[niveau]);
    g.rectangle(C - 110, 308, 220, 12, 6, SOMBRE);
    g.rectangle(C - 110, 308, fmaxf(12, 220 * k), 12, 6, CORAIL);
  }
  if (c.entree.heure.valide && c.souvenirs.premierJour) {
    const long j = c.entree.heure.jourAbsolu - c.souvenirs.premierJour + 1;
    snprintf(s, sizeof s, j > 1 ? "Ensemble depuis %ld jours" : "Notre premier jour !", j);
    g.texte(C, 345, s, PETITE, CREME);
  }
}

// ---------- Mode nuit ----------

static void nuit(Toile &g, const Compagnon &c) {
  const uint16_t ciel = rgb(38, 44, 96), bouton = c.nuit ? ciel : SOMBRE;
  g.fond(FOND);
  g.texte(C, 38, "Mode nuit", MOYENNE, c.nuit ? OR : ROSE);
  g.disque(C, 190, 88, c.nuit ? OR : GRIS);
  g.disque(C, 190, 82, bouton);
  lune(g, C - 4, 192, 44, c.nuit ? OR : GRIS, bouton);
  if (c.nuit) {
    static const int ETOILES[][3] = {{44, -34, 5}, {24, 6, 4}, {52, 14, 3}, {-48, -44, 4}, {-54, 38, 3}};
    for (const auto &e : ETOILES) g.disque(C + e[0], 190 + e[1], e[2] * (.8f + .2f * sinf(c.t / 700.0f + e[0])), CREME);
  }
  g.texte(C, 284, c.nuit ? "Activé : je me tais" : "Désactivé", PETITE, CREME);
  const Config &r = c.config;
  char s[40];
  if (r.nuitDebut == r.nuitFin) snprintf(s, sizeof s, "Auto : jamais");
  else snprintf(s, sizeof s, "Auto : %d h à %d h", r.nuitDebut, r.nuitFin);
  g.texte(C - 32, 340, s, PETITE, r.nuitAuto ? CREME : GRIS);
  g.rectangle(C + 90, 340, 56, 30, 15, r.nuitAuto ? MENTHE : SOMBRE);
  g.disque(C + (r.nuitAuto ? 131 : 105), 355, 11, BLANC);
}

// ---------- Ensemble ----------

void dessinerScene(Toile &g, const Compagnon &c) {
  if (c.surVisage()) {
    visage(g, c);
  } else {
    switch (c.page) {
      case PAGE_HORLOGE:  horloge(g, c); break;
      case PAGE_METEO:    meteo(g, c); break;
      case PAGE_MINUTEUR: minuteur(g, c); break;
      case PAGE_MESSAGE:  messages(g, c); break;
      case PAGE_JEU:      jeux(g, c); break;
      case PAGE_SPOTIFY:  spotify(g, c); break;
      case PAGE_NUIT:     nuit(g, c); break;
      default:            nous(g, c);
    }
    if (c.page != PAGE_JEU || c.jeux.act == ACT_MENU) points(g, c);
  }
  if (int32_t(c.jaugeJusqua - c.t) > 0) {
    g.rectangle(C - 125, 52, 250, 62, 31, FOND);
    g.texte(C, 53, c.jaugeVolume ? "Volume" : "Luminosité", PETITE, CREME);
    g.rectangle(C - 90, 90, 180, 10, 5, SOMBRE);
    g.rectangle(C - 90, 90, fmaxf(10, 1.8f * c.jaugeValeur), 10, 5, ROSE);
  }
  if (c.cerveau.progression > 0) {
    const float p = c.cerveau.progression;
    g.arc(C, C, 224, 12, p, BLANC);
    g.rectangle(C - 90, 366, 180, 44, 22, FOND);
    g.texte(C, 370, "Réglages…", PETITE, CREME);
  }
}

void dessinerReglages(Toile &g, const EcranReglages &e) {
  g.fond(FOND);
  if (!e.ok) {
    g.paragraphe(C, C, 340, 4, "Le WiFi n'a pas démarré. Débranche-moi puis rebranche-moi.", PETITE, CREME);
    return;
  }
  g.texte(C, 34, "Réglages", MOYENNE, ROSE);
  g.texte(C, 80, "Scanne avec ton téléphone", PETITE, CREME);
  dessinerQr(g, e.qr, 216, 192);
  char s[64];
  snprintf(s, sizeof s, "WiFi : %s", e.reseau);
  g.texte(C, 318, s, PETITE, CREME);
  snprintf(s, sizeof s, "Clé : %s", e.cle);
  g.texte(C, 348, s, PETITE, CREME);
  g.texte(C, 378, "puis http://192.168.4.1", PETITE, GRIS);
  g.texte(C, 408, "Appuie : quitter", PETITE, GRIS);
}

void dessinerAttente(Toile &g, const char *titre, const char *texte, int pourcent) {
  g.fond(FOND);
  g.texte(C, 160, titre, MOYENNE, ROSE);
  g.paragraphe(C, 240, 340, 2, texte, PETITE, CREME);
  if (pourcent >= 0) {
    g.rectangle(C - 120, 285, 240, 18, 9, SOMBRE);
    g.rectangle(C - 120, 285, fmaxf(18, 2.4f * (pourcent > 100 ? 100 : pourcent)), 18, 9, ROSE);
  }
}
