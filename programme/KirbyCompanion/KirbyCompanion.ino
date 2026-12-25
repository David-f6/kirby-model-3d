/**
 * PROJECT KIRBY - DESKTOP COMPANION
 * Carte : Waveshare ESP32-S3-Touch-AMOLED-1.75 (466x466, CO5300, CST9217, ES8311, QMI8658)
 *
 * IDE Arduino, noyau esp32 3.3.10, réglages du menu Outils :
 *   Carte ESP32S3 Dev Module | USB CDC On Boot : Enabled | USB Mode : Hardware CDC and JTAG
 *   Flash Size 16MB | Partition 16M Flash (3MB APP/9.9MB FATFS) | PSRAM : OPI PSRAM
 *
 * NE PAS utiliser les GPIO 19/20, ni TinyUSB, ni la veille profonde : c'est ce qui garde
 * l'USB utilisable pour reprogrammer la figurine sans appuyer sur BOOT.
 *
 * Où modifier quoi : comportement.cpp (humeurs), compagnon.cpp (écrans et gestes), scene.cpp (dessins),
 * jeux.cpp (jeux et repas), souffle.cpp (micro), spotify.cpp, sons.cpp (sons), maintenance.cpp (page de réglages), reseau.cpp (heure et météo).
 */
#include <Arduino.h>
#include <ESP_I2S.h>
#include <SensorQMI8658.hpp>
#include <TouchDrvCSTXXX.hpp>
#include <WiFi.h>
#include <Wire.h>

#include "affichage.h"
#include "compagnon.h"
#include "config.h"
#include "es8311.h"
#include "maintenance.h"
#include "micro.h"
#include "mouvement.h"
#include "reseau.h"
#include "scene.h"
#include "souffle.h"
#include "spotify.h"
#include "stockage.h"

static TouchDrvCST92xx tactile;
static SensorQMI8658 imu;
static I2SClass i2s;
static es8311_handle_t codec = nullptr;
static QueueHandle_t fileSons;
static Compagnon moi;
static Acces acces;
static DetecteurMouvement detecteur;
static bool ecranOk = false, tactileOk = false, audioOk = false, imuOk = false;
static bool microOk = false;
static DetecteurSouffle ecoute;         // seulement dans tacheAudio, sauf l'affichage des mesures
static volatile float souffle = 0;
static uint32_t touchers = 0;  // pour repérer des touchers parasites
static float imagesParSeconde = 0, calculMs = 0;
static float puce = 0, puceMax = 0;  // température dans la puce, en °C (plus élevée que celle de la carte)
static bool tropChaude = false, sansEconomies = false;

// Compte les plantages rapprochés ; survit à un redémarrage, pas à un débranchement.
RTC_NOINIT_ATTR static uint32_t marque, plantages;
constexpr uint32_t MARQUE = 0x4B524259;

// ---------- Audio ----------

static bool demarrerAudio() {
  pinMode(AMPLI, OUTPUT);
  digitalWrite(AMPLI, LOW);
  i2s.setPins(I2S_BCLK, I2S_WS, I2S_DOUT, I2S_DIN, I2S_MCLK);
  if (!i2s.begin(I2S_MODE_STD, FREQ_AUDIO, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH))
    return false;
  codec = es8311_create(0, ES8311_ADDRESS_0);
  const es8311_clock_config_t horloge = {
      .mclk_inverted = false,
      .sclk_inverted = false,
      .mclk_from_mclk_pin = true,
      .mclk_frequency = FREQ_AUDIO * 256,
      .sample_frequency = FREQ_AUDIO,
  };
  return codec && es8311_init(codec, &horloge, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) == ESP_OK &&
         es8311_voice_volume_set(codec, moi.config.volume, nullptr) == ESP_OK;
}

