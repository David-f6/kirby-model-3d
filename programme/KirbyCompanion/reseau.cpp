#include "reseau.h"
#include "affichage.h"
#include "scene.h"
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <time.h>

static String motOta, ville;
static bool voulu = false, otaPret = false;
static Meteo meteo;
static SemaphoreHandle_t verrou = nullptr;

// Suivi des coupures, pour le diagnostic
static volatile uint32_t coupures = 0;
static volatile int raison = 0;
static volatile bool etaitConnecte = false, reveillerRadio = false;
static uint32_t perduA = 0;

EtatWifi etatWifi() { return {wifiConnecte() ? WiFi.RSSI() : 0, WiFi.channel(), coupures, raison}; }

bool wifiConnecte() { return voulu && WiFi.status() == WL_CONNECTED; }

// ---------- Heure ----------

Heure lireHeure() {
  Heure h;
  const time_t t = time(nullptr);
  if (t < 1700000000) return h;  // pas encore synchronisée
  struct tm m;
  localtime_r(&t, &m);
  h.valide = true;
  h.an = m.tm_year + 1900, h.mois = m.tm_mon + 1, h.jour = m.tm_mday, h.jsem = m.tm_wday;
  h.h = m.tm_hour, h.m = m.tm_min, h.s = min(m.tm_sec, 59);
  // Nombre de jours depuis 1970 pour la date locale
  const int a = h.an - (h.mois <= 2), siecle = a / 400, an = a - siecle * 400;
  const int j = (153 * (h.mois + (h.mois > 2 ? -3 : 9)) + 2) / 5 + h.jour - 1;
  h.jourAbsolu = siecle * 146097 + an * 365 + an / 4 - an / 100 + j - 719468;
  return h;
}

// ---------- Météo ----------

Meteo lireMeteo() {
  Meteo m;
  if (!verrou) return m;
  xSemaphoreTake(verrou, portMAX_DELAY);
  m = meteo;
  xSemaphoreGive(verrou);
  return m;
}

static bool telecharger(const String &url, String &corps) {
  corps = "";
  esp_http_client_config_t c = {};
  c.url = url.c_str();
  c.timeout_ms = 10000;
  c.crt_bundle_attach = esp_crt_bundle_attach;  // le certificat du site est vérifié
  esp_http_client_handle_t h = esp_http_client_init(&c);
  if (!h) return false;
  bool ok = false;
  if (esp_http_client_open(h, 0) == ESP_OK) {
    esp_http_client_fetch_headers(h);
    if (esp_http_client_get_status_code(h) == 200) {
      char bloc[513];
      int n;
      while (corps.length() < 6000 && (n = esp_http_client_read(h, bloc, sizeof bloc - 1)) > 0) {
        bloc[n] = 0;
        corps += bloc;
      }
      ok = corps.length() > 0;
    }
  }
  esp_http_client_cleanup(h);
  return ok;
}

// Lit le nombre qui suit "cle": (ou "cle":[ ) à partir de la position donnée.
static bool nombre(const String &s, const char *cle, int depuis, float &v) {
  const String motif = String('"') + cle + "\":";
  int i = s.indexOf(motif, depuis);
  if (depuis < 0 || i < 0) return false;
  i += motif.length();
  if (s[i] == '[') ++i;
  if (s[i] != '-' && !isDigit(s[i])) return false;
  v = s.substring(i, i + 16).toFloat();
  return true;
}

static String encoder(const String &s) {
  String r;
  char b[4];
  for (uint8_t c : s) {
    if (isAlphaNumeric(c) || c == '-' || c == '.') r += char(c);
    else snprintf(b, sizeof b, "%%%02X", c), r += b;
  }
  return r;
}

static bool chercherVille(float &lat, float &lon, String &nom) {
  String s;
  if (!telecharger("https://geocoding-api.open-meteo.com/v1/search?count=1&language=fr&name=" + encoder(ville), s)) return false;
  if (!nombre(s, "latitude", 0, lat) || !nombre(s, "longitude", 0, lon)) return false;
  const int i = s.indexOf("\"name\":\"");
  nom = i < 0 ? ville : s.substring(i + 8, s.indexOf('"', i + 8));
  if (nom.indexOf('\\') >= 0) nom = ville;
  return true;
}

