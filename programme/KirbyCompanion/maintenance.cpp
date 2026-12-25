#include "maintenance.h"
#include "affichage.h"
#include "config.h"
#include "reseau.h"
#include "codeqr.h"
#include "scene.h"
#include "spotify.h"
#include <DNSServer.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

// ---------- Retour à l'ancien programme en cas de panne ----------

// Appelée par le noyau Arduino : on validera nous-mêmes, après quelques secondes sans plantage.
extern "C" bool verifyRollbackLater() { return true; }

void validerProgramme() {
  esp_ota_img_states_t etat;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &etat) == ESP_OK &&
      etat == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
    Serial.println("Nouveau programme valide.");
  }
}

// ---------- Écran ----------

static EcranReglages vue;
static int progression = 0;

static void dessinReglages(Toile &g, const void *) { dessinerReglages(g, vue); }
static void dessinPreparation(Toile &g, const void *) { dessinerAttente(g, "Réglages", "Je cherche les réseaux WiFi…", -1); }
static void dessinAuRevoir(Toile &g, const void *) { dessinerAttente(g, "C'est noté !", "Je redémarre…", -1); }
static void dessinMaj(Toile &g, const void *) { dessinerAttente(g, "Mise à jour", "Ne me débranche pas !", progression); }

// ---------- Page web ----------

static Compagnon *moi;
static Acces *acces;
static String reseaux[15];  // les plus proches d'abord
static int nbReseaux = 0;
static WebServer serveur(80);
static uint32_t derniereActivite;
static bool installe = false;

static String echapper(const String &s) {
  String r;
  for (char c : s) {
    if (c == '&') r += "&amp;";
    else if (c == '<') r += "&lt;";
    else if (c == '"') r += "&quot;";
    else r += c;
  }
  return r;
}

static String champ(const char *titre, const char *nom, const String &valeur, const char *attributs = "") {
  return String("<label>") + titre + "<input name=" + nom + " value=\"" + echapper(valeur) + "\" " + attributs + "></label>";
}

static String nombre(const char *titre, const char *nom, int v, int mini, int maxi) {
  return champ(titre, nom, String(v), ("type=number min=" + String(mini) + " max=" + String(maxi)).c_str());
}

static String coche(const char *titre, const char *nom, bool v) {
  return String("<label class=c><input type=checkbox name=") + nom + (v ? " checked> " : "> ") + titre + "</label>";
}