static void tacheAudio(void *) {
  static int16_t bloc[256 * 2], mono[256];
  Synthe synthe;
  int silence = 0, sourdine = 60;
  while (true) {
    Son s;
    // Avec le micro, la lecture donne le rythme (16 ms). Sans micro, on dort en attendant un son.
    const bool repos = !synthe.actif() && silence <= 0;
    if (xQueueReceive(fileSons, &s, repos && !microOk ? portMAX_DELAY : 0) == pdTRUE) {
      if (!synthe.actif() && silence <= 0) {  // l'ampli était coupé : il lui faut un instant, sinon il mange les sons courts
        digitalWrite(AMPLI, HIGH);
        memset(bloc, 0, sizeof bloc);
        for (int i = 0; i < 4; ++i) i2s.write((uint8_t *)bloc, sizeof bloc);  // 64 ms de silence
      }
      synthe.jouer(s);
      silence = 20;  // environ 0,3 s de zéros avant de couper l'ampli (pas de souffle)
    }
    if (synthe.actif() || silence > 0) {
      if (!synthe.actif()) --silence;
      for (int i = 0; i < 256; ++i) bloc[2 * i] = bloc[2 * i + 1] = synthe.echantillon();
      i2s.write((uint8_t *)bloc, sizeof bloc);
      if (silence <= 0) digitalWrite(AMPLI, LOW);
      sourdine = 25;  // ne pas s'écouter soi-même
    }
    if (!microOk) continue;
    if (i2s.readBytes((char *)bloc, sizeof bloc) != sizeof bloc) {
      vTaskDelay(1);
      continue;
    }
    for (int i = 0; i < 256; ++i) mono[i] = (bloc[2 * i] + bloc[2 * i + 1]) / 2;
    souffle = ecoute.maj(mono, 256, sourdine > 0);
    if (sourdine > 0) --sourdine;
  }
}

static void jouer(Son s) {
  if (audioOk && s != SON_AUCUN) xQueueOverwrite(fileSons, &s);
}

// ---------- Tactile et accéléromètre ----------

static bool demarrerTactile() {
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW);
  delay(20);
  digitalWrite(TP_RST, HIGH);
  delay(100);
  tactile.setPins(TP_RST, TP_INT);
  if (!tactile.begin(Wire, TP_ADRESSE, I2C_SDA, I2C_SCL)) return false;
  tactile.setMaxCoordinates(TAILLE, TAILLE);
  tactile.setMirrorXY(true, true);  // comme dans les exemples Waveshare
  return true;
}

static bool lireTactile(int &x, int &y) {
  int16_t xs[10] = {}, ys[10] = {};
  if (!tactileOk || !tactile.getPoint(xs, ys, 1)) return false;
  // Même rotation que l'image : rien à recalibrer.
  const int m = TAILLE - 1, px = constrain(xs[0], 0, m), py = constrain(ys[0], 0, m);
  switch (moi.config.rotation) {
    case 1:  x = py;     y = m - px; break;
    case 2:  x = m - px; y = m - py; break;
    case 3:  x = m - py; y = px;     break;
    default: x = px;     y = py;
  }
  return true;
}

static bool doigtPose() {
  int x, y;
  return lireTactile(x, y);
}

static bool demarrerImu() {
  if (!imu.begin(Wire, IMU_ADRESSE, I2C_SDA, I2C_SCL)) return false;
  imu.configAccelerometer(SensorQMI8658::ACC_RANGE_4G, SensorQMI8658::ACC_ODR_125Hz, SensorQMI8658::LPF_MODE_0);
  return imu.enableAccelerometer();
}

// ---------- Tests par le moniteur série ----------

