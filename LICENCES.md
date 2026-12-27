# Licences et droits

## Code tiers

| Élément | Auteur | Licence | Texte |
| --- | --- | --- | --- |
| `programme/KirbyCompanion/es8311*` | Espressif Systems, repris du dépôt [Waveshare](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75) | Apache 2.0 | [Apache-2.0.txt](licences/Apache-2.0.txt) |
| Réglages du micro dans `programme/KirbyCompanion/micro.cpp` | Espressif Systems, repris du pilote `es7210` d'[esp-bsp](https://github.com/espressif/esp-bsp) | Apache 2.0 | [Apache-2.0.txt](licences/Apache-2.0.txt) |
| `programme/libraries/GFX_Library_for_Arduino` 1.6.4 | Adafruit Industries, moononournation | BSD | [license.txt](programme/libraries/GFX_Library_for_Arduino/license.txt) |
| `programme/libraries/SensorLib` 0.3.1 | Lewis He | MIT | [LICENSE](programme/libraries/SensorLib/LICENSE) |
| `programme/outils/Fredoka.ttf`, et `polices.h` qui en est tiré | Projet Fredoka | SIL OFL 1.1 | [OFL.txt](programme/outils/OFL.txt) |

Les données météo viennent d'[Open-Meteo](https://open-meteo.com/) (CC BY 4.0).

Certains fichiers de ces bibliothèques ont leur propre licence, indiquée dans leur en-tête : par exemple BSD 3 clauses pour
les pilotes Bosch de SensorLib, ou SIL OFL 1.1 et GPL pour la police Unifont de GFX. Le programme n'utilise pas Unifont.

## Personnage

Kirby appartient à Nintendo et HAL Laboratory. Ce projet est personnel et sans lien avec eux.
Les modèles de `impression-3d/`, les images de `docs/images/`, les visages (`planche.png`, `images.h`) et les fichiers `.bin`
qui les contiennent s'inspirent de ce personnage : aucune licence n'est accordée dessus, et tout usage commercial est exclu.

Le reste du code n'a pas encore de licence.
