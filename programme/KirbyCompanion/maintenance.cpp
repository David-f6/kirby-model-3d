#include "maintenance.h"
#include "config.h"
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

static Arduino_GFX *toile;
static String motOta;
static bool wifiVoulu = false, otaPret = false;

// ---------- Réglages ----------

void Reglages::charger() {
  Preferences p;
  if (!p.begin("figurine", true)) {  // premier démarrage : rien d'enregistré
    volume = VOLUME_DEFAUT;
    return;
  }
  ssid = p.getString("ssid", "");
  motDePasse = p.getString("mdp", "");
  motDePasseOta = p.getString("ota", "");
  rotation = p.getUChar("rot", 0) & 3;
  volume = min<uint8_t>(p.getUChar("vol", VOLUME_DEFAUT), 100);
  p.end();
}

void Reglages::enregistrer() const {
  Preferences p;
  p.begin("figurine", false);
  p.putString("ssid", ssid);
  p.putString("mdp", motDePasse);
  p.putString("ota", motDePasseOta);
  p.putUChar("rot", rotation);
  p.putUChar("vol", volume);
  p.end();
}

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

// ---------- Affichage ----------

static void ligne(const String &texte, int y, int taille = 2) {
  toile->setTextSize(taille);
  toile->setCursor((TAILLE - int(texte.length()) * 6 * taille) / 2, y);
  toile->print(texte);
}

static void ecranMiseAJour(int pourcent) {
  static int dernier = -1;
  if (pourcent == dernier) return;
  dernier = pourcent;
  toile->fillScreen(0x0000);
  toile->setTextColor(0xFFFF);
  ligne("MISE A JOUR", 170, 3);
  ligne("Ne pas debrancher", 215);
  toile->drawRect(113, 255, 240, 22, 0xFFFF);
  toile->fillRect(116, 258, 234 * constrain(pourcent, 0, 100) / 100, 16, 0xFFFF);
  toile->flush();
}

// ---------- WiFi de la maison ----------

void demarrerWifi(const Reglages &r, Arduino_GFX *t) {
  toile = t;
  motOta = r.motDePasseOta;
  wifiVoulu = r.ssid.length() && motOta.length() >= 8;
  if (!wifiVoulu) return;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(r.ssid.c_str(), r.motDePasse.c_str());
}

void gererWifi() {
  if (!wifiVoulu) return;
  if (!otaPret) {
    if (WiFi.status() != WL_CONNECTED) return;
    ArduinoOTA.setHostname("kirby-robot");
    ArduinoOTA.setPassword(motOta.c_str());
    ArduinoOTA.onStart([] { ecranMiseAJour(0); });
    ArduinoOTA.onProgress([](unsigned fait, unsigned total) {
      if (total) ecranMiseAJour(uint64_t(fait) * 100 / total);
    });
    ArduinoOTA.begin();
    otaPret = true;
    Serial.printf("WiFi connecte, mise a jour possible sur %s\n", WiFi.localIP().toString().c_str());
  }
  ArduinoOTA.handle();
}

// ---------- Mode maintenance ----------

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

static String page(const Reglages &r, const String &message) {
  String h = F("<!doctype html><html lang=fr><meta charset=utf-8>"
               "<meta name=viewport content='width=device-width'><title>Figurine</title>"
               "<style>body{font:16px sans-serif;max-width:26em;margin:2em auto;padding:0 1em}"
               "label{display:block;margin:.8em 0}input,select{width:100%;padding:.5em;"
               "box-sizing:border-box}button{padding:.7em 1.2em}</style><h1>Figurine</h1>");
  if (message.length()) h += "<p><b>" + message + "</b></p>";
  h += F("<h2>Programme</h2><form method=post action=/maj enctype=multipart/form-data>"
         "<label>Fichier KirbyCompanion.ino.bin<input type=file name=f accept=.bin required></label>"
         "<button>Installer</button></form>"
         "<h2>R&eacute;glages</h2><form method=post action=/reglages>");
  h += "<label>WiFi 2,4 GHz (facultatif)<input name=ssid maxlength=32 value=\"" + echapper(r.ssid) + "\"></label>";
  h += F("<label>Mot de passe WiFi (vide : inchang&eacute;)<input name=mdp type=password maxlength=63></label>"
         "<label>Mot de passe de mise &agrave; jour, 8 caract&egrave;res minimum (vide : inchang&eacute;)"
         "<input name=ota type=password minlength=8 maxlength=63></label>"
         "<label>Orientation de l'image<select name=rot>");
  for (int i = 0; i < 4; ++i)
    h += "<option value=" + String(i) + (i == r.rotation ? " selected>" : ">") + String(i * 90) + "&deg;</option>";
  h += "</select></label><label>Volume (0 &agrave; 100)<input name=vol type=number min=0 max=100 value=" +
       String(r.volume) + "></label><button>Enregistrer et red&eacute;marrer</button></form></html>";
  return h;
}