static void diagnostic() {
  const auto ok = [](bool b) { return b ? "OK" : "ECHEC"; };
  float x = 0, y = 0, z = 0;
  if (imuOk) imu.getAccelerometer(x, y, z);
  Serial.println("\n--- Figurine v3 ---");
  Serial.printf("Ecran : %s\nPSRAM : %s\nTactile : %s\nAudio : %s\n", ok(ecranOk), ok(psramFound()), ok(tactileOk), ok(audioOk));
  Serial.printf("Micro : %s (volume %.0f), souffle regle : volume %d, graves %d %%\n", ok(microOk), ecoute.niveau,
                moi.config.souffleVolume * 16, moi.config.souffleGraves);
  Serial.printf("Accelerometre : %s (%.2f %.2f %.2f)\n", ok(imuOk), x, y, z);
  Serial.printf("WiFi : %s | Heure : %s | Meteo : %s\n", acces.ssid.isEmpty() ? "non regle" : wifiConnecte() ? "connecte" : "non connecte",
                lireHeure().valide ? "OK" : "-", lireMeteo().valide ? "OK" : "-");
  static const char *const PAGES[NB_PAGES] = {"visage", "horloge", "meteo", "minuteur", "message", "jeux", "nous", "spotify", "nuit"};
  static const char *const PHASES[] = {"eteint", "attend le WiFi", "compte a relier", "relie, rien en lecture", "relie, morceau recu"};
  static EtatSpotify spo;
  lireSpotify(spo);  // ni titre ni compte : seulement l'etat
  Serial.printf("Ecran affiche : %s (activite %d) | allumee depuis %lu min | cause du demarrage : %d\n", PAGES[moi.page], moi.jeux.act,
                (unsigned long)(millis() / 60000), esp_reset_reason());
  const EtatWifi w = etatWifi();
  Serial.printf("WiFi : signal %d dBm, canal %d, %lu coupures, derniere raison %d | touchers : %lu\n", w.signal, w.canal,
                (unsigned long)w.coupures, w.raison, (unsigned long)touchers);
  Serial.printf("Spotify : %s, %s, pochette %s %s\n", moi.config.spotify ? "active" : "desactive", PHASES[spo.phase],
                ok(spo.pochette), spo.message);
  Serial.printf("%.1f images/s, calcul %.1f ms/image, %lu bandes envoyees\n", imagesParSeconde, calculMs, (unsigned long)bandesEnvoyees());
  Serial.printf("Puce : %.1f C (maximum %.1f C)%s%s | processeur %lu MHz | WiFi %s\n", puce, puceMax,
                tropChaude ? ", refroidissement en cours" : "", sansEconomies ? ", economies coupees" : "",
                (unsigned long)getCpuFrequencyMhz(), WiFi.getSleep() ? "econome" : "toujours eveille");
  Serial.printf("RAM interne libre : %u Ko (minimum %u Ko)\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024,
                heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024);
  Serial.println("A-P : visages | s : sons | p : ecran suivant | j : jeu suivant | k : lancer | q : question | v : micro | c : regler le souffle | t : economies | m : reglages | d : diagnostic");
}

static void lireSerie(uint32_t t) {
  static int sonSuivant = 0;
  static uint32_t prochainSon = 0;
  const int c = Serial.available() ? Serial.read() : -1;
  if (c >= 'A' && c < 'A' + NB_IMAGES) {
    moi.changerPage(PAGE_VISAGE);
    moi.cerveau.reveiller(t);
    moi.cerveau.forcer(STATE_HAPPY, Image(c - 'A'), 5000, t);
  }
  if (c == 'd') diagnostic();
  if (c == 'p') moi.changerPage(Page((moi.page + 1) % NB_PAGES));
  if (c == 'j') {  // activité suivante du menu de jeux
    const int a = moi.page == PAGE_JEU ? (moi.jeux.act + 1) % NB_ACTIVITES : ACT_BULLES;
    moi.changerPage(PAGE_JEU);
    moi.jeux.ouvrir(Activite(a), t);
  }
  if (c == 'c') moi.reglerSouffle();
  if (c == 't') {  // comparer la temperature avec et sans les economies
    sansEconomies = !sansEconomies;
    puceMax = puce;
    WiFi.setSleep(!sansEconomies);
    Serial.println(sansEconomies ? "Economies coupees" : "Economies actives");
  }
  if (c == 'q') moi.changerPage(PAGE_VISAGE), moi.poserQuestion();
  static uint32_t finMesures = 0, prochaineMesure = 0;
  if (c == 'v') finMesures = t + 20000, prochaineMesure = t;  // souffler pour voir les valeurs
  if ((int32_t)(finMesures - t) > 0 && (int32_t)(t - prochaineMesure) >= 0) {
    prochaineMesure = t + 200;
    Serial.printf("micro : volume %.0f, fond %.0f, graves %.2f, souffle %.2f\n", ecoute.niveau, ecoute.bruit, ecoute.grave, (float)souffle);
  }
  if (c == 'k') moi.jeux.lancer();  // comme une secousse : boule et dés
  if (c == 'm') modeReglages(moi, acces, doigtPose);
  if (c == 's') sonSuivant = 1, prochainSon = t;
  if (sonSuivant && (int32_t)(t - prochainSon) >= 0) {
    jouer(Son(sonSuivant));
    prochainSon = t + 1800;
    if (++sonSuivant == NB_SONS) sonSuivant = 0;
  }
}

