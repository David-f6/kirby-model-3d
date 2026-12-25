#include "spotify.h"
#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <cJSON.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <mbedtls/base64.h>
#include <mbedtls/sha256.h>
#include "codeqr.h"
#include "config.h"
#include "lecture.h"
#include "pochette.h"
#include "reseau.h"

static const char *ESPACE = "spotify";
static const char *RETOUR = "http://127.0.0.1:8888/callback";
static const char *DROITS = "user-read-playback-state user-modify-playback-state";
constexpr uint32_t PERIODE_VISIBLE = 8000, PERIODE_CACHEE = 90000;
constexpr size_t MAX_REPONSE = 160 * 1024;

static SemaphoreHandle_t verrou = nullptr;
static QueueHandle_t commandes;
static EtatSpotify etat;                                    // protégé par verrou
static String client, renouvellement, codeRecu;             // protégés par verrou
static String verificateur, temoin, cle;                    // liaison en cours, seulement dans loop()
static String verificateurEnvoye;                           // protégé par verrou
static volatile bool pageVisible = false;
static WebServer *serveur = nullptr;

struct Garde {
  Garde() { xSemaphoreTake(verrou, portMAX_DELAY); }
  ~Garde() { xSemaphoreGive(verrou); }
};

static void garderAcces() {
  Preferences p;
  if (!p.begin(ESPACE, false)) return;
  p.putString("client", client);
  p.putString("jeton", renouvellement);
  p.end();
}

void oublierSpotify() {
  Preferences p;
  if (p.begin(ESPACE, false)) p.clear(), p.end();
}

static void dire(const char *s) {
  Garde g;
  snprintf(etat.message, sizeof etat.message, "%s", s);
}

static String encoder(const String &s) {
  String r;
  char b[4];
  for (uint8_t c : s) {
    if (isAlphaNumeric(c) || c == '-' || c == '.' || c == '_' || c == '~') r += char(c);
    else snprintf(b, sizeof b, "%%%02X", c), r += b;
  }
  return r;
}

// ---------- Requêtes, dans la tâche Spotify ----------

struct Reponse {
  int code = 0, attendre = 0;  // attendre : secondes demandées par Spotify
  char *corps = nullptr;       // terminé par 0, en PSRAM
  size_t taille = 0;
  ~Reponse() { free(corps); }
};

static esp_err_t entete(esp_http_client_event_t *e) {
  if (e->event_id == HTTP_EVENT_ON_HEADER && !strcasecmp(e->header_key, "Retry-After"))
    ((Reponse *)e->user_data)->attendre = atoi(e->header_value);
  return ESP_OK;
}

static void requete(Reponse &r, const char *url, esp_http_client_method_t methode, const String &jeton, const String &formulaire = "") {
  esp_http_client_config_t c = {};
  c.url = url;
  c.method = methode;
  c.timeout_ms = 10000;
  c.buffer_size = 2048;
  c.buffer_size_tx = 2048;
  c.crt_bundle_attach = esp_crt_bundle_attach;  // le certificat du site est vérifié
  c.event_handler = entete;
  c.user_data = &r;
  esp_http_client_handle_t h = esp_http_client_init(&c);
  if (!h) return;
  if (jeton.length()) esp_http_client_set_header(h, "Authorization", ("Bearer " + jeton).c_str());
  if (formulaire.length()) esp_http_client_set_header(h, "Content-Type", "application/x-www-form-urlencoded");
  if (esp_http_client_open(h, formulaire.length()) == ESP_OK &&
      esp_http_client_write(h, formulaire.c_str(), formulaire.length()) == int(formulaire.length())) {
    esp_http_client_fetch_headers(h);
    r.code = esp_http_client_get_status_code(h);
    size_t place = 0;
    while (r.code != 204) {
      if (place - r.taille < 2049) {
        if (place >= MAX_REPONSE) break;
        place += 16384;
        char *p = (char *)heap_caps_realloc(r.corps, place, MALLOC_CAP_SPIRAM);
        if (!p) break;
        r.corps = p;
      }
      const int n = esp_http_client_read(h, r.corps + r.taille, 2048);
      if (n <= 0) break;
      r.taille += n;
    }
    if (r.corps) r.corps[r.taille] = 0;
  }
  esp_http_client_cleanup(h);
}