static void envoyerPage(int code, const String &message) {
  const Config &c = moi->config;
  char heure[8], anniv[8] = "";
  snprintf(heure, sizeof heure, "%02d:%02d", c.reveilH, c.reveilM);
  if (c.annivMois) snprintf(anniv, sizeof anniv, "%02d/%02d", c.annivJour, c.annivMois);
  String h;
  h.reserve(9000);
  h = F("<!doctype html><html lang=fr><meta charset=utf-8><meta name=viewport content='width=device-width'>"
        "<title>Mon compagnon</title><style>"
        "body{font:17px system-ui,sans-serif;max-width:27em;margin:0 auto;padding:1em;background:#fff3e6;color:#22162c}"
        "h1{color:#d6336c}fieldset{border:0;background:#fff;border-radius:1em;margin:1em 0;padding:1em}"
        "legend{font-weight:700;font-size:1.1em;float:left;width:100%}legend+*{clear:both}label{display:block;margin:.8em 0}"
        "input,select,textarea{display:block;width:100%;padding:.6em;margin-top:.2em;box-sizing:border-box;font:inherit;"
        "border:1px solid #cbb;border-radius:.6em}.c input{display:inline;width:auto}"
        "button{width:100%;padding:.9em;border:0;border-radius:1em;background:#d6336c;color:#fff;font:inherit;font-weight:700}"
        ".m{background:#c3f0df;padding:1em;border-radius:1em}</style><h1>Mon compagnon</h1>");
  if (message.length()) h += "<p class=m>" + message + "</p>";
  h += F("<form method=post action=/reglages><fieldset><legend>WiFi</legend>"
         "<p>Pour l'heure et la météo. Sans WiFi, tout le reste fonctionne.</p>");
  h += "<label>Réseau<select name=ssid><option value=\"\">" + String(nbReseaux ? "Choisis ton réseau" : "Aucun réseau trouvé") + "</option>";
  bool connu = acces->ssid.length() == 0;
  for (int i = 0; i < nbReseaux; ++i) {
    const bool actuel = reseaux[i] == acces->ssid;
    connu |= actuel;
    h += "<option value=\"" + echapper(reseaux[i]) + (actuel ? "\" selected>" : "\">") + echapper(reseaux[i]) + "</option>";
  }
  if (!connu) h += "<option value=\"" + echapper(acces->ssid) + "\" selected>" + echapper(acces->ssid) + " (enregistré)</option>";
  h += "</select></label>";
  h += champ("Absent de la liste ? Écris son nom exact (WiFi 2,4 GHz seulement)", "autre", "",
             "maxlength=32 autocomplete=off autocapitalize=off");
  h += champ("Mot de passe (vide : inchangé)", "mdp", "", "type=password maxlength=63");
  h += champ("Ville pour la météo", "ville", c.ville, "maxlength=38");
  h += F("</fieldset><fieldset><legend>Toi</legend>");
  h += champ("Prénom", "prenom", c.prenom, "maxlength=20");
  h += champ("Anniversaire (JJ/MM)", "anniv", anniv, "maxlength=5 placeholder=14/07");
  h += "<label>Messages, un par ligne<textarea name=messages rows=8 maxlength=900>" + echapper(c.messages) + "</textarea></label>";
  h += coche("Afficher parfois un message sans qu'on le demande", "doux", c.motsDoux);
  h += F("</fieldset><fieldset><legend>Réveil et pauses</legend>");
  h += coche("Réveil activé", "reveil", c.reveilActif);
  h += champ("Heure du réveil", "heure", heure, "type=time");
  h += coche("Seulement du lundi au vendredi", "semaine", c.reveilSemaine);
  h += champ("Texte du réveil", "rtexte", c.reveilTexte, "maxlength=38");
  h += nombre("Concentration (minutes)", "focus", c.focusMin, 5, 90);
  h += nombre("Pause (minutes)", "pause", c.pauseMin, 1, 60);
  h += nombre("Rappel de pause toutes les … minutes (0 : jamais)", "rappel", c.rappelMin, 0, 240);
  h += F("</fieldset><fieldset><legend>Écran et son</legend>");
  h += nombre("Volume (0 à 100)", "volume", c.volume, 0, 100);
  h += nombre("Luminosité (30 à 255)", "lum", c.luminosite, 30, 255);
  h += nombre("Nuit silencieuse et tamisée : début (heure)", "nd", c.nuitDebut, 0, 23);
  h += nombre("Fin (heure, identique au début : pas de nuit)", "nf", c.nuitFin, 0, 23);
  h += coche("Suivre cet horaire (sinon, seulement le bouton de l'écran Nuit)", "na", c.nuitAuto);
  h += coche("Neige en décembre", "saisons", c.saisons);
  h += coche("Réagir au souffle (le micro mesure seulement le volume, rien n'est enregistré)", "micro", c.micro);
  h += coche("Régler le souffle : elle demandera de souffler", "souffle", c.souffleVolume == 1);
  h += "<label>Orientation de l'image<select name=rot>";
  for (int i = 0; i < 4; ++i)
    h += "<option value=" + String(i) + (i == c.rotation ? " selected>" : ">") + String(i * 90) + "°</option>";
  h += F("</select></label></fieldset><fieldset><legend>Spotify</legend>");
  h += coche("Afficher l'écran Spotify (il explique comment relier un compte Premium)", "spotify", c.spotify);
  h += coche("Oublier le compte Spotify relié", "oubli", false);
  h += F("</fieldset><button>Enregistrer</button>"
         "<details><summary><br>Avancé</summary>");
  h += champ("Mot de passe pour programmer par WiFi depuis l'IDE (8 caractères minimum, vide : inchangé)", "ota", "",
             "type=password minlength=8 maxlength=63");
  h += F("</details></form><details><summary>Installer un nouveau programme</summary>"
         "<form method=post action=/maj enctype=multipart/form-data><input type=file name=f accept=.bin required>"
         "<br><button>Installer</button></form></details></html>");
  serveur.send(code, "text/html; charset=utf-8", h);
}