[[noreturn]] static void redemarrer() {
  delay(800);  // laisse partir la réponse HTTP
  ESP.restart();
  while (true) delay(1000);
}

void modeMaintenance(Reglages &r, Arduino_GFX *t) {
  toile = t;
  static WebServer serveur(80);
  static uint32_t derniereActivite;
  static bool installe = false;
  derniereActivite = millis();

  if (otaPret) ArduinoOTA.end();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  // Mot de passe tiré au hasard à chaque fois et visible seulement sur l'écran.
  const String nom = "Figurine-" + String(uint32_t(ESP.getEfuseMac() >> 24) & 0xFFFF, HEX);
  const String cle = String(10000000UL + esp_random() % 90000000UL);
  const bool ok = WiFi.softAP(nom.c_str(), cle.c_str(), 1, 0, 1);

  toile->fillScreen(0x0000);
  toile->setTextColor(0xFFFF);
  ligne("MAINTENANCE", 95, 3);
  ligne(ok ? "1. WiFi du telephone" : "Erreur WiFi", 150);
  ligne(nom, 178, 3);
  ligne("Mot de passe", 222);
  ligne(cle, 248, 3);
  ligne("2. Navigateur", 296);
  ligne("192.168.4.1", 322, 3);
  ligne("Retour auto : 5 min", 370);
  toile->flush();
  Serial.printf("Maintenance : reseau %s, page http://192.168.4.1\n", nom.c_str());

  serveur.on("/", HTTP_GET, [&r] {
    derniereActivite = millis();
    serveur.send(200, "text/html", page(r, ""));
  });

  serveur.on("/reglages", HTTP_POST, [&r] {
    r.ssid = serveur.arg("ssid");
    if (r.ssid.isEmpty()) r.motDePasse = "";
    else if (serveur.arg("mdp").length()) r.motDePasse = serveur.arg("mdp");
    if (serveur.arg("ota").length() >= 8) r.motDePasseOta = serveur.arg("ota");
    r.rotation = serveur.arg("rot").toInt() & 3;
    r.volume = constrain(serveur.arg("vol").toInt(), 0, 100);
    r.enregistrer();
    serveur.send(200, "text/html", page(r, "Enregistr&eacute;. La figurine red&eacute;marre."));
    redemarrer();
  });

  serveur.on(
      "/maj", HTTP_POST,
      [&r] {
        if (installe) {
          serveur.send(200, "text/html", page(r, "Install&eacute;. La figurine red&eacute;marre."));
          redemarrer();
        }
        const String erreur = Update.errorString();
        serveur.send(400, "text/html", page(r, "&Eacute;chec : " + erreur + ". L'ancien programme est conserv&eacute;."));
      },
      [] {
        HTTPUpload &u = serveur.upload();
        derniereActivite = millis();
        if (u.status == UPLOAD_FILE_START) {
          installe = false;
          ecranMiseAJour(0);
          if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
        } else if (u.status == UPLOAD_FILE_WRITE) {
          if (Update.isRunning() && Update.write(u.buf, u.currentSize) != u.currentSize) Update.printError(Serial);
          const int total = serveur.clientContentLength();
          if (total > 0) ecranMiseAJour(uint64_t(u.totalSize) * 100 / total);
        } else if (u.status == UPLOAD_FILE_END) {
          installe = Update.end(true);
          if (!installe) Update.printError(Serial);
        } else if (u.status == UPLOAD_FILE_ABORTED) {
          Update.abort();
        }
      });

  serveur.begin();
  const uint32_t debut = millis();
  bool valide = false;
  while (millis() - derniereActivite < DUREE_MAINTENANCE) {
    serveur.handleClient();
    if (!valide && millis() - debut > 15000) {
      validerProgramme();
      valide = true;
    }
    delay(2);
  }
  redemarrer();
}
