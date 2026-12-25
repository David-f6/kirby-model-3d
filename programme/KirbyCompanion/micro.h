// Micro ES7210 de la carte : seulement mis en route ici, l'écoute est dans tacheAudio().
#pragma once
bool demarrerMicro();  // après i2s.begin(), avec le bus I2C à 100 kHz
