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

static void points(Toile &g, Page page) {
  for (int i = 0; i < NB_PAGES; ++i)
    g.disque(C + (i - (NB_PAGES - 1) / 2.0f) * 17, 424, i == page ? 5 : 3, i == page ? ROSE : SOMBRE);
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
  const uint32_t age = t - c.changementImage;
  if (age < 170) {  // petit rebond : l'ancien visage s'écrase, le nouveau se déplie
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

static void jeu(Toile &g, const Compagnon &c) {
  g.fond(FOND);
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
      case PAGE_JEU:      jeu(g, c); break;
      default:            nous(g, c);
    }
    if (!(c.page == PAGE_JEU && c.jeu == Compagnon::JEU_PARTIE)) points(g, c.page);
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
  if (e.coteQr && e.module) {
    const int m = 192 / (e.coteQr + 4), cote = m * e.coteQr, x0 = C - cote / 2, y0 = 216 - cote / 2;
    g.rectangle(x0 - 2 * m, y0 - 2 * m, cote + 4 * m, cote + 4 * m, 8, BLANC);
    for (int y = 0; y < e.coteQr; ++y)
      for (int x = 0; x < e.coteQr; ++x)
        if (e.module(x, y)) g.rectangle(x0 + x * m, y0 + y * m, m, m, 0, 0x0000);
  }
  char s[64];
  snprintf(s, sizeof s, "WiFi : %s", e.reseau);
  g.texte(C, 318, s, PETITE, CREME);
  snprintf(s, sizeof s, "Clé : %s", e.cle);
  g.texte(C, 348, s, PETITE, CREME);
  g.texte(C, 378, "puis http://192.168.4.1", PETITE, GRIS);
  g.texte(C, 408, "Touche : quitter", PETITE, GRIS);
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
