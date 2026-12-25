#include "affichage.h"
#include "config.h"
#include <Arduino.h>
#include <Arduino_GFX_Library.h>

static Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
static Arduino_CO5300 *ecran = new Arduino_CO5300(bus, LCD_RST, 0, TAILLE, TAILLE, LCD_DECALAGE_X, 0, 0, 0);

constexpr int HAUTEUR = 16, NB_BANDES = (TAILLE + HAUTEUR - 1) / HAUTEUR, NB_TAMPONS = 4;

struct Ordre {
  uint16_t *points;  // nullptr : changer la luminosité (dans y)
  int16_t y, h;
};
static QueueHandle_t aEnvoyer, libres;
static uint32_t empreintes[NB_BANDES];
static uint8_t rotation = 0;
static uint16_t *complet = nullptr;  // image entière en PSRAM, seulement pour les quarts de tour
static volatile uint32_t envoyees = 0;

// Seule cette tâche parle à l'écran, donc aucun conflit sur le bus.
static void tacheEnvoi(void *) {
  Ordre o;
  uint32_t pause = millis();
  while (true) {
    // L'envoi attend l'écran en occupant le coeur 0 : si l'image change sans arrêt, la file ne se vide jamais.
    // Sans cette pause, le système croit la carte bloquée au bout de 5 s et la redémarre.
    if (millis() - pause >= 20) {
      vTaskDelay(1);
      pause = millis();
    }
    xQueueReceive(aEnvoyer, &o, portMAX_DELAY);
    if (!o.points) {
      ecran->setBrightness(o.y);
      continue;
    }
    ecran->draw16bitRGBBitmap(0, o.y, o.points, TAILLE, o.h);
    envoyees = envoyees + 1;
    xQueueSend(libres, &o.points, portMAX_DELAY);
  }
}

bool demarrerAffichage(uint8_t r) {
  rotation = r & 3;
  if (!ecran->begin()) return false;
  ecran->fillScreen(0);
  aEnvoyer = xQueueCreate(NB_TAMPONS + 4, sizeof(Ordre));
  libres = xQueueCreate(NB_TAMPONS, sizeof(uint16_t *));
  int n = 0;
  for (; n < NB_TAMPONS; ++n) {
    uint16_t *t = (uint16_t *)heap_caps_aligned_alloc(16, TAILLE * HAUTEUR * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!t) break;
    xQueueSend(libres, &t, 0);
  }
  if (n < 2) return false;
  if (rotation & 1) {
    complet = (uint16_t *)heap_caps_malloc(TAILLE * TAILLE * 2, MALLOC_CAP_SPIRAM);
    if (!complet) rotation = 0;
  }
  for (uint32_t &e : empreintes) e = 0;
  return xTaskCreatePinnedToCore(tacheEnvoi, "ecran", 4096, nullptr, 2, nullptr, 0) == pdPASS;
}

void reglerLuminosite(uint8_t v) {
  const Ordre o = {nullptr, v, 0};
  xQueueSend(aEnvoyer, &o, portMAX_DELAY);
}

uint32_t bandesEnvoyees() { return envoyees; }

static void envoyerSiChange(uint16_t *p, int bande, int y, int h) {
  uint32_t e = 2166136261u;
  const uint32_t *q = (const uint32_t *)p;
  for (int n = TAILLE * h / 2; n; --n) e = (e ^ *q++) * 16777619u, e ^= e >> 15;
  if (e == empreintes[bande]) {
    xQueueSend(libres, &p, 0);
    return;
  }
  empreintes[bande] = e;
  const Ordre o = {p, int16_t(y), int16_t(h)};
  xQueueSend(aEnvoyer, &o, portMAX_DELAY);
}

void afficher(Dessin dessin, const void *donnees) {
  constexpr int M = TAILLE - 1;
  for (int b = 0; b < NB_BANDES; ++b) {
    const int y = b * HAUTEUR, h = min(HAUTEUR, TAILLE - y);
    uint16_t *p;
    xQueueReceive(libres, &p, portMAX_DELAY);
    Toile toile(p, TAILLE);
    toile.bande(y, h);
    dessin(toile, donnees);
    if (rotation == 0) {
      envoyerSiChange(p, b, y, h);
    } else if (rotation == 2) {
      for (int i = 0, j = TAILLE * h - 1; i < j; ++i, --j) std::swap(p[i], p[j]);
      envoyerSiChange(p, b, TAILLE - y - h, h);
    } else {
      for (int j = 0; j < h; ++j)
        for (int x = 0; x < TAILLE; ++x) {
          const int px = rotation == 1 ? M - (y + j) : y + j, py = rotation == 1 ? x : M - x;
          complet[py * TAILLE + px] = p[j * TAILLE + x];
        }
      xQueueSend(libres, &p, 0);
    }
  }
  if (!(rotation & 1)) return;
  for (int b = 0; b < NB_BANDES; ++b) {
    const int y = b * HAUTEUR, h = min(HAUTEUR, TAILLE - y);
    uint16_t *p;
    xQueueReceive(libres, &p, portMAX_DELAY);
    memcpy(p, complet + y * TAILLE, TAILLE * h * 2);
    envoyerSiChange(p, b, y, h);
  }
}