// ---------- Programme principal ----------

static void dessin(Toile &g, const void *p) { dessinerScene(g, *(const Compagnon *)p); }

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // ne jamais attendre un PC qui n'est pas branché
#else
#warning "Menu Outils : mettre USB CDC On Boot sur Enabled, sinon rien ne s'affiche dans le moniteur serie"
#endif

  if (marque != MARQUE) marque = MARQUE, plantages = 0;
  const esp_reset_reason_t cause = esp_reset_reason();
  const bool plante = cause == ESP_RST_PANIC || cause == ESP_RST_INT_WDT || cause == ESP_RST_TASK_WDT;
  plantages = plante ? plantages + 1 : 0;

  chargerTout(moi.config, moi.souvenirs, acces);
  Wire.begin(I2C_SDA, I2C_SCL);
  ecranOk = demarrerAffichage(moi.config.rotation);
  if (!ecranOk) Serial.println("Ecran : echec");
  tactileOk = demarrerTactile();

  if (plantages >= 3 && ecranOk) {  // plantage en boucle : on garde seulement de quoi remplacer le programme
    plantages = 0;
    modeReglages(moi, acces, doigtPose);
  }

  audioOk = demarrerAudio();
  microOk = audioOk && demarrerMicro();
  imuOk = demarrerImu();
  Wire.setClock(400000);  // après l'audio, qui se règle à 100 kHz
  fileSons = xQueueCreate(1, sizeof(Son));
  if (audioOk) xTaskCreatePinnedToCore(tacheAudio, "audio", 4096, nullptr, 3, nullptr, 0);
  demarrerReseau(acces, moi.config);
  if (moi.config.spotify && acces.ssid.length()) demarrerSpotify();

  moi.demarrer(millis(), esp_random());
  reglerLuminosite(moi.config.luminosite);
  jouer(moi.son);
  diagnostic();
}

