// Activités du menu de jeux : écho, réflexe, boule à réponses, dés, musique. Testable sur PC.
// Le jeu des bulles, plus ancien, est dans compagnon.cpp.
#pragma once
#include <stdint.h>
#include "donnees.h"
#include "images.h"
#include "sons.h"

enum Activite : uint8_t { ACT_MENU, ACT_BULLES, ACT_ECHO, ACT_REFLEXE, ACT_BOULE, ACT_DES, ACT_MUSIQUE, ACT_REPAS, NB_ACTIVITES };

constexpr int RETOUR_Y = 424;  // bouton de retour au menu, en bas de l'écran
constexpr int NB_NOTES = 8, NB_PLATS = 8, NB_CHOIX = 4;
enum Plat : uint8_t { FRAISE, POMME, CAROTTE, BISCUIT, GLACE, GATEAU, PASTEQUE, FROMAGE };

struct Jeux {
  // ACCUEIL et FIN attendent une tape ; MONTRE : la figurine joue ; ATTEND : à la personne de jouer
  enum Phase : uint8_t { ACCUEIL, MONTRE, ATTEND, FIN };

  Activite act = ACT_MENU;
  Phase phase = ACCUEIL;
  uint32_t t = 0, debut = 0;      // début de la phase
  Son son = SON_AUCUN;            // à jouer, remis à zéro par Compagnon
  bool sauver = false, nouveauRecord = false;

  int allume = -1;                // écho et musique : touche allumée
  uint32_t allumeEn = 0;
  int longueur = 0;               // écho : longueur de la suite en cours
  int duree = 0;                  // réflexe : temps en ms, -1 : trop tôt, -2 : trop tard
  int reponse = 0;                // boule
  int des = 1, valeurs[2] = {1, 6};
  Image visage = IMG_SOURIRE;     // musique et repas
  uint8_t choix[NB_CHOIX] = {};   // repas : plats proposés
  int tenu = -1, doigtX = 0, doigtY = 0;
  Plat prefere = FRAISE;
  const char *mot = "";
  bool rejoue = false;            // musique : la figurine répète la mélodie

  void demarrer(uint32_t graine) { alea = graine | 1; }
  void ouvrir(Activite a, uint32_t maintenant);
  bool appui(int x, int y, Souvenirs &s);  // doigt posé ; vrai si l'appui est entièrement traité ici
  void glisser(int x, int y);              // doigt qui se déplace (musique)
  void lever(Souvenirs &s);
  void tape();                             // tape simple
  void lancer();                           // secousse ou tape : boule et dés
  void maj(uint32_t maintenant, Souvenirs &s);
  int plat() const { return position; }     // repas : plat en train d'être mangé
  bool actif() const;                      // partie en cours : ni réglages, ni sommeil

  static int activiteEn(int x, int y);     // tuile du menu sous le doigt, ACT_MENU si aucune
  static void placeTuile(int i, int &a, int &x, int &y);  // i : 0..NB_ACTIVITES - 2
  static void placePlat(int i, int &x, int &y);
  static bool surRetour(int x, int y);
  static const char *texteReponse(int i);

 private:
  uint32_t hasard(uint32_t n);
  void passer(Phase p) { phase = p, debut = t; }
  void allumer(int i);
  void perdu(Souvenirs &s);
  void manger(Souvenirs &s);
  void renouveler(int i);
  uint32_t alea = 1, delai = 0;
  uint8_t suite[64] = {};
  int position = 0, derniereNote = -1;
  uint8_t notes[32] = {};
  uint32_t instants[32] = {};
  int nbNotes = 0;
};
