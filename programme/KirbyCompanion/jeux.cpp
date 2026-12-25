#include "jeux.h"
#include "config.h"
#include <math.h>
#include <stdlib.h>

static const char *const REPONSES[] = {
    "Oui, sans hésiter !", "Mon petit doigt dit oui.", "Fonce, je te regarde !", "C'est bien parti.",
    "Oui, après un bon goûter.", "Oui, mais pas un lundi.", "Souris d'abord, on verra après.",
    "Demande à une plante verte.", "Je dors dessus et je te dis.", "Attends, je compte sur mes doigts…",
    "Plutôt demain.", "Pas cette fois.", "Non, et c'est tant mieux.", "Mon écran dit non.",
    "Seulement si tu danses.", "La réponse est dans le frigo."};
constexpr int NB_REPONSES = sizeof REPONSES / sizeof *REPONSES;
constexpr uint32_t DUREE_BOULE = 1500, DUREE_DES = 900;

const char *Jeux::texteReponse(int i) { return REPONSES[i]; }

uint32_t Jeux::hasard(uint32_t n) {
  alea ^= alea << 13;
  alea ^= alea >> 17;
  alea ^= alea << 5;
  return (alea >> 8) % n;
}

int Jeux::activiteEn(int x, int y) {
  for (int i = 0; i < NB_ACTIVITES - 1; ++i) {
    int a, tx, ty;
    placeTuile(i, a, tx, ty);
    if (abs(x - tx) < 60 && y > ty - 44 && y < ty + 64) return a;
  }
  return ACT_MENU;
}

void Jeux::placeTuile(int i, int &a, int &x, int &y) {  // rangées de 2, 3 et 2 tuiles
  static const uint8_t ORDRE[] = {ACT_REPAS, ACT_BOULE, ACT_BULLES, ACT_ECHO, ACT_REFLEXE, ACT_DES, ACT_MUSIQUE};
  const int rangee = i < 2 ? 0 : i < 5 ? 1 : 2, debut = rangee == 0 ? 0 : rangee == 1 ? 2 : 5, n = rangee == 1 ? 3 : 2;
  a = ORDRE[i];
  x = TAILLE / 2 + int((i - debut - (n - 1) / 2.0f) * 130);
  y = 98 + rangee * 112;
}

void Jeux::placePlat(int i, int &x, int &y) {  // en arc sous le visage, autour du bouton de retour
  static const int DX[] = {-156, -82, 82, 156}, DY[] = {104, 162, 162, 104};
  x = TAILLE / 2 + DX[i], y = TAILLE / 2 + DY[i];
}

bool Jeux::surRetour(int x, int y) { return y > RETOUR_Y - 34 && abs(x - TAILLE / 2) < 40; }

bool Jeux::actif() const {
  if (act == ACT_REPAS) return tenu >= 0 || phase == MONTRE;
  if (act == ACT_MUSIQUE) return allumeEn && t - allumeEn < 6000;
  return (act == ACT_ECHO || act == ACT_REFLEXE) && (phase == MONTRE || phase == ATTEND);
}

void Jeux::ouvrir(Activite a, uint32_t maintenant) {
  act = a;
  t = maintenant;
  allume = derniereNote = -1;
  allumeEn = 0;
  nbNotes = 0;
  rejoue = nouveauRecord = false;
  visage = IMG_SOURIRE;
  tenu = -1;
  mot = "Fais glisser un plat";
  passer(ACCUEIL);
  if (a == ACT_REPAS)
    for (int i = 0; i < NB_CHOIX; ++i) renouveler(i);
}

void Jeux::allumer(int i) {
  allume = i;
  allumeEn = t ? t : 1;
  son = Son(SON_NOTE0 + (act == ACT_ECHO ? 2 * i : i));
}

// ---------- Boule et dés ----------

void Jeux::lancer() {
  if (phase == MONTRE) return;
  if (act == ACT_BOULE) {
    reponse = (reponse + 1 + hasard(NB_REPONSES - 1)) % NB_REPONSES;  // jamais deux fois la même de suite
  } else if (act == ACT_DES) {
    for (int &v : valeurs) v = 1 + hasard(6);
  } else {
    return;
  }
  son = SON_ROULE;
  passer(MONTRE);
}