void loop() {
  const uint32_t t = millis();

  Entree e;
  e.t = t;
  e.touche = lireTactile(e.x, e.y);
  static bool touchait = false;
  if (e.touche && !touchait) ++touchers;
  touchait = e.touche;
  float ax, ay, az;
  if (imuOk && imu.getAccelerometer(ax, ay, az)) e.mouvement = detecteur.maj(t, ax, ay, az);
  static Heure heure;
  static Meteo meteo;
  static uint32_t prochaineHeure = 0;
  if ((int32_t)(t - prochaineHeure) >= 0) {
    prochaineHeure = t + 200;
    heure = lireHeure();
    meteo = lireMeteo();
  }
  e.heure = heure;
  e.meteo = meteo;
  e.souffle = souffle;
  e.micro = microOk;
  e.volume = ecoute.niveau;
  e.graves = ecoute.grave;
  ecoute.partGraves = moi.config.souffleGraves / 100.0f;
  ecoute.mini = moi.config.souffleVolume > 1 ? moi.config.souffleVolume * 16 : 0;
  static EtatSpotify spotify;
  lireSpotify(spotify);
  e.spotify = &spotify;

  moi.maj(e);
  jouer(moi.son);
  commanderSpotify(moi.commande);
  if (moi.maintenance) modeReglages(moi, acces, doigtPose);

  // Température : au-delà de PUCE_CHAUDE, moins d'images et moins de lumière jusqu'à ce qu'elle refroidisse
  static uint32_t prochaineMesurePuce = 0;
  if ((int32_t)(t - prochaineMesurePuce) >= 0) {
    prochaineMesurePuce = t + 2000;
    const float c = temperatureRead();
    if (!isnan(c)) puce = puce ? puce + .3f * (c - puce) : c, puceMax = max(puceMax, puce);
    if (puce >= PUCE_CHAUDE) tropChaude = true;
    if (puce <= PUCE_REFROIDIE) tropChaude = false;
  }

  // Économies : pleine vitesse quand on joue avec elle, plus lente et moins lumineuse sinon
  static uint32_t dernierToucher = 0;
  if (e.touche) dernierToucher = t;
  const uint32_t seule = t - dernierToucher;  // temps depuis le dernier contact
  const bool endormie = moi.page == PAGE_VISAGE && moi.cerveau.etat == STATE_SLEEP;
  const bool joue = seule < DELAI_CALME || moi.page == PAGE_JEU;
  uint32_t periode = joue ? PERIODE_IMAGE : endormie ? PERIODE_REPOS : PERIODE_CALME, mhz = joue ? MHZ_JEU : MHZ_CALME;
  int lum = moi.luminosite;
  if (!joue && !moi.alarme && seule > DELAI_TAMISE) lum = max(lum * LUMINOSITE_REPOS / 100, min(lum, 8));
  if (tropChaude) periode = PERIODE_REPOS, mhz = MHZ_CALME, lum = min(lum, LUMINOSITE_CHAUDE);
  if (sansEconomies) periode = PERIODE_IMAGE, mhz = MHZ_JEU, lum = moi.luminosite;
  if (getCpuFrequencyMhz() != mhz) setCpuFrequencyMhz(mhz);
  static int luminosite = -1;
  if (lum != luminosite) reglerLuminosite(luminosite = lum);
  if (moi.volumeChange && audioOk) {
    Wire.setClock(100000);
    es8311_voice_volume_set(codec, moi.config.volume, nullptr);
    Wire.setClock(400000);
  }

  // Écritures en flash groupées pour ne pas l'user
  static uint32_t configA = 0, souvenirsA = 0, calinsEcrits = moi.souvenirs.calins;
  if (moi.sauverConfig) configA = t + 3000;
  if (configA && (int32_t)(t - configA) >= 0) enregistrerConfig(moi.config), configA = 0;
  if (moi.sauverSouvenirs || (moi.souvenirs.calins != calinsEcrits && t - souvenirsA > 600000)) {
    enregistrerSouvenirs(moi.souvenirs);
    calinsEcrits = moi.souvenirs.calins;
    souvenirsA = t;
  }

  // Après un changement de WiFi, dire si ça marche
  if (acces.aVerifier && (wifiConnecte() || t > 30000)) {
    if (wifiConnecte()) moi.annoncer("WiFi connecté !", 5000, SON_GAGNE, IMG_ECLAT);
    else moi.annoncer("Je n'arrive pas à rejoindre le WiFi. Vérifie le mot de passe.", 12000, SON_RATE, IMG_INQUIET);
    jouer(moi.son);
    acces.aVerifier = false;
    enregistrerAcces(acces);
  }

  static uint32_t images = 0, depuis = 0, derniereImage = 0;
  if (ecranOk && t - derniereImage >= periode) {
    derniereImage = t;
    const uint32_t debut = micros();
    afficher(dessin, &moi);
    calculMs += .05f * ((micros() - debut) / 1000.0f - calculMs);
    ++images;
  }

  lireSerie(t);
  gererReseau();
  gererSpotify(moi.page == PAGE_SPOTIFY);

  static bool valide = false;
  if (!valide && t > 15000) {
    validerProgramme();
    plantages = 0;
    valide = true;
  }

  if (t - depuis >= 5000) {
    imagesParSeconde = images * 1000.0f / (t - depuis);
    images = 0;
    depuis = t;
  }
  const uint32_t duree = millis() - t;
  delay(duree < PERIODE_IMAGE ? PERIODE_IMAGE - duree : 1);
}