static String acces;             // jeton d'une heure, seulement dans cette tâche
static uint32_t accesObtenu = 0, accesDuree = 0;

static void delier(const char *raison) {
  Garde g;
  renouvellement = "";
  acces = "";
  etat.phase = EtatSpotify::A_LIER;
  snprintf(etat.message, sizeof etat.message, "%s", raison);
  garderAcces();
}

static bool obtenirJeton(const String &formulaire, bool liaison) {
  Reponse r;
  requete(r, "https://accounts.spotify.com/api/token", HTTP_METHOD_POST, "", formulaire);
  cJSON *j = r.corps ? cJSON_Parse(r.corps) : nullptr;
  const cJSON *a = cJSON_GetObjectItem(j, "access_token"), *n = cJSON_GetObjectItem(j, "refresh_token"),
              *d = cJSON_GetObjectItem(j, "expires_in"), *erreur = cJSON_GetObjectItem(j, "error");
  const bool ok = r.code == 200 && cJSON_IsString(a);
  if (ok) {
    acces = a->valuestring;
    accesObtenu = millis();
    accesDuree = (cJSON_IsNumber(d) ? d->valueint : 3600) * 1000UL;
    if (cJSON_IsString(n) && renouvellement != n->valuestring) {  // Spotify peut en donner un nouveau
      Garde g;
      renouvellement = n->valuestring;
      garderAcces();
    }
  } else if (liaison) {
    delier("Spotify a refusé. Recommence la liaison.");
  } else if (cJSON_IsString(erreur) && !strcmp(erreur->valuestring, "invalid_grant")) {
    delier("L'autorisation a expiré. Relie Spotify à nouveau.");  // au bout de 180 jours
  }
  Serial.printf("Spotify : autorisation, reponse %d\n", r.code);
  cJSON_Delete(j);
  return ok;
}

static bool avoirAcces() {
  String code, v, c, n;
  {
    Garde g;
    code = codeRecu, v = verificateurEnvoye, c = client, n = renouvellement;
    codeRecu = "";
  }
  if (code.length())
    return obtenirJeton("grant_type=authorization_code&code=" + encoder(code) + "&redirect_uri=" + encoder(RETOUR) +
                            "&client_id=" + encoder(c) + "&code_verifier=" + v, true);
  if (acces.length() && millis() - accesObtenu < accesDuree - 60000) return true;
  return n.length() && obtenirJeton("grant_type=refresh_token&refresh_token=" + encoder(n) + "&client_id=" + encoder(c), false);
}

static void chargerPochette(const char *url) {
  static uint16_t *images[2] = {};
  static int derniere = 0;
  for (uint16_t *&p : images)
    if (!p) p = (uint16_t *)heap_caps_malloc(COTE_POCHETTE * COTE_POCHETTE * 2, MALLOC_CAP_SPIRAM);
  {
    Garde g;
    etat.pochette = nullptr;
  }
  if (!url[0] || !images[0] || !images[1]) return;
  Reponse r;
  requete(r, url, HTTP_METHOD_GET, "");
  derniere ^= 1;  // l'écran peut encore lire l'autre
  if (r.code == 200 && r.corps && decoderPochette((const uint8_t *)r.corps, r.taille, images[derniere], COTE_POCHETTE)) {
    Garde g;
    etat.pochette = images[derniere];
  }
}

