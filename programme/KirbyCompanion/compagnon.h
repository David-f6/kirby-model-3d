// Cerveau du compagnon : écrans, gestes, minuteur, réveil, messages, mini-jeu. Testable sur PC.
#pragma once
#include "comportement.h"
#include "donnees.h"

struct Entree {
  uint32_t t = 0;
  bool touche = false;
  int x = 0, y = 0;
  Mouvement mouvement = MVT_AUCUN;
  Heure heure;
  Meteo meteo;
};

struct Bulle {
  float x = 0, y = 0, r = 0, vitesse = 0;
  uint8_t type = 0;       // 0 : normale (+1), 1 : dorée (+3), 2 : piquante (-2)
  uint32_t eclatee = 0;   // instant de l'éclatement, 0 : intacte
};

class Compagnon {
 public:
  Config config;
  Souvenirs souvenirs;

  // --- Sorties, valables après maj() ---
  Son son = SON_AUCUN;
  uint8_t luminosite = 170;
  bool maintenance = false, sauverConfig = false, sauverSouvenirs = false, volumeChange = false;

  // --- État lu par le dessin ---
  uint32_t t = 0;
  Entree entree;
  Comportement cerveau;
  Page page = PAGE_VISAGE;
  Image imagePrecedente = IMG_SOURIRE;
  uint32_t changementImage = 0;
  float regardX = 0, regardY = 0, yeux = 1;
  char alerte[96] = "";
  bool alarme = false;
  uint32_t jaugeJusqua = 0;
  bool jaugeVolume = true;
  int jaugeValeur = 0;
  bool nuit = false, fete = false, neige = false;

  bool minuteurMarche = false, minuteurPause = false;  // pause : phase de repos
  uint32_t minuteurReste = 0, minuteurTotal = 1;

  char message[200] = "";

  enum { JEU_ACCUEIL, JEU_PARTIE, JEU_FIN } jeu = JEU_ACCUEIL;
  static constexpr int NB_BULLES = 6;
  Bulle bulles[NB_BULLES];
  int score = 0;
  uint32_t jeuReste = 0;
  bool nouveauRecord = false;

  void demarrer(uint32_t t, uint32_t graine);
  void maj(const Entree &e);
  void annoncer(const char *texte, uint32_t duree, Son s = SON_NOTIF, Image i = IMG_JOYEUX);
  void changerPage(Page p);
  bool surVisage() const { return page == PAGE_VISAGE || alerte[0]; }

 private:
  void gestes();
  void tape();
  void glisse(int dx, int dy);
  void mouvement(Mouvement m);
  void temps();
  void minuteur(uint32_t dt);
  void jouerJeu(uint32_t dt);
  void nouvelleBulle(Bulle &b, bool enBas);
  void preparerMinuteur(bool pause);
  void choisirMessage();
  void jouer(Son s) { if (s != SON_AUCUN) son = s; }

  uint32_t tPrecedent = 0, derniereAction = 0, finAlerte = 0, prochaineSonnerie = 0;
  bool presse = false, ignorerAppui = false, aBouge = false;
  uint32_t debutAppui = 0, vuEn = 0;
  int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  uint32_t prochainClin = 3000, prochainRappel = 0, prochainMotDoux = 0;
  int minuteReveil = -1, salutation = -1;
  int32_t jourFete = -1;
  int dernierMessage = -1;
  bool retournee = false;
};