template <size_t N>
static void copier(char (&dest)[N], const String &s) {
  size_t n = min(s.length(), N - 1);
  while (n < s.length() && n > 0 && (s[n] & 0xC0) == 0x80) --n;  // ne pas couper une lettre accentuée
  memcpy(dest, s.c_str(), n);
  memset(dest + n, 0, N - n);
}

static int entier(const char *nom, int mini, int maxi, int ancien) {
  const String s = serveur.arg(nom);
  return s.length() ? constrain(s.toInt(), mini, maxi) : ancien;
}

[[noreturn]] static void redemarrer() {
  afficher(dessinAuRevoir, nullptr);
  delay(1200);  // laisse partir la réponse
  ESP.restart();
  while (true) delay(1000);
}

static void recevoirReglages() {
  Config &c = moi->config;
  const String autre = serveur.arg("autre"), mdp = serveur.arg("mdp");
  const String ssid = autre.length() ? autre : serveur.arg("ssid");
  const bool change = ssid != acces->ssid || mdp.length();
  if (ssid != acces->ssid || mdp.length()) acces->motDePasse = mdp;
  acces->ssid = ssid;
  if (serveur.arg("ota").length() >= 8) acces->motDePasseOta = serveur.arg("ota");
  acces->aVerifier = change && ssid.length();

  String ville = serveur.arg("ville"), prenom = serveur.arg("prenom");
  ville.trim(), prenom.trim();
  copier(c.ville, ville);
  copier(c.prenom, prenom);
  copier(c.messages, serveur.arg("messages"));
  copier(c.reveilTexte, serveur.arg("rtexte"));
  int j = 0, m = 0;
  if (sscanf(serveur.arg("anniv").c_str(), "%d/%d", &j, &m) == 2 && j >= 1 && j <= 31 && m >= 1 && m <= 12)
    c.annivJour = j, c.annivMois = m;
  else c.annivJour = c.annivMois = 0;
  int hh, mm;
  if (sscanf(serveur.arg("heure").c_str(), "%d:%d", &hh, &mm) == 2 && hh >= 0 && hh < 24 && mm >= 0 && mm < 60)
    c.reveilH = hh, c.reveilM = mm;
  c.reveilActif = serveur.hasArg("reveil");
  c.reveilSemaine = serveur.hasArg("semaine");
  c.motsDoux = serveur.hasArg("doux");
  c.saisons = serveur.hasArg("saisons");
  c.micro = serveur.hasArg("micro");
  if (serveur.hasArg("souffle")) c.souffleVolume = 1, c.souffleGraves = 0;
  else if (c.souffleVolume == 1) c.souffleVolume = 0;
  c.spotify = serveur.hasArg("spotify");
  if (serveur.hasArg("oubli")) oublierSpotify();
  c.focusMin = entier("focus", 5, 90, c.focusMin);
  c.pauseMin = entier("pause", 1, 60, c.pauseMin);
  c.rappelMin = entier("rappel", 0, 240, c.rappelMin);
  c.volume = entier("volume", 0, 100, c.volume);
  c.luminosite = entier("lum", 30, 255, c.luminosite);
  c.nuitDebut = entier("nd", 0, 23, c.nuitDebut);
  c.nuitFin = entier("nf", 0, 23, c.nuitFin);
  c.nuitAuto = serveur.hasArg("na");
  c.rotation = entier("rot", 0, 3, c.rotation);
  enregistrerConfig(c);
  enregistrerAcces(*acces);
  envoyerPage(200, "C'est enregistré ! Je redémarre, tu peux fermer cette page.");
  redemarrer();
}

static void recevoirFichier() {
  HTTPUpload &u = serveur.upload();
  derniereActivite = millis();
  if (u.status == UPLOAD_FILE_START) {
    installe = false;
    progression = 0;
    afficher(dessinMaj, nullptr);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (Update.isRunning() && Update.write(u.buf, u.currentSize) != u.currentSize) Update.printError(Serial);
    const int total = serveur.clientContentLength();
    const int p = total > 0 ? uint64_t(u.totalSize) * 100 / total : 0;
    if (p != progression) {
      progression = p;
      afficher(dessinMaj, nullptr);
    }
  } else if (u.status == UPLOAD_FILE_END) {
    installe = Update.end(true);
    if (!installe) Update.printError(Serial);
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
  }
}

