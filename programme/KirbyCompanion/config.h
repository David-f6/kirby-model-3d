// Broches et constantes. Source des broches : schéma et docs/HARDWARE_REFERENCE.md du
// dépôt officiel https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75
#pragma once
#include <stdint.h>

// --- Écran CO5300 (QSPI) ---
constexpr int LCD_CS = 12, LCD_SCLK = 38, LCD_RST = 39;
constexpr int LCD_D0 = 4, LCD_D1 = 5, LCD_D2 = 6, LCD_D3 = 7;
constexpr int LCD_DECALAGE_X = 6;  // la dalle 466 px commence à la colonne 6 du contrôleur
constexpr int TAILLE = 466;

// --- Bus I2C partagé (tactile 0x5A, codec audio 0x18, accéléromètre 0x6B) ---
constexpr int I2C_SDA = 15, I2C_SCL = 14;
constexpr int TP_INT = 11, TP_RST = 40;
constexpr uint8_t TP_ADRESSE = 0x5A, IMU_ADRESSE = 0x6B;

// --- Audio ES8311 (I2S) + ampli ---
constexpr int I2S_MCLK = 42, I2S_BCLK = 9, I2S_WS = 45, I2S_DOUT = 8, I2S_DIN = 10;
constexpr int AMPLI = 46;
constexpr int FREQ_AUDIO = 16000;

// --- Micro ES7210 : à ajuster avec la commande « v » du moniteur série ---
constexpr uint8_t MICRO_ADRESSE = 0x40;
constexpr float SOUFFLE_MINI = 1200;   // volume minimal d'un souffle
constexpr float SOUFFLE_GRAVE = .28f;  // part minimale de sons graves (la voix en a moins)

// --- Comportement (millisecondes) ---
constexpr uint32_t PERIODE_IMAGE = 20;         // 50 images/s au maximum, quand on joue avec elle
constexpr uint32_t PERIODE_CALME = 50;         // environ 16 images/s quand personne ne la touche : elle chauffe moins
constexpr uint32_t PERIODE_REPOS = 100;        // 10 images/s endormie, ou trop chaude
constexpr uint32_t DELAI_CALME = 3000;         // sans doigt depuis ce temps : cadence calme
constexpr uint32_t DELAI_TAMISE = 30000;       // puis l'écran baisse à LUMINOSITE_REPOS % du réglage
constexpr int LUMINOSITE_REPOS = 65;
constexpr uint32_t MHZ_JEU = 240, MHZ_CALME = 160;
constexpr float PUCE_CHAUDE = 70, PUCE_REFROIDIE = 62;  // °C dans la puce (la coque en PLA ramollit vers 55 à 60 °C)
constexpr int LUMINOSITE_CHAUDE = 90;          // luminosité maximale tant qu'elle est trop chaude
constexpr uint32_t DUREE_CONTENT = 2500, DUREE_BOOP = 1000, DUREE_COLERE = 3000, DUREE_ETOURDI = 3500;
constexpr uint32_t DELAI_ENNUI = 70000;        // prend un air inquiet
constexpr uint32_t DELAI_SOMMEIL = 120000;     // bâille puis s'endort après 2 min sans contact
constexpr uint32_t DUREE_BAILLEMENT = 2000;
constexpr uint32_t APPUI_REACTION = 110;       // temps pour distinguer une tape d'un glissement
constexpr uint32_t APPUI_JOUES = 1000;         // doigt immobile : joues gonflées
constexpr uint32_t CARESSE_DODO = 9000;        // une longue caresse l'endort
constexpr uint32_t APPUI_ANNEAU = 3000;        // l'anneau de progression apparaît
constexpr uint32_t APPUI_MAINTENANCE = 8000;   // doigt immobile : page de réglages
constexpr uint32_t DUREE_MAINTENANCE = 600000; // retour automatique après 10 min
constexpr uint32_t RETOUR_VISAGE = 45000;      // les autres écrans reviennent au visage
constexpr uint32_t DELAI_QUESTION = 1500000;   // une petite question toutes les 25 à 50 min
constexpr uint32_t PERIODE_FAIM = 200000;      // perd 1 % de satiété : faim après 5 h environ
constexpr uint32_t DELAI_MOT_DOUX = 5400000;   // un message spontané toutes les 1 h 30 environ