// Renvoie le délai avant la prochaine lecture, en ms.
static uint32_t actualiser() {
  static String imageAffichee;
  if (!avoirAcces()) return 15000;
  Reponse r;
  requete(r, "https://api.spotify.com/v1/me/player?additional_types=track,episode", HTTP_METHOD_GET, acces);
  if (r.code == 401) {
    acces = "";
    return 1000;
  }
  if (r.code == 429) return max(r.attendre, 30) * 1000UL;  // trop de demandes : patienter
  if (r.code == 403) {
    dire("Spotify refuse l'accès : compte Premium et utilisateur autorisé ?");
    Garde g;
    etat.phase = EtatSpotify::RIEN;
    return 60000;
  }
  if (r.code != 200 && r.code != 204) return 15000;  // panne passagère : garder l'affichage

  EtatSpotify lu;
  static char image[256];
  const bool ok = r.code == 200 && r.corps && lireLecture(r.corps, lu, image, sizeof image);
  {
    Garde g;
    etat.message[0] = 0;
    etat.phase = ok ? EtatSpotify::PRET : EtatSpotify::RIEN;
    if (ok) {
      strcpy(etat.titre, lu.titre), strcpy(etat.artiste, lu.artiste), strcpy(etat.album, lu.album);
      etat.joue = lu.joue, etat.progres = lu.progres, etat.duree = lu.duree;
      etat.recu = millis();
    }
  }
  if (!ok) return pageVisible ? PERIODE_VISIBLE : PERIODE_CACHEE;
  if (pageVisible && imageAffichee != image) {
    chargerPochette(image);
    imageAffichee = image;
  }
  const uint32_t periode = pageVisible ? PERIODE_VISIBLE : PERIODE_CACHEE, reste = lu.duree > lu.progres ? lu.duree - lu.progres + 700 : periode;
  return lu.joue && pageVisible && reste < periode ? reste : periode;  // juste après la fin du morceau
}

static void executer(CommandeSpotify c) {
  if (!avoirAcces()) return;
  bool pause;
  {
    Garde g;
    pause = !etat.joue;  // déjà inversé à l'écran au moment de la tape
  }
  Reponse r;
  if (c == SPO_LECTURE)
    requete(r, pause ? "https://api.spotify.com/v1/me/player/pause" : "https://api.spotify.com/v1/me/player/play", HTTP_METHOD_PUT, acces);
  else
    requete(r, c == SPO_SUIVANT ? "https://api.spotify.com/v1/me/player/next" : "https://api.spotify.com/v1/me/player/previous",
            HTTP_METHOD_POST, acces);
  Serial.printf("Spotify : commande %d, reponse %d\n", c, r.code);
  vTaskDelay(pdMS_TO_TICKS(700));  // le temps que Spotify change de morceau
  actualiser();
  if (r.code == 404) dire("Ouvre Spotify sur un appareil");
  if (r.code == 403) dire("Commande refusée par Spotify");
}

static void tacheSpotify(void *) {
  uint32_t prochaine = millis();
  bool etaitVisible = false;
  while (true) {
    CommandeSpotify c = SPO_RIEN;
    const bool recue = xQueueReceive(commandes, &c, pdMS_TO_TICKS(250)) == pdTRUE;
    bool pret, code;
    {
      Garde g;
      code = codeRecu.length();
      pret = code || renouvellement.length();
      if (!pret) etat.phase = wifiConnecte() ? EtatSpotify::A_LIER : EtatSpotify::SANS_WIFI;
      else if (!wifiConnecte()) etat.phase = EtatSpotify::SANS_WIFI;
      else if (etat.phase != EtatSpotify::PRET) etat.phase = EtatSpotify::RIEN;
    }
    if (pageVisible && !etaitVisible) prochaine = millis();
    etaitVisible = pageVisible;
    if (!pret || !wifiConnecte()) continue;
    if (recue && c != SPO_RIEN) {
      executer(c);
      prochaine = millis() + PERIODE_VISIBLE;
    } else if (code || int32_t(millis() - prochaine) >= 0) {
      const uint32_t d = actualiser();
      prochaine = millis() + d;
    }
  }
}

// ---------- Page de liaison, ouverte depuis un téléphone sur le même WiFi ----------

