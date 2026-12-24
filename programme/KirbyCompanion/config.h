// Broches et réglages. Source des broches : schéma et docs/HARDWARE_REFERENCE.md du
// dépôt officiel https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75
#pragma once
#include <stdint.h>

// --- Écran CO5300 (QSPI) ---
constexpr int LCD_CS = 12, LCD_SCLK = 38, LCD_RST = 39;
constexpr int LCD_D0 = 4, LCD_D1 = 5, LCD_D2 = 6, LCD_D3 = 7;
constexpr int LCD_DECALAGE_X = 6;  // la dalle 466 px commence à la colonne 6 du contrôleur
constexpr int TAILLE = 466;

// --- Bus I2C partagé (tactile 0x5A, codec audio 0x18) ---
constexpr int I2C_SDA = 15, I2C_SCL = 14;
constexpr int TP_INT = 11, TP_RST = 40;
constexpr uint8_t TP_ADRESSE = 0x5A;

// --- Audio ES8311 (I2S) + ampli ---
constexpr int I2S_MCLK = 42, I2S_BCLK = 9, I2S_WS = 45, I2S_DOUT = 8, I2S_DIN = 10;
constexpr int AMPLI = 46;
constexpr int FREQ_AUDIO = 16000;

// --- Comportement (millisecondes) ---
constexpr uint32_t DUREE_CONTENT = 2500, DUREE_BOOP = 1000, DUREE_COLERE = 3000, DUREE_ETOURDI = 3500;
constexpr uint32_t DELAI_ENNUI = 70000;        // prend un air inquiet
constexpr uint32_t DELAI_SOMMEIL = 120000;     // bâille puis s'endort après 2 min sans contact
constexpr uint32_t DUREE_BAILLEMENT = 2000;
constexpr uint32_t APPUI_JOUES = 1000;         // doigt immobile : joues gonflées
constexpr uint32_t APPUI_ANNEAU = 3000;        // l'anneau de progression apparaît
constexpr uint32_t APPUI_MAINTENANCE = 8000;   // doigt immobile : mode maintenance
constexpr uint32_t DUREE_MAINTENANCE = 300000; // retour automatique après 5 min

constexpr uint8_t LUMINOSITE = 170, LUMINOSITE_SOMMEIL = 25;
constexpr int VOLUME_DEFAUT = 70;  // 0 à 100
