#include "compagnon.h"
#include "config.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static bool atteint(uint32_t t, uint32_t echeance) { return int32_t(t - echeance) >= 0; }
static int borner(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

void Compagnon::demarrer(uint32_t maintenant, uint32_t graine) {
  t = tPrecedent = derniereAction = maintenant;
  cerveau.demarrer(maintenant, graine);
  jeux.demarrer(graine * 2654435761u);
  imagePrecedente = cerveau.image;
  luminosite = config.luminosite;
  if (config.nuitAuto) config.nuitChoisie = 0;  // le choix d'un soir ne survit pas à un débranchement
  prochainRappel = maintenant + config.rappelMin * 60000UL;
  prochainMotDoux = maintenant + DELAI_MOT_DOUX;
  prochaineQuestion = maintenant + DELAI_QUESTION;
  dernierFaim = maintenant;
  prochaineProposition = maintenant + 6000;
  prochainCreux = maintenant + 600000;
  jeux.prefere = Plat((graine >> 4) % NB_PLATS);
  preparerMinuteur(false);
  choisirMessage();
  char texte[64];
  if (config.prenom[0]) snprintf(texte, sizeof texte, "Coucou %s !", config.prenom);
  else snprintf(texte, sizeof texte, "Coucou !");
  annoncer(texte, 4000, SON_BONJOUR, IMG_CLIN);
}

void Compagnon::annoncer(const char *texte, uint32_t duree, Son s, Image i) {
  snprintf(alerte, sizeof alerte, "%s", texte);
  finAlerte = t + duree;
  question = nullptr;
  if (page == PAGE_JEU && jeux.act != ACT_BULLES) jeux.ouvrir(jeux.act, t);  // partie interrompue
  cerveau.reveiller(t);
  cerveau.forcer(STATE_HAPPY, i, duree, t);
  jouer(s);
}

void Compagnon::changerPage(Page p) {
  page = p;
  question = nullptr;
  derniereAction = t;
  if (p == PAGE_MESSAGE) choisirMessage();
  if (p == PAGE_JEU) {
    jeu = JEU_ACCUEIL;
    jeux.ouvrir(ACT_MENU, t);
  }
}

// ---------- Messages ----------

void Compagnon::choisirMessage() {
  const char *debuts[40];
  int tailles[40], n = 0;
  for (const char *p = config.messages; *p && n < 40;) {
    const int l = strcspn(p, "\r\n");
    if (l > 1) debuts[n] = p, tailles[n++] = l;
    p += l;
    while (*p == '\r' || *p == '\n') ++p;
  }
  message[0] = 0;
  if (!n) return;
  int k = cerveau.hasard(n);
  if (n > 1 && k == dernierMessage) k = (k + 1) % n;
  dernierMessage = k;
  int l = tailles[k] < int(sizeof message) - 1 ? tailles[k] : int(sizeof message) - 1;
  while (l < tailles[k] && l > 0 && (debuts[k][l] & 0xC0) == 0x80) --l;  // ne pas couper une lettre accentuée
  memcpy(message, debuts[k], l);
  message[l] = 0;
}

// ---------- Petites questions ----------

static const Question QUESTIONS[] = {
    {"J'ai faim, on mange ?", "Oui !", "Attends", "", "Mon ventre gargouille…", IMG_JOYEUX, IMG_INQUIET, ACT_REPAS},
    {"On joue à un jeu ?", "Allez !", "Non", "", "Une autre fois, alors.", IMG_JOYEUX, IMG_SOURIRE, ACT_BULLES},
    {"Ça va aujourd'hui ?", "Oui !", "Bof", "Super, ça me fait plaisir !", "Courage, je reste avec toi.", IMG_JOYEUX, IMG_CLIN, ACT_MENU},
    {"Je peux avoir un câlin ?", "Viens là", "Plus tard", "Merci, j'en avais besoin !", "Je patiente…", IMG_RIRE, IMG_PETIT_O, ACT_MENU},
    {"Thé ou café ?", "Thé", "Café", "Avec un biscuit pour moi ?", "Attention, ça réveille !", IMG_CLIN, IMG_FOU, ACT_MENU},
    {"La mer ou la montagne ?", "La mer", "Montagne", "On part quand ?", "Je prends mon bonnet !", IMG_ECLAT, IMG_JOYEUX, ACT_MENU},
    {"Tu as bu de l'eau ?", "Oui", "Oups", "Bravo, continue !", "Un grand verre, hop hop !", IMG_JOYEUX, IMG_MALIN, ACT_MENU},
    {"Plutôt matin ou soir ?", "Matin", "Soir", "Moi, je dors encore…", "On veille ensemble ?", IMG_BAILLEMENT, IMG_MALIN, ACT_MENU},
    {"Tu me trouves drôle ?", "Très", "Un peu", "Je le savais !", "Je vais m'entraîner.", IMG_ECLAT, IMG_GRIMACE, ACT_MENU},
    {"Ton projet avance ?", "Oui !", "Doucement", "Raconte-moi tout !", "Petit à petit, ça compte.", IMG_JOYEUX, IMG_CLIN, ACT_MENU},
    {"Tu veux un secret ?", "Dis-moi", "Garde-le", "J'adore ton bureau.", "Motus et bouche cousue.", IMG_CLIN, IMG_MALIN, ACT_MENU},
    {"Je fais une grimace ?", "Vas-y !", "Non merci", "Et voilà !", "Dommage, elle était belle.", IMG_GRIMACE, IMG_PETIT_O, ACT_MENU},
};
static const Question PROPOSER_REGLAGE = {"On règle mon souffle ?", "Allez !", "Plus tard", "", "D'accord, une autre fois.",
                                         IMG_JOYEUX, IMG_CLIN, ACT_MENU};
constexpr int NB_QUESTIONS = sizeof QUESTIONS / sizeof *QUESTIONS;

void Compagnon::poserQuestion() {
  int k = souvenirs.satiete < 40 ? 0 : 1 + cerveau.hasard(NB_QUESTIONS - 1);
  if (k == derniereQuestion) k = 1 + k % (NB_QUESTIONS - 1);
  derniereQuestion = k;
  question = &QUESTIONS[k];
  finQuestion = t + 25000;
  cerveau.reveiller(t);
  cerveau.forcer(STATE_HAPPY, IMG_PETIT_O, 1200, t);
  prochaineQuestion = t + DELAI_QUESTION + cerveau.hasard(DELAI_QUESTION);
}

void Compagnon::repondre(bool a) {
  const Question q = *question;
  const bool regler = question == &PROPOSER_REGLAGE;
  question = nullptr;
  if (regler && a) {
    reglerSouffle();
    return;
  }
  if (a && q.suiteA != ACT_MENU) {
    changerPage(PAGE_JEU);
    jeux.ouvrir(q.suiteA, t);
    jouer(SON_CONTENT);
  } else {
    annoncer(a ? q.reponseA : q.reponseB, 4500, SON_CONTENT, a ? q.visageA : q.visageB);
  }
}

// ---------- Souffle ----------

void Compagnon::reglerSouffle() {
  changerPage(PAGE_VISAGE);
  annoncer("Chut, j'écoute la pièce…", 30000, SON_AUCUN, IMG_PETIT_O);
  reglage = 1;
  debutReglage = t;
  calme = meilleurVolume = meilleursGraves = 0;
  nbMesures = 0;
}

void Compagnon::mesurerSouffle() {
  if (!reglage) return;
  if (!alerte[0] || alarme || page != PAGE_VISAGE) {  // fermé d'une tape, ou interrompu
    reglage = 0;
    return;
  }
  const uint32_t age = t - debutReglage;
  if (reglage == 1) {
    if (age > 800) calme = fmaxf(calme, entree.volume);  // laisse passer le bruit du doigt
    if (age < 2800) return;
    annoncer("Souffle sur moi, longtemps !", 30000, SON_AUCUN, IMG_JOYEUX);
    reglage = 2;
    debutReglage = t;
    return;
  }
  // Le plus fort des moments où le volume reste élevé pendant 8 mesures de suite
  volumes[nbMesures % 8] = entree.volume;
  graves[nbMesures % 8] = entree.graves;
  if (++nbMesures >= 16) nbMesures -= 8;
  if (nbMesures >= 8) {
    float v = volumes[0], g = 0;
    for (int i = 0; i < 8; ++i) v = fminf(v, volumes[i]), g += fminf(graves[i], 1) / 8;
    if (v > meilleurVolume) meilleurVolume = v, meilleursGraves = g;
  }
  if (age < 9000) return;
  reglage = 0;
  if (meilleurVolume < fmaxf(2 * calme, 48)) {
    annoncer("Rien senti ! Souffle vers ma prise USB.", 8000, SON_RATE, IMG_INQUIET);
    prochaineProposition = t + 9000;
    reglagePropose = false;  // propose de recommencer
    return;
  }
  config.souffleVolume = borner(fmaxf(meilleurVolume * .5f, calme * 1.3f) / 16, 2, 255);
  config.souffleGraves = borner(meilleursGraves * 50, 1, 40);  // la moitié de ce qui a été mesuré
  sauverConfig = true;
  annoncer("C'est réglé ! Souffle encore pour voir.", 6000, SON_GAGNE, IMG_ECLAT);
}

void Compagnon::souffle(uint32_t dt) {
  const float micro = config.micro ? entree.souffle : 0, force = fmaxf(micro, doigt.frottement);
  if (force > .12f) ventDoigt = doigt.frottement >= micro;
  const bool avant = vent > .12f;
  vent += (1 - expf(-float(dt) / (force > vent ? 80 : 180))) * (force - vent);
  const bool encore = vent > .12f;
  if (encore) derniereAction = t;
  if (page == PAGE_JEU && jeux.act == ACT_BOULE && micro > 0) jeux.lancer();
  if (page != PAGE_VISAGE || alarme || question || reglage) {
    dureeVent = 0;
    return;
  }
  if (encore) {
    dureeVent += dt;
    cerveau.reveiller(t);
    cerveau.forcer(STATE_BOOP, IMG_ECLAT, 400, t);  // face au vent, les yeux plissés
  } else if (avant) {
    if (dureeVent > (ventDoigt ? 700 : 1500)) {  // elle gonfle les joues et souffle à son tour
      cerveau.forcer(STATE_BOOP, IMG_JOUES, 1500, t);
      souffleRetour = t ? t : 1;
      jouer(SON_SOUFFLE);
    } else if (dureeVent > 250 && !alerte[0]) {
      cerveau.forcer(STATE_BOOP, IMG_CHOC, 900, t);
      jouer(SON_BOOP);
    }
    dureeVent = 0;
  }
}

// ---------- Doigt sur le visage ----------

void Compagnon::jouerAvecDoigt() {
  const bool actif = page == PAGE_VISAGE && !question && !alarme && !reglage && !ignorerAppui;
  doigt.maj(t, entree.touche, entree.x, entree.y, actif);
  if (cerveau.son == SON_RONRON) coeursJusqua = t + 1500;
  if (doigt.chatouille > .3f) {
    cerveau.forcer(STATE_HAPPY, (t / 420) % 2 ? IMG_RIRE : IMG_ECLAT, 700, t);
    if (atteint(t, prochainRire)) {
      jouer(SON_RIRE);
      prochainRire = t + 900;
    }
  }
  if (doigt.unTour) {
    cerveau.forcer(STATE_DIZZY, IMG_ETOURDI, DUREE_ETOURDI, t);
    jouer(SON_ETOURDI);
  }
  if (doigt.etire) cerveau.forcer(STATE_BOOP, IMG_PETIT_O, 250, t);
  if (doigt.lache) {
    const bool fort = hypotf(doigt.tireX, doigt.tireY) > 45;
    cerveau.forcer(STATE_HAPPY, fort ? IMG_RIRE : IMG_JOYEUX, 1600, t);
    jouer(SON_BOING);
  }
  if (doigt.surYeux) cerveau.forcer(STATE_BOOP, IMG_SOURIRE, 250, t);
  if (doigt.decouvre) {  // coucou !
    cerveau.forcer(STATE_HAPPY, cerveau.hasard(2) ? IMG_JOYEUX : IMG_ECLAT, 1800, t);
    jouer(SON_CONTENT);
  }
}

// ---------- Gestes ----------

// Écran Nuit : gros bouton (cette nuit seulement si l'horaire est suivi) et, dessous, suivre ou non l'horaire.
void Compagnon::toucherNuit() {
  if (hypotf(x0 - TAILLE / 2, y0 - 190) < 95) {
    nuit = !nuit;
    config.nuitChoisie = config.nuitAuto && nuit == nuitPrevue ? 0 : nuit ? 1 : 2;
  } else if (y0 > 315 && y0 < 390) {
    config.nuitAuto = !config.nuitAuto;
    config.nuitChoisie = !config.nuitAuto && nuit ? 1 : 0;  // sans horaire, rester comme maintenant
    jouer(SON_POP);
    sauverConfig = true;
    return;
  } else {
    return;
  }
  bonneNuit = nuit;  // un dernier petit son avant le silence
  jouer(nuit ? SON_DODO : SON_REVEIL);
  sauverConfig = true;
}

void Compagnon::tape() {
  switch (page) {
    case PAGE_NUIT: toucherNuit(); break;
    case PAGE_MINUTEUR:
      minuteurMarche = !minuteurMarche;
      jouer(minuteurMarche ? SON_NOTIF : SON_BOOP);
      break;
    case PAGE_MESSAGE:
      choisirMessage();
      jouer(SON_POP);
      break;
    case PAGE_SPOTIFY:
      if (!entree.spotify || entree.spotify->phase != EtatSpotify::PRET || y0 < 335 || y0 > 415) break;
      commande = abs(x0 - TAILLE / 2) < 45 ? SPO_LECTURE : x0 < TAILLE / 2 ? SPO_PRECEDENT : SPO_SUIVANT;
      jouer(SON_PAGE);
      break;
    case PAGE_JEU:
      if (jeux.act == ACT_BULLES && jeu == JEU_PARTIE) break;
      if (jeux.act == ACT_MENU) {
        const int a = Jeux::activiteEn(x0, y0);
        if (a == ACT_MENU) break;
        jeux.ouvrir(Activite(a), t);
        jeu = JEU_ACCUEIL;
        jouer(SON_POP);
      } else if (Jeux::surRetour(x0, y0)) {
        jeux.ouvrir(ACT_MENU, t);
        jouer(SON_PAGE);
      } else if (jeux.act != ACT_BULLES) {
        jeux.tape();
      } else if (jeu != JEU_PARTIE && (jeu == JEU_ACCUEIL || jeuReste == 0)) {
        jeu = JEU_PARTIE;
        score = 0;
        nouveauRecord = false;
        jeuReste = 30000;
        for (Bulle &b : bulles) nouvelleBulle(b, false);
        jouer(SON_REVEIL);
      }
      break;
    default: break;
  }
}

void Compagnon::glisse(int dx, int dy) {
  if (enPartie()) return;
  if (page == PAGE_JEU && jeux.act != ACT_MENU) {
    if (abs(dx) > abs(dy)) {
      jeux.ouvrir(ACT_MENU, t);
      jouer(SON_PAGE);
      return;
    }
    if (jeux.act == ACT_DES) {
      jeux.des = 3 - jeux.des;
      jeux.ouvrir(ACT_DES, t);
      jouer(SON_PAGE);
      return;
    }
  }
  if (abs(dx) > abs(dy)) {
    int p = page;
    do p = (p + (dx < 0 ? 1 : NB_PAGES - 1)) % NB_PAGES;
    while (!pageVisible(p));
    changerPage(Page(p));
    jouer(SON_PAGE);
    return;
  }
  const int sens = dy < 0 ? 1 : -1;  // vers le haut : augmenter
  if (page == PAGE_MINUTEUR) {
    if (minuteurMarche || minuteurPause) return;
    config.focusMin = borner(config.focusMin + 5 * sens, 5, 90);
    preparerMinuteur(false);
    jouer(SON_PAGE);
  } else {
    jaugeVolume = page != PAGE_HORLOGE;
    if (jaugeVolume) {
      jaugeValeur = config.volume = borner(config.volume + 10 * sens, 0, 100);
      volumeChange = true;
      jouer(SON_CONTENT);
    } else {
      config.luminosite = borner(config.luminosite + 25 * sens, 30, 255);
      jaugeValeur = config.luminosite * 100 / 255;
    }
    jaugeJusqua = t + 1500;
  }
  sauverConfig = true;
}

void Compagnon::gestes() {
  const Entree &e = entree;
  if (e.touche) {
    const bool absence = t - derniereAction > 600000;
    vuEn = derniereAction = t;
    if (!presse) {
      if (absence && cerveau.hasard(2)) prochaineQuestion = t + 7000;  // contente de te revoir
      presse = true;
      aBouge = false;
      ignorerAppui = alarme || (alerte[0] && page != PAGE_VISAGE);  // ce toucher-là ne sert qu'à fermer l'annonce
      debutAppui = t;
      x0 = e.x, y0 = e.y;
      if (ignorerAppui) {
        alarme = false;
        finAlerte = t;
      } else if (question) {
        ignorerAppui = true;
        if (e.y > 340) repondre(e.x < TAILLE / 2);
      } else if (bulleFaim() && e.x > 300 && e.y < 150) {
        ignorerAppui = true;
        changerPage(PAGE_JEU);
        jeux.ouvrir(ACT_REPAS, t);
        jouer(SON_POP);
      } else if (page == PAGE_JEU && jeux.act != ACT_BULLES) {
        ignorerAppui = jeux.appui(e.x, e.y, souvenirs);
      } else if (enPartie()) {  // éclater la bulle la plus proche
        Bulle *cible = nullptr;
        float meilleure = 1e9f;
        for (Bulle &b : bulles) {
          const float d = hypotf(e.x - b.x, e.y - b.y);
          if (!b.eclatee && d < b.r + 20 && d < meilleure) meilleure = d, cible = &b;
        }
        if (cible) {
          cible->eclatee = t ? t : 1;
          score += cible->type == 0 ? 1 : cible->type == 1 ? 3 : -2;
          if (score < 0) score = 0;
          jouer(cible->type == 2 ? SON_RATE : SON_POP);
        }
      }
    }
    else if (ignorerAppui && page == PAGE_JEU) jeux.glisser(e.x, e.y);
    x1 = e.x, y1 = e.y;
    if (abs(x1 - x0) > 30 || abs(y1 - y0) > 30) aBouge = true;
  } else if (presse && t - vuEn > 100) {
    presse = false;
    jeux.lever(souvenirs);
    const uint32_t duree = vuEn - debutAppui;
    const int dx = x1 - x0, dy = y1 - y0;
    if (ignorerAppui || (page == PAGE_VISAGE && doigt.prisEnCharge)) return;
    if (duree < 600 && (abs(dx) > 90 || abs(dy) > 90)) glisse(dx, dy);
    else if (duree < 600 && !aBouge && page != PAGE_VISAGE) tape();
  }
}

// ---------- Mouvements ----------

void Compagnon::mouvement(Mouvement m) {
  if (m == MVT_AUCUN) return;
  retournee = m == MVT_RETOURNE;
  cerveau.reveiller(t);
  derniereAction = t;
  question = nullptr;
  if (enPartie()) return;
  if (page == PAGE_JEU && !alerte[0] && (jeux.act == ACT_BOULE || jeux.act == ACT_DES)) {
    if (m == MVT_SECOUE) jeux.lancer();
    return;
  }
  switch (m) {
    case MVT_SECOUE:
      if (page != PAGE_MINUTEUR) page = PAGE_VISAGE;
      cerveau.forcer(STATE_DIZZY, IMG_ETOURDI, DUREE_ETOURDI, t);
      jouer(SON_ETOURDI);
      break;
    case MVT_SOULEVE:
      cerveau.forcer(STATE_BOOP, IMG_CHOC, 1500, t);
      jouer(SON_REVEIL);
      break;
    case MVT_RETOURNE:
      jouer(SON_GROGNE);
      break;
    case MVT_REDRESSE:
      cerveau.forcer(STATE_HAPPY, IMG_JOYEUX, 1800, t);
      jouer(SON_CONTENT);
      break;
    default: break;
  }
}

// ---------- Heure, réveil, rappels ----------

void Compagnon::temps() {
  const Heure &h = entree.heure;
  bool prevue = false;
  if (h.valide) {
    const int d = config.nuitDebut, f = config.nuitFin;
    prevue = config.nuitAuto && (d < f ? h.h >= d && h.h < f : d > f && (h.h >= d || h.h < f));
    if (config.nuitAuto && nuitConnue && prevue != nuitPrevue && config.nuitChoisie) {
      config.nuitChoisie = 0;  // l'horaire reprend la main au changement suivant
      sauverConfig = true;
    }
    nuitConnue = config.nuitAuto;
    fete = config.annivMois && h.mois == config.annivMois && h.jour == config.annivJour;
    jeux.prefere = Plat(uint32_t(h.jourAbsolu) * 5 % NB_PLATS);  // change chaque jour
    neige = config.saisons && h.mois == 12 && h.jour >= 15;
    if (!souvenirs.premierJour) {
      souvenirs.premierJour = h.jourAbsolu;
      sauverSouvenirs = true;
    }

    const int minute = h.h * 60 + h.m;
    const bool bonJour = !config.reveilSemaine || (h.jsem >= 1 && h.jsem <= 5);
    if (minute != config.reveilH * 60 + config.reveilM) {
      minuteReveil = -1;
    } else if (config.reveilActif && bonJour && minuteReveil < 0) {
      minuteReveil = minute;
      page = PAGE_VISAGE;
      annoncer(config.reveilTexte[0] ? config.reveilTexte : "C'est l'heure !", 60000, SON_ALARME);
      alarme = true;
      prochaineSonnerie = t + 1800;
    }
  }
  nuitPrevue = prevue;
  nuit = config.nuitChoisie ? config.nuitChoisie == 1 : prevue;
  if (alarme && atteint(t, prochaineSonnerie)) {
    jouer(SON_ALARME);
    prochaineSonnerie = t + 1800;
  }

  if (alerte[0] && atteint(t, finAlerte)) {
    alerte[0] = 0;
    alarme = false;
  }
  if (question && (atteint(t, finQuestion) || page != PAGE_VISAGE)) question = nullptr;
  if (t - dernierFaim > PERIODE_FAIM) {
    dernierFaim = t;
    if (souvenirs.satiete) --souvenirs.satiete;
  }
  const bool occupe = alerte[0] || page != PAGE_VISAGE || nuit || question;

  // Salutation au premier contact de la matinée, de l'après-midi et de la soirée
  if (h.valide && cerveau.calin && !alerte[0]) {
    const int partie = h.h < 5 ? 3 : h.h < 12 ? 0 : h.h < 18 ? 1 : 2;
    const int cle = h.jourAbsolu * 4 + partie;
    if (salutation != cle && partie != 3) {
      salutation = cle;
      char texte[80];
      const char *quoi = partie == 0 ? "Bonjour" : partie == 1 ? "Bon après-midi" : "Bonsoir";
      if (fete && jourFete != h.jourAbsolu) {
        jourFete = h.jourAbsolu;
        snprintf(texte, sizeof texte, "Joyeux anniversaire%s%s !", config.prenom[0] ? " " : "", config.prenom);
        annoncer(texte, 10000, SON_FETE, IMG_ECLAT);
      } else {
        snprintf(texte, sizeof texte, "%s%s%s !", quoi, config.prenom[0] ? " " : "", config.prenom);
        annoncer(texte, 4000, SON_BONJOUR);
      }
    }
  }

  if (config.rappelMin && !alerte[0] && !question && atteint(t, prochainRappel)) {
    prochainRappel = t + config.rappelMin * 60000UL;
    if (!occupe) annoncer("Petite pause ? Étire-toi et bois un verre d'eau.", 15000, SON_NOTIF, IMG_CLIN);
  }
  if (faim() && !occupe && !alerte[0] && atteint(t, prochainCreux)) {
    prochainCreux = t + 3 * 3600000UL;
    annoncer("J'ai un petit creux…", 6000, SON_AUCUN, IMG_INQUIET);
  }
  if (!reglagePropose && entree.micro && config.micro && config.souffleVolume == 1 && page == PAGE_VISAGE && !nuit && !alerte[0] &&
      !question && !presse && atteint(t, prochaineProposition)) {
    reglagePropose = true;
    question = &PROPOSER_REGLAGE;
    finQuestion = t + 90000;
    cerveau.reveiller(t);
  }
  if (!alerte[0] && !question && atteint(t, prochaineQuestion)) {
    if (config.motsDoux && !occupe && !minuteurMarche && !presse) poserQuestion();
    else if (occupe || minuteurMarche) prochaineQuestion = t + 300000;
    else if (!config.motsDoux) prochaineQuestion = t + DELAI_QUESTION;
  }
  if (!alerte[0] && !question && atteint(t, prochainMotDoux)) {  // attend la fin d'un rappel
    prochainMotDoux = t + DELAI_MOT_DOUX / 2 + cerveau.hasard(DELAI_MOT_DOUX);
    if (config.motsDoux && !occupe) {
      choisirMessage();
      if (message[0]) annoncer(message, 15000, SON_AUCUN, IMG_SOURIRE);  // discret : sans bruit
    }
  }
}

// ---------- Minuteur ----------

void Compagnon::preparerMinuteur(bool pause) {
  minuteurPause = pause;
  minuteurReste = minuteurTotal = (pause ? config.pauseMin : config.focusMin) * 60000UL;
}

void Compagnon::minuteur(uint32_t dt) {
  if (!minuteurMarche) return;
  if (dt < minuteurReste) {
    minuteurReste -= dt;
    return;
  }
  if (!minuteurPause) {
    preparerMinuteur(true);
    annoncer("Bravo ! C'est l'heure de la pause.", 12000, SON_GAGNE, IMG_ECLAT);
  } else {
    preparerMinuteur(false);
    minuteurMarche = false;
    annoncer("Pause terminée. On s'y remet ?", 12000, SON_NOTIF, IMG_MALIN);
  }
}

// ---------- Mini-jeu : éclater les bulles pendant 30 secondes ----------

void Compagnon::nouvelleBulle(Bulle &b, bool enBas) {
  b.r = 26 + cerveau.hasard(20);
  b.x = 95 + cerveau.hasard(276);
  b.y = enBas ? 480 + cerveau.hasard(80) : 200 + cerveau.hasard(320);
  b.vitesse = .075f + cerveau.hasard(60) / 1000.0f + (30000 - jeuReste) * .000002f;  // de plus en plus vite
  const uint32_t d = cerveau.hasard(10);
  b.type = d == 0 ? 1 : d <= 2 ? 2 : 0;
  b.eclatee = 0;
}

void Compagnon::jouerJeu(uint32_t dt) {
  if (page != PAGE_JEU || alerte[0]) return;
  jeux.maj(t, souvenirs);
  jouer(jeux.son);
  sauverSouvenirs |= jeux.sauver;
  jeux.son = SON_AUCUN;
  jeux.sauver = false;
  if (jeux.act != ACT_BULLES) {
    if (jeux.actif()) derniereAction = t;
    return;
  }
  if (jeu == JEU_FIN) jeuReste = jeuReste > dt ? jeuReste - dt : 0;  // court délai avant de rejouer
  if (jeu != JEU_PARTIE) return;
  derniereAction = t;
  for (Bulle &b : bulles) {
    if (b.eclatee ? t - b.eclatee > 220 : b.y < -50) nouvelleBulle(b, true);
    else if (!b.eclatee) b.y -= b.vitesse * dt;
  }
  if (dt < jeuReste) {
    jeuReste -= dt;
    return;
  }
  jeu = JEU_FIN;
  jeuReste = 1200;
  nouveauRecord = score > souvenirs.record;
  if (nouveauRecord) {
    souvenirs.record = score;
    sauverSouvenirs = true;
  }
  jouer(nouveauRecord ? SON_FETE : SON_GAGNE);
}

// ---------- Boucle ----------

void Compagnon::maj(const Entree &e) {
  entree = e;
  t = e.t;
  const uint32_t dt = t - tPrecedent;
  tPrecedent = t;
  son = SON_AUCUN;
  maintenance = sauverConfig = sauverSouvenirs = volumeChange = false;
  commande = SPO_RIEN;
  const Image avant = cerveau.image;

  jeux.t = t;
  gestes();
  const bool enJeu = enPartie();
  cerveau.maj(t, e.touche && !ignorerAppui && !enJeu && !question, e.x, e.y, page == PAGE_VISAGE && !alarme);
  jouer(cerveau.son);
  maintenance = cerveau.maintenance;
  if (cerveau.calin) {
    ++souvenirs.calins;
    if (alerte[0] && !alarme) finAlerte = t;  // une tape ferme le message
    reglage = 0;
  }
  if (enJeu || (minuteurMarche && page == PAGE_MINUTEUR)) cerveau.reveiller(t);  // écran utile : ne pas s'endormir

  mouvement(e.mouvement);
  if (retournee && page == PAGE_VISAGE) cerveau.forcer(STATE_ANGRY, IMG_GRIMACE, 400, t);
  mesurerSouffle();
  jouerAvecDoigt();
  souffle(dt);
  temps();
  minuteur(dt);
  jouerJeu(dt);

  const bool reste = page == PAGE_VISAGE || enJeu || (page == PAGE_MINUTEUR && minuteurMarche) ||
                     (page == PAGE_SPOTIFY && entree.spotify && !nuit &&
                      (entree.spotify->phase == EtatSpotify::A_LIER || (entree.spotify->phase == EtatSpotify::PRET && entree.spotify->joue)));
  if (!reste && t - derniereAction > RETOUR_VISAGE) page = PAGE_VISAGE;

  // Animation : transition entre deux visages, clignement, regard vers le doigt
  if (cerveau.image != avant) {
    imagePrecedente = avant;
    changementImage = t;
  }
  yeux = 1;
  if (atteint(t, prochainClin)) {
    const float p = (t - prochainClin) / 170.0f;
    if (p >= 1) prochainClin = t + (cerveau.hasard(6) ? 2200 + cerveau.hasard(3500) : 160);  // parfois deux fois
    else yeux = fabsf(2 * p - 1);
  }
  if (doigt.surYeux) yeux = 0;
  const bool suit = e.touche && page == PAGE_VISAGE && !doigt.etire && !doigt.surYeux && !doigt.prisEnCharge;
  const float k = 1 - expf(-float(dt) / 90);
  regardX += k * ((suit ? (e.x - TAILLE / 2) * .09f : 0) - regardX);
  regardY += k * ((suit ? (e.y - TAILLE / 2) * .09f : 0) - regardY);

  // Écran : tamisé la nuit et pendant le sommeil
  int lum = config.luminosite;
  if (nuit) lum = lum > 70 ? 70 : lum;
  if (cerveau.etat == STATE_SLEEP && page == PAGE_VISAGE) lum = nuit ? 8 : 25;
  if (alarme) lum = 255;
  luminosite = lum;
  if (nuit && !alarme && !bonneNuit) son = SON_AUCUN;
  bonneNuit = false;
}
