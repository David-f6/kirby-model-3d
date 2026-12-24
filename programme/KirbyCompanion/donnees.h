// Structures partagées entre la logique, le dessin et le matériel.
#pragma once
#include <stdint.h>

// Réglages saisis sur la page web. Pour en ajouter : toujours à la fin, les anciens sont conservés.
struct Config {
  char prenom[24] = "";
  char ville[40] = "";
  char messages[1000] =
      "Tu assures, ne l'oublie pas.\n"
      "Respire un grand coup, tout va bien.\n"
      "Un petit pas compte aussi.\n"
      "Je suis content d'être sur ton bureau !\n"
      "Pense à boire un verre d'eau.\n"
      "Ton sourire fait du bien.\n"
      "Tu as déjà fait beaucoup aujourd'hui.\n"
      "Et si on faisait une pause ?";
  uint8_t annivJour = 0, annivMois = 0;
  uint8_t reveilActif = 0, reveilH = 8, reveilM = 0, reveilSemaine = 1;  // semaine : lundi à vendredi
  char reveilTexte[40] = "C'est l'heure !";
  uint8_t nuitDebut = 23, nuitFin = 7;  // égaux : pas de mode nuit
  uint8_t focusMin = 25, pauseMin = 5;
  uint8_t rappelMin = 0;                // rappel de pause, 0 : aucun
  uint8_t luminosite = 170, volume = 70, rotation = 0;
  uint8_t saisons = 1, motsDoux = 1;
};

struct Souvenirs {  // ce que la figurine retient d'elle-même
  uint32_t calins = 0;
  uint16_t record = 0;
  int32_t premierJour = 0;  // jours depuis 1970, 0 : inconnu
};

struct Heure {
  bool valide = false;
  int an = 0, mois = 0, jour = 0, jsem = 0, h = 0, m = 0, s = 0;  // jsem : 0 = dimanche
  int32_t jourAbsolu = 0;
};

struct Meteo {
  bool valide = false;
  float temperature = 0;
  int mini = 0, maxi = 0, code = 0;  // code météo de l'OMM
  bool jour = true;
  char ville[40] = "";
};

enum Mouvement : uint8_t { MVT_AUCUN, MVT_SECOUE, MVT_SOULEVE, MVT_RETOURNE, MVT_REDRESSE };
enum Page : uint8_t { PAGE_VISAGE, PAGE_HORLOGE, PAGE_METEO, PAGE_MINUTEUR, PAGE_MESSAGE, PAGE_JEU, PAGE_NOUS, NB_PAGES };