// ---------- Repas ----------

void Jeux::renouveler(int i) {  // un plat qui n'est pas déjà proposé
  bool pris;
  do {
    choix[i] = hasard(NB_PLATS);
    pris = false;
    for (int j = 0; j < NB_CHOIX; ++j) pris |= j != i && choix[j] == choix[i];
  } while (pris);
}

void Jeux::manger(Souvenirs &s) {
  if (s.satiete >= 100) {
    mot = "Je n'ai plus faim !";
    visage = IMG_GRIMACE;
    son = SON_RATE;
    tenu = -1;
    passer(FIN);
    return;
  }
  s.satiete = s.satiete > 80 ? 100 : s.satiete + 20;
  if (s.repas < 65535) ++s.repas;
  sauver = true;
  position = tenu;  // le plat en train d'être mangé
  tenu = -1;
  mot = "";
  visage = IMG_JOUES;
  son = SON_CROQUE;
  passer(MONTRE);
}

void Jeux::lever(Souvenirs &s) {
  derniereNote = -1;
  if (act != ACT_REPAS || tenu < 0) return;
  int x, y;
  placePlat(tenu, x, y);
  const bool bouche = hypotf(doigtX - TAILLE / 2, doigtY - 262) < 105, tapote = hypotf(doigtX - x, doigtY - y) < 25;
  if (bouche || tapote) {  // une simple tape sur le plat marche aussi
    manger(s);
  } else {
    tenu = -1;
    visage = IMG_SOURIRE;
  }
}

// ---------- Gestes ----------

void Jeux::tape() {
  if (act == ACT_BOULE || act == ACT_DES) {
    lancer();
  } else if (act == ACT_ECHO && (phase == ACCUEIL || (phase == FIN && t - debut > 900))) {
    suite[0] = hasard(4);
    longueur = 1;
    position = 0;
    allume = -1;
    nouveauRecord = false;
    passer(MONTRE);
  } else if (act == ACT_REFLEXE && (phase == ACCUEIL || (phase == FIN && t - debut > 700))) {
    delai = 1500 + hasard(3500);
    nouveauRecord = false;
    passer(MONTRE);
  }
}

bool Jeux::appui(int x, int y, Souvenirs &s) {
  if (act == ACT_REFLEXE && (phase == MONTRE || phase == ATTEND)) {
    duree = phase == MONTRE || t - debut < 80 ? -1 : int(t - debut);  // moins de 80 ms : c'était de la chance
    if (duree > 0 && (!s.reflexe || duree < s.reflexe)) {
      nouveauRecord = true;
      s.reflexe = duree;
      sauver = true;
    }
    son = duree < 0 ? SON_RATE : nouveauRecord ? SON_FETE : SON_CONTENT;
    passer(FIN);
    return true;
  }
  if (surRetour(x, y)) return false;
  if (act == ACT_REPAS) {
    if (phase == MONTRE) return true;
    for (int i = 0; i < NB_CHOIX; ++i) {
      int px, py;
      placePlat(i, px, py);
      if (hypotf(x - px, y - py) > 46) continue;
      passer(ACCUEIL);
      mot = "";
      tenu = i;
      glisser(x, y);
      return true;
    }
    return false;
  }
  if (act == ACT_MUSIQUE) {
    glisser(x, y);
    return true;
  }
  if (act != ACT_ECHO || phase != ATTEND || position >= longueur) return act == ACT_ECHO && (phase == MONTRE || phase == ATTEND);
  const int i = (y > TAILLE / 2 ? 2 : 0) + (x > TAILLE / 2 ? 1 : 0);
  if (i != suite[position]) {
    perdu(s);
    return true;
  }
  allumer(i);
  ++position;
  debut = t;  // relance le délai de réponse
  return true;
}

void Jeux::perdu(Souvenirs &s) {
  allume = suite[position];  // montre la bonne touche
  allumeEn = t;
  --longueur;  // la dernière suite réussie
  nouveauRecord = longueur > s.echo;
  if (nouveauRecord) s.echo = longueur, sauver = true;
  son = nouveauRecord ? SON_FETE : SON_RATE;
  passer(FIN);
}

// ---------- Musique ----------