static void chercherReseaux() {
  WiFi.setScanTimeout(12000);
  int n = 0;
  for (int essai = 0; essai < 2 && n <= 0; ++essai) {
    if (essai) delay(500);
    n = WiFi.scanNetworks();
  }
  for (int i = 0; i < n && nbReseaux < 15; ++i) {
    const String nom = WiFi.SSID(i);
    bool nouveau = nom.length() > 0;
    for (int j = 0; j < nbReseaux; ++j) nouveau &= reseaux[j] != nom;  // plusieurs bornes, un seul nom
    if (nouveau) reseaux[nbReseaux++] = nom;
  }
  Serial.printf("Recherche WiFi : %d reponses, %d reseaux\n", n, nbReseaux);
  WiFi.scanDelete();
}

void modeReglages(Compagnon &c, Acces &a, bool (*toucher)()) {
  moi = &c;
  acces = &a;
  enregistrerSouvenirs(c.souvenirs);
  reglerLuminosite(200);
  afficher(dessinPreparation, nullptr);
  arreterReseau();

  WiFi.mode(WIFI_STA);
  chercherReseaux();

  WiFi.mode(WIFI_AP);
  snprintf(vue.reseau, sizeof vue.reseau, "Figurine-%04lx", (unsigned long)((ESP.getEfuseMac() >> 24) & 0xFFFF));
  // Mot de passe tiré au hasard à chaque fois et visible seulement sur l'écran.
  snprintf(vue.cle, sizeof vue.cle, "%lu", 10000000UL + esp_random() % 90000000UL);
  vue.ok = WiFi.softAP(vue.reseau, vue.cle, 1, 0, 2);
  char texte[80];
  snprintf(texte, sizeof texte, "WIFI:T:WPA;S:%s;P:%s;;", vue.reseau, vue.cle);
  genererQr(vue.qr, texte);
  afficher(dessinReglages, nullptr);
  Serial.printf("Reglages : reseau %s, page http://192.168.4.1\n", vue.reseau);

  // Toutes les adresses mènent à la page : le téléphone l'ouvre tout seul après la connexion.
  DNSServer dns;
  dns.start(53, "*", WiFi.softAPIP());
  serveur.on("/", HTTP_GET, [] { envoyerPage(200, ""); });
  serveur.on("/reglages", HTTP_POST, recevoirReglages);
  serveur.on("/maj", HTTP_POST, [] {
    if (installe) {
      envoyerPage(200, "Programme installé ! Je redémarre.");
      redemarrer();
    }
    afficher(dessinReglages, nullptr);
    envoyerPage(400, String("Échec : ") + Update.errorString() + ". L'ancien programme est conservé.");
  }, recevoirFichier);
  serveur.onNotFound([] {
    serveur.sendHeader("Location", "http://192.168.4.1/");
    serveur.send(302, "text/plain", "");
  });
  serveur.begin();

  const uint32_t debut = derniereActivite = millis();
  bool valide = false, relache = false;
  uint32_t dernierDoigt = debut, debutDoigt = debut, prochaineLecture = 0;
  while (millis() - derniereActivite < DUREE_MAINTENANCE) {
    dns.processNextRequest();
    serveur.handleClient();
    const uint32_t t = millis();
    if (int32_t(t - prochaineLecture) >= 0) {
      prochaineLecture = t + 30;
      if (toucher()) {
        if (t - dernierDoigt > 120) debutDoigt = t;
        dernierDoigt = t;
        if (relache && t - debutDoigt >= 300) {  // appui franc : une lecture parasite ne suffit pas
          Serial.println("Reglages : quittes par un appui");
          break;
        }
      } else if (t - dernierDoigt > 800) {
        relache = true;  // le doigt de l'appui long est bien parti
      }
    }
    if (WiFi.softAPgetStationNum()) derniereActivite = t;
    if (!valide && t - debut > 15000) validerProgramme(), valide = true;
    delay(2);
  }
  redemarrer();
}