static String auHasard(int n) {
  static const char LETTRES[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  String s;
  while (n--) s += LETTRES[esp_random() & 63];
  return s;
}

static String adresseAutorisation() {
  if (!verificateur.length()) verificateur = auHasard(64), temoin = auHasard(16);
  uint8_t h[32];
  mbedtls_sha256((const uint8_t *)verificateur.c_str(), verificateur.length(), h, 0);
  char b[48];
  size_t n = 0;
  mbedtls_base64_encode((uint8_t *)b, sizeof b, &n, h, sizeof h);
  b[n] = 0;
  String defi = b;
  defi.replace("+", "-"), defi.replace("/", "_"), defi.replace("=", "");
  return "https://accounts.spotify.com/authorize?response_type=code&client_id=" + client + "&scope=" + encoder(DROITS) +
         "&redirect_uri=" + encoder(RETOUR) + "&state=" + temoin + "&code_challenge_method=S256&code_challenge=" + defi;
}

static bool autorise() {
  if (serveur->arg("k") == cle) return true;
  serveur->send(403, "text/plain; charset=utf-8", "Scanne le QR code affiché sur la figurine.");
  return false;
}

static void envoyerPage(const String &message) {
  String id;
  {
    Garde g;
    id = client;
  }
  String h = F("<!doctype html><html lang=fr><meta charset=utf-8><meta name=viewport content='width=device-width'>"
               "<title>Relier Spotify</title><style>body{font:17px system-ui,sans-serif;max-width:27em;margin:0 auto;padding:1em;"
               "background:#fff3e6;color:#22162c}h1{color:#d6336c}section{background:#fff;border-radius:1em;margin:1em 0;padding:1em}"
               "input{width:100%;padding:.6em;box-sizing:border-box;font:inherit;border:1px solid #cbb;border-radius:.6em}"
               "button,.b{display:block;width:100%;box-sizing:border-box;text-align:center;text-decoration:none;margin-top:.8em;padding:.9em;"
               "border:0;border-radius:1em;background:#d6336c;color:#fff;font:inherit;font-weight:700}code{word-break:break-all;"
               "background:#f6e9f0}.m{background:#c3f0df;padding:1em;border-radius:1em}</style><h1>Relier Spotify</h1>");
  if (message.length()) h += "<p class=m>" + message + "</p>";
  h += F("<section><h2>1. Créer l'accès</h2><p>À faire une seule fois, avec un compte Spotify Premium. Sur "
         "<a href='https://developer.spotify.com/dashboard' target=_blank>developer.spotify.com/dashboard</a>, crée une application, "
         "coche « Web API » et indique cette adresse de redirection :</p><p><code>");
  h += RETOUR;
  h += F("</code></p><p>Copie ensuite son « Client ID » ici. Le « Client secret » ne sert pas, ne le donne pas.</p><form method=post action=/id>"
         "<input type=hidden name=k value='");
  h += cle + "'><input name=id maxlength=32 pattern='[0-9a-zA-Z]{32}' required placeholder='Client ID' value='" + id + "'><button>Enregistrer</button></form></section>";
  if (id.length()) {
    h += "<section><h2>2. Donner l'autorisation</h2><p>Connecte-toi et accepte. Le navigateur affichera ensuite une page qui ne s'ouvre pas : "
         "c'est normal. Copie toute son adresse, elle commence par <code>http://127.0.0.1</code>.</p><a class=b target=_blank href='" +
         adresseAutorisation() + "'>Ouvrir Spotify</a></section>";
    h += "<section><h2>3. Coller l'adresse</h2><form method=post action=/code><input type=hidden name=k value='" + cle +
         "'><input name=adresse required autocomplete=off placeholder='http://127.0.0.1:8888/callback?code=…'><button>Relier</button></form></section>";
  }
  h += F("<p>La figurine peut seulement voir ce qui est écouté et commander la lecture. L'accès se retire à tout moment sur "
         "spotify.com/account/apps, et se renouvelle tous les six mois.</p></html>");
  serveur->send(200, "text/html; charset=utf-8", h);
}

static String extraire(const String &s, const char *nom) {  // valeur d'un paramètre dans une adresse
  int i = s.indexOf(String("?") + nom + "=");
  if (i < 0) i = s.indexOf(String("&") + nom + "=");
  if (i < 0) return "";
  i += strlen(nom) + 2;
  int j = i;
  while (j < int(s.length()) && s[j] != '&' && s[j] != '#' && s[j] != ' ') ++j;
  return WebServer::urlDecode(s.substring(i, j));
}

static void ouvrirServeur() {
  serveur = new WebServer(80);
  char b[8];
  snprintf(b, sizeof b, "%06lu", (unsigned long)(esp_random() % 1000000));
  cle = b;
  serveur->on("/", HTTP_GET, [] { if (autorise()) envoyerPage(""); });
  serveur->on("/id", HTTP_POST, [] {
    if (!autorise()) return;
    String id = serveur->arg("id");
    id.trim();
    bool ok = id.length() == 32;
    for (char c : id) ok &= isAlphaNumeric(c);
    if (ok) {
      Garde g;
      client = id;
      verificateur = "";
      garderAcces();
    }
    envoyerPage(ok ? "Enregistré. Passe à l'étape 2." : "Le Client ID doit faire 32 caractères.");
  });
  serveur->on("/code", HTTP_POST, [] {
    if (!autorise()) return;
    const String a = serveur->arg("adresse"), code = extraire(a, "code");
    if (!code.length() || extraire(a, "state") != temoin || !temoin.length()) {
      envoyerPage("Cette adresse ne convient pas. Recommence à l'étape 2 et copie l'adresse entière.");
      return;
    }
    {
      Garde g;
      codeRecu = code;
      verificateurEnvoye = verificateur;
      etat.message[0] = 0;
    }
    verificateur = "";  // un code ne sert qu'une fois
    serveur->send(200, "text/html; charset=utf-8", "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'>"
                  "<h1>C'est envoyé !</h1><p>Regarde la figurine : la musique en cours s'affiche dans quelques secondes.</p>");
  });
  serveur->begin();
}

void gererSpotify(bool visible) {
  if (!verrou) return;
  pageVisible = visible;
  EtatSpotify::Phase phase;
  {
    Garde g;
    phase = etat.phase;
  }
  if (phase == EtatSpotify::A_LIER && visible && !serveur) {
    ouvrirServeur();
    static Qr qr;
    const String u = "http://" + WiFi.localIP().toString() + "/?k=" + cle;
    genererQr(qr, u.c_str());
    Garde g;
    etat.qr = qr;
    snprintf(etat.adresse, sizeof etat.adresse, "%s", u.c_str());
  } else if (serveur && (phase == EtatSpotify::PRET || phase == EtatSpotify::SANS_WIFI)) {
    serveur->stop();
    delete serveur;
    serveur = nullptr;
  }
  if (serveur) serveur->handleClient();
}

void lireSpotify(EtatSpotify &e) {
  if (!verrou) return;
  Garde g;
  e = etat;
}

void commanderSpotify(CommandeSpotify c) {
  if (!verrou || c == SPO_RIEN) return;
  if (c == SPO_LECTURE) {  // réponse immédiate à l'écran, corrigée ensuite
    Garde g;
    const uint32_t t = millis();
    if (etat.joue) etat.progres += t - etat.recu;
    etat.recu = t;
    etat.joue = !etat.joue;
  }
  xQueueSend(commandes, &c, 0);
}

void demarrerSpotify() {
  verrou = xSemaphoreCreateMutex();
  commandes = xQueueCreate(4, sizeof(CommandeSpotify));
  Preferences p;
  if (p.begin(ESPACE, true)) {
    client = p.getString("client", "");
    renouvellement = p.getString("jeton", "");
    p.end();
  }
  static cJSON_Hooks memoire = {[](size_t n) { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); }, free};
  cJSON_InitHooks(&memoire);
  xTaskCreatePinnedToCore(tacheSpotify, "spotify", 10240, nullptr, 1, nullptr, 1);
}