static bool lirePrevisions(float lat, float lon, const String &nom) {
  String s;
  const String url = "https://api.open-meteo.com/v1/forecast?current=temperature_2m,weather_code,is_day"
                     "&daily=temperature_2m_max,temperature_2m_min&forecast_days=1&timezone=auto&latitude=" +
                     String(lat, 2) + "&longitude=" + String(lon, 2);
  if (!telecharger(url, s)) return false;
  const int a = s.indexOf("\"current\":{"), b = s.indexOf("\"daily\":{");
  float t, code, jour, maxi, mini;
  if (!nombre(s, "temperature_2m", a, t) || !nombre(s, "weather_code", a, code) || !nombre(s, "is_day", a, jour) ||
      !nombre(s, "temperature_2m_max", b, maxi) || !nombre(s, "temperature_2m_min", b, mini)) return false;
  Meteo m;
  m.valide = true;
  m.temperature = t, m.code = code, m.jour = jour > 0;
  m.maxi = lroundf(maxi), m.mini = lroundf(mini);
  snprintf(m.ville, sizeof m.ville, "%s", nom.c_str());
  xSemaphoreTake(verrou, portMAX_DELAY);
  meteo = m;
  xSemaphoreGive(verrou);
  return true;
}

static void tacheMeteo(void *) {
  float lat = 0, lon = 0;
  String nom;
  bool trouvee = false;
  uint32_t dernierSucces = 0;
  while (true) {
    bool ok = false;
    if (wifiConnecte()) {
      if (!trouvee) trouvee = chercherVille(lat, lon, nom);
      ok = trouvee && lirePrevisions(lat, lon, nom);
    }
    if (ok) dernierSucces = millis();
    else if (millis() - dernierSucces > 3 * 3600000UL) {  // trop vieille : mieux vaut ne rien afficher
      xSemaphoreTake(verrou, portMAX_DELAY);
      meteo.valide = false;
      xSemaphoreGive(verrou);
    }
    vTaskDelay(pdMS_TO_TICKS(ok ? 20 * 60000 : wifiConnecte() ? 120000 : 5000));
  }
}

// ---------- WiFi et mise à jour par le réseau ----------

static void dessinMaj(Toile &g, const void *p) { dessinerAttente(g, "Mise à jour", "Ne me débranche pas !", *(const int *)p); }

void demarrerReseau(const Acces &a, const Config &c) {
  verrou = xSemaphoreCreateMutex();
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);  // heure de Paris, été et hiver
  tzset();
  motOta = a.motDePasseOta;
  ville = c.ville;
  voulu = a.ssid.length() > 0;
  if (!voulu) return;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("figurine");
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(true);  // la radio dort entre deux messages : allumée en continu, c'est elle qui chauffe le plus
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);  // s'il y a plusieurs bornes du même nom, prendre la plus forte
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    if (etaitConnecte) coupures = coupures + 1, reveillerRadio = true;
    etaitConnecte = false;
    raison = info.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) { etaitConnecte = true; }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
  WiFi.begin(a.ssid.c_str(), a.motDePasse.c_str());
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "fr.pool.ntp.org", "pool.ntp.org");
  if (ville.length()) xTaskCreatePinnedToCore(tacheMeteo, "meteo", 10240, nullptr, 1, nullptr, 1);
}

void gererReseau() {
  if (voulu) {  // la reconnexion automatique abandonne parfois : relancer au bout de 20 s
    const uint32_t t = millis();
    if (reveillerRadio && WiFi.status() == WL_CONNECTED) {
      reveillerRadio = false;
      WiFi.setSleep(false);  // la liaison a décroché : garder la radio éveillée jusqu'au prochain démarrage
    }
    if (WiFi.status() == WL_CONNECTED) perduA = t;
    else if (t - perduA > 20000) perduA = t, WiFi.reconnect();
  }
  if (!wifiConnecte() || motOta.length() < 8) return;
  if (!otaPret) {
    ArduinoOTA.setHostname("kirby-robot");
    ArduinoOTA.setPassword(motOta.c_str());
    ArduinoOTA.onProgress([](unsigned fait, unsigned total) {
      static int dernier = -1;
      const int p = total ? uint64_t(fait) * 100 / total : 0;
      if (p != dernier) afficher(dessinMaj, &p);
      dernier = p;
    });
    ArduinoOTA.begin();
    otaPret = true;
  }
  ArduinoOTA.handle();
}

void arreterReseau() {
  voulu = false;
  if (otaPret) ArduinoOTA.end();
  WiFi.disconnect(true);
}
