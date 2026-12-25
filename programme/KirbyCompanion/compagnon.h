// Cerveau du compagnon : écrans, gestes, minuteur, réveil, messages, mini-jeu. Testable sur PC.
#pragma once
#include "comportement.h"
#include "doigt.h"
#include "donnees.h"
#include "jeux.h"

struct Entree {
  uint32_t t = 0;
  bool touche = false;
  int x = 0, y = 0;
  Mouvement mouvement = MVT_AUCUN;
  Heure heure;
  Meteo meteo;
  float souffle = 0;                       // 0 : rien, 1 : très fort
  bool micro = false;                      // le micro répond
  float volume = 0, graves = 0;            // mesures brutes du micro, pour régler le souffle
  const EtatSpotify *spotify = nullptr;
};

struct Bulle {
  float x = 0, y = 0, r = 0, vitesse = 0;
  uint8_t type = 0;       // 0 : normale (+1), 1 : dorée (+3), 2 : piquante (-2)
  uint32_t eclatee = 0;   // instant de l'éclatement, 0 : intacte
};

struct Question {
  const char *texte, *a, *b, *reponseA, *reponseB;
  Image visageA, visageB;
  Activite suiteA;  // activité ouverte par la première réponse, ACT_MENU : aucune
};

class Compagnon {
 public:
  Config config;
  Souvenirs souvenirs;

  // --- Sorties, valables après maj() ---
  Son son = SON_AUCUN;
  uint8_t luminosite = 170;
  bool maintenance = false, sauverConfig = false, sauverSouvenirs = false, volumeChange = false;
  CommandeSpotify commande = SPO_RIEN;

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

  float vent = 0;                 // souffle lissé
  uint32_t souffleRetour = 0;     // elle souffle à son tour depuis cet instant
  const Question *question = nullptr;
  Doigt doigt;                    // gestes du doigt sur le visage
  bool ventDoigt = false;         // le visage ondule sous le doigt, pas sous un souffle
  uint32_t coeursJusqua = 0;      // petits cœurs pendant une caresse
  bool faim() const { return souvenirs.satiete < 15; }
  bool bulleFaim() const {
    return page == PAGE_VISAGE && faim() && !nuit && !question && !alerte[0] && cerveau.etat == STATE_IDLE;
  }
  void poserQuestion();
  void reglerSouffle();           // demande un vrai souffle et règle les seuils dessus
  bool reglageEnCours() const { return reglage != 0; }
  bool pageVisible(int p) const { return p != PAGE_SPOTIFY || config.spotify; }

  bool minuteurMarche = false, minuteurPause = false;  // pause : phase de repos
  uint32_t minuteurReste = 0, minuteurTotal = 1;

  char message[200] = "";

  Jeux jeux;  // menu et activités de la page de jeux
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
  bool enPartie() const {
    return page == PAGE_JEU && (jeux.act == ACT_BULLES ? jeu == JEU_PARTIE : jeux.actif());
  }
  void glisse(int dx, int dy);
  void mouvement(Mouvement m);
  void souffle(uint32_t dt);
  void mesurerSouffle();
  void jouerAvecDoigt();
  void repondre(bool a);
  void temps();
  void toucherNuit();
  void minuteur(uint32_t dt);
  void jouerJeu(uint32_t dt);
  void nouvelleBulle(Bulle &b, bool enBas);
  void preparerMinuteur(bool pause);
  void choisirMessage();
  void jouer(Son s) { if (s != SON_AUCUN) son = s; }

  uint32_t finQuestion = 0, prochaineQuestion = 0, dernierFaim = 0, prochainCreux = 0, dureeVent = 0, prochainRire = 0;
  uint8_t reglage = 0;                     // 1 : écoute du calme, 2 : attend un souffle
  uint32_t debutReglage = 0, prochaineProposition = 0;
  float calme = 0, meilleurVolume = 0, meilleursGraves = 0;
  float volumes[8] = {}, graves[8] = {};   // dernières mesures : un souffle dure, un choc non
  uint8_t nbMesures = 0;
  bool reglagePropose = false;
  int derniereQuestion = -1;
  uint32_t tPrecedent = 0, derniereAction = 0, finAlerte = 0, prochaineSonnerie = 0;
  bool presse = false, ignorerAppui = false, aBouge = false;
  uint32_t debutAppui = 0, vuEn = 0;
  int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  uint32_t prochainClin = 3000, prochainRappel = 0, prochainMotDoux = 0;
  int minuteReveil = -1, salutation = -1;
  int32_t jourFete = -1;
  int dernierMessage = -1;
  bool retournee = false;
  bool nuitPrevue = false, nuitConnue = false, bonneNuit = false;
};
