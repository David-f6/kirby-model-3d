/**
 * PROJECT KIRBY - DESKTOP COMPANION
 * Carte : Waveshare ESP32-S3-Touch-AMOLED-1.75 (466x466, CO5300, CST9217, ES8311)
 *
 * IDE Arduino, noyau esp32 3.3.10, réglages du menu Outils :
 *   Carte ESP32S3 Dev Module | USB CDC On Boot : Enabled | USB Mode : Hardware CDC and JTAG
 *   Flash Size 16MB | Partition 16M Flash (3MB APP/9.9MB FATFS) | PSRAM : OPI PSRAM
 *
 * NE PAS utiliser les GPIO 19/20, ni TinyUSB, ni la veille profonde : c'est ce qui garde
 * l'USB utilisable pour reprogrammer la figurine sans appuyer sur BOOT.
 */
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <ESP_I2S.h>
#include <TouchDrvCSTXXX.hpp>
#include <Wire.h>

#include "comportement.h"
#include "config.h"
#include "es8311.h"
#include "maintenance.h"
#include "reglages.h"
#include "visage.h"

static Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
static Arduino_CO5300 *ecran = new Arduino_CO5300(bus, LCD_RST, 0, TAILLE, TAILLE, LCD_DECALAGE_X, 0, 0, 0);
// Tout est dessiné dans cette image en PSRAM, puis envoyé d'un coup : pas de scintillement.
static Arduino_Canvas *image = new Arduino_Canvas(TAILLE, TAILLE, ecran);
static Arduino_GFX *toile = image;

static TouchDrvCST92xx tactile;
static I2SClass i2s;
static QueueHandle_t fileSons;
static Reglages reglages;
static Comportement cerveau;
static bool tactileOk = false, audioOk = false;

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
  es8311_handle_t codec = es8311_create(0, ES8311_ADDRESS_0);
  const es8311_clock_config_t horloge = {
      .mclk_inverted = false,
      .sclk_inverted = false,
      .mclk_from_mclk_pin = true,
      .mclk_frequency = FREQ_AUDIO * 256,
      .sample_frequency = FREQ_AUDIO,
  };
  return codec && es8311_init(codec, &horloge, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) == ESP_OK &&
         es8311_voice_volume_set(codec, reglages.volume, nullptr) == ESP_OK;
}

static void tacheAudio(void *) {
  static int16_t bloc[256 * 2];
  Synthe synthe;
  int silence = 0;
  while (true) {
    Son s;
    // Au repos on attend un son ; sinon on regarde sans attendre si un autre le remplace.
    if (xQueueReceive(fileSons, &s, synthe.actif() || silence > 0 ? 0 : portMAX_DELAY) == pdTRUE) {
      synthe.jouer(s);
      digitalWrite(AMPLI, HIGH);
      silence = 20;  // environ 0,3 s de zéros avant de couper l'ampli (pas de souffle)
    }
    if (!synthe.actif()) --silence;
    for (int i = 0; i < 256; ++i) bloc[2 * i] = bloc[2 * i + 1] = synthe.echantillon();
    i2s.write((uint8_t *)bloc, sizeof bloc);
    if (silence <= 0) digitalWrite(AMPLI, LOW);
  }
}

static void jouer(Son s) {
  if (audioOk && s != SON_AUCUN) xQueueOverwrite(fileSons, &s);
}

// ---------- Tactile ----------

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
  // Même rotation que l'image : plus rien à recalibrer à la main.
  const int m = TAILLE - 1, px = constrain(xs[0], 0, m), py = constrain(ys[0], 0, m);
  switch (reglages.rotation) {
    case 1:  x = py;     y = m - px; break;
    case 2:  x = m - px; y = m - py; break;
    case 3:  x = m - py; y = px;     break;
    default: x = px;     y = py;
  }
  return true;
}

// ---------- Tests par le moniteur série ----------

static void diagnostic() {
  Serial.println("\n--- Figurine ---");
  Serial.printf("PSRAM : %u Ko libres %s\n", ESP.getFreePsram() / 1024, psramFound() ? "OK" : "ABSENTE");
  Serial.printf("Tactile : %s\nAudio : %s\n", tactileOk ? "OK" : "ECHEC", audioOk ? "OK" : "ECHEC");
  Serial.println("A-P (majuscules) : les 16 visages | s : tous les sons | m : maintenance | d : diagnostic");
}

static void lireSerie(uint32_t t) {
  static int sonSuivant = 0;
  static uint32_t prochainSon = 0;
  const int c = Serial.available() ? Serial.read() : -1;
  if (c >= 'A' && c < 'A' + NB_IMAGES) cerveau.forcer(STATE_HAPPY, Image(c - 'A'), 5000, t);
  if (c == 'd') diagnostic();
  if (c == 'm') modeMaintenance(reglages, toile);
  if (c == 's') sonSuivant = 1, prochainSon = t;
  if (sonSuivant && (int32_t)(t - prochainSon) >= 0) {
    jouer(Son(sonSuivant));
    prochainSon = t + 1800;
    if (++sonSuivant == NB_SONS) sonSuivant = 0;
  }
}

// ---------- Programme principal ----------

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

  reglages.charger();
  Wire.begin(I2C_SDA, I2C_SCL);

  if (!image->begin()) {
    Serial.println("Image en PSRAM impossible : dessin direct (verifier le reglage OPI PSRAM).");
    toile = ecran;
  }
  toile->setRotation(reglages.rotation);
  ecran->setBrightness(LUMINOSITE);

  if (plantages >= 3) {  // le programme plante en boucle : on garde seulement de quoi le remplacer
    plantages = 0;
    modeMaintenance(reglages, toile);
  }

  tactileOk = demarrerTactile();
  audioOk = demarrerAudio();
  fileSons = xQueueCreate(1, sizeof(Son));
  if (audioOk) xTaskCreatePinnedToCore(tacheAudio, "audio", 4096, nullptr, 3, nullptr, 0);
  demarrerWifi(reglages, toile);

  cerveau.demarrer(millis(), esp_random());
  jouer(cerveau.son);
  diagnostic();
}

void loop() {
  const uint32_t t = millis();

  int x = 0, y = 0;
  const bool touche = lireTactile(x, y);
  cerveau.maj(t, touche, x, y);
  jouer(cerveau.son);
  if (cerveau.maintenance) modeMaintenance(reglages, toile);

  static uint8_t luminosite = LUMINOSITE;
  const uint8_t voulue = cerveau.etat == STATE_SLEEP ? LUMINOSITE_SOMMEIL : LUMINOSITE;
  if (voulue != luminosite) ecran->setBrightness(luminosite = voulue);

  dessinerVisage(toile, cerveau.etat, cerveau.image, t, cerveau.progression);
  toile->flush();

  lireSerie(t);
  gererWifi();

  static bool valide = false;
  if (!valide && t > 15000) {
    validerProgramme();
    plantages = 0;
    valide = true;
  }

  static uint32_t images = 0, depuis = 0;
  ++images;
  if (t - depuis >= 10000) {
    Serial.printf("%.1f images/s\n", images * 1000.0f / (t - depuis));
    images = 0;
    depuis = t;
  }
  delay(2);
}