void Jeux::glisser(int x, int y) {
  if (act == ACT_REPAS && tenu >= 0) {
    doigtX = x, doigtY = y;
    visage = hypotf(x - TAILLE / 2, y - 262) < 130 ? IMG_JOYEUX : IMG_PETIT_O;  // ouvre la bouche
  }
  if (act != ACT_MUSIQUE) return;
  const float dx = x - TAILLE / 2, dy = y - TAILLE / 2;
  if (dx * dx + dy * dy < 120 * 120) return;  // le visage, au centre, ne joue rien
  float a = atan2f(dx, -dy) / 6.2831853f;     // 0 en haut, sens horaire
  if (a < 0) a += 1;
  const int i = int(a * NB_NOTES) % NB_NOTES;
  if (i == derniereNote) return;
  if (rejoue || (nbNotes && t - instants[nbNotes - 1] > 2500)) nbNotes = 0;  // nouvelle mélodie
  rejoue = false;
  derniereNote = i;
  allumer(i);
  if (nbNotes < 32) notes[nbNotes] = i, instants[nbNotes++] = t;
  static const Image VISAGES[] = {IMG_JOYEUX, IMG_CLIN, IMG_ECLAT, IMG_PETIT_O};
  visage = VISAGES[nbNotes / 2 % 4];
}

// ---------- Boucle ----------

void Jeux::maj(uint32_t maintenant, Souvenirs &s) {
  t = maintenant;
  const uint32_t age = t - debut;
  switch (act) {
    case ACT_ECHO:
      if (allume >= 0 && t - allumeEn > (phase == FIN ? 900u : 260u)) allume = -1;
      if (phase == MONTRE) {  // de plus en plus vite
        const uint32_t pas = longueur < 4 ? 620 : longueur < 8 ? 500 : 400;
        if (age > 700 + position * pas) {
          if (position < longueur) {
            allumer(suite[position++]);
          } else {
            position = 0;
            passer(ATTEND);
          }
        }
      } else if (phase == ATTEND) {
        if (position == longueur) {  // suite réussie : on l'allonge
          if (age > 450) {
            if (longueur < int(sizeof suite)) suite[longueur++] = hasard(4);
            position = 0;
            passer(MONTRE);
          }
        } else if (age > 8000) {
          perdu(s);
        }
      }
      break;
    case ACT_REFLEXE:
      if (phase == MONTRE && age > delai) {
        passer(ATTEND);
      } else if (phase == ATTEND && age > 3000) {
        duree = -2;
        son = SON_DODO;
        passer(FIN);
      }
      break;
    case ACT_BOULE:
      if (phase == MONTRE && age > DUREE_BOULE) son = SON_NOTIF, passer(FIN);
      break;
    case ACT_DES:
      if (phase == MONTRE && age > DUREE_DES) son = SON_POP, passer(FIN);
      break;
    case ACT_REPAS:
      if (phase == MONTRE && age > 900) {
        static const char *const MIAM[] = {"Miam !", "Encore !", "Un régal !", "Merci chef !"};
        const bool adore = choix[position] == prefere;
        mot = adore ? "Mon préféré !" : s.satiete >= 100 ? "J'ai bien mangé !" : MIAM[hasard(4)];
        visage = adore ? IMG_ECLAT : hasard(2) ? IMG_RIRE : IMG_JOYEUX;
        son = adore ? SON_FETE : SON_CONTENT;
        renouveler(position);
        passer(FIN);
      } else if (phase == FIN && age > 2200) {
        mot = "";
        visage = IMG_SOURIRE;
        passer(ACCUEIL);
      }
      break;
    case ACT_MUSIQUE:
      if (allume >= 0 && t - allumeEn > 280) allume = -1;
      if (!rejoue && nbNotes >= 4 && derniereNote < 0 && t - instants[nbNotes - 1] > 2000) {
        rejoue = true;  // elle a écouté : à son tour
        position = 0;
        debut = t;
        visage = IMG_ECLAT;
      }
      if (rejoue) {
        if (position < nbNotes && t - debut >= instants[position] - instants[0]) allumer(notes[position++]);
        if (position == nbNotes && t - allumeEn > 1200) rejoue = false, nbNotes = 0, visage = IMG_JOYEUX;
      }
      break;
    default: break;
  }
}
