# Figurine à écran rond

Compagnon de bureau imprimé en 3D : une figurine de 80 mm dont le visage est un écran AMOLED rond et tactile,
piloté par un ESP32-S3. Elle change d'expression et émet des sons quand on la touche, puis s'endort quand on l'oublie.

![Vue éclatée de la figurine](docs/images/00-vue-eclatee.png)

## Contenu du dépôt

| Dossier | Contenu |
| --- | --- |
| [`programme/`](programme/LISEZMOI.md) | Code Arduino, bibliothèques, fichiers `.bin` prêts à installer |
| [`impression-3d/`](impression-3d/) | Les 5 pièces en STL et le projet 3MF, version 80 mm |
| [`docs/montage.md`](docs/montage.md) | Mode d'emploi illustré du montage, en 8 étapes |
| [`LICENCES.md`](LICENCES.md) | Licences du code tiers et précautions avant publication |

## Matériel

- Carte [Waveshare ESP32-S3-Touch-AMOLED-1.75](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75)
  (écran 466 × 466, tactile, codec audio ES8311)
- Haut-parleur de 30 × 20 × 6 mm, fiche MX1.25 à 2 broches
- Rallonge USB-C à prise coudée, avec transfert de données
- Vis : 3 M2×5, 3 M2,5×8, 4 M2,5×10
- Un collier de serrage de 2,5 mm de large, de la colle

## Impression

Environ 82 g de PLA, plus les supports.

| Pièce | Couleur | Remplissage | Supports |
| --- | --- | --- | --- |
| `body.stl` (corps) | Rose | 12 % | Oui |
| `lid.stl` (capot arrière) | Rose | 15 % | Oui |
| `bracket.stl` (bride) | Au choix, elle est cachée | 40 % | Non |
| `foot_right.stl`, `foot_left.stl` (pieds) | Rouge | 15 % | Oui |

Couches de 0,2 mm et 3 parois pour toutes les pièces.

## Installer le programme

Le plus rapide : ouvrir [esptool-js](https://espressif.github.io/esptool-js/) dans Chrome ou Edge, puis écrire
`programme/premiere-installation.bin` à l'adresse `0x0`. Cela efface tout le contenu de la carte.

Pour compiler avec l'IDE Arduino (noyau `esp32` 3.3.10), les réglages et la liste des gestes sont dans le
[LISEZMOI du programme](programme/LISEZMOI.md).

## Choix techniques

- **Affichage :** chaque image est composée en PSRAM puis envoyée d'un bloc à l'écran, ce qui évite le scintillement.
- **Visages :** les 16 expressions sont converties en RGB565 et compressées par plages (RLE) dans la mémoire flash.
- **Son :** les sons sont synthétisés en direct, dans une tâche FreeRTOS placée sur l'autre cœur que l'affichage.
- **Comportement :** la logique des gestes et des humeurs est isolée dans `comportement.cpp`, sans dépendance au matériel.
- **Mises à jour figurine fermée :** par USB, par une page web locale ou par WiFi (OTA). Après trois plantages de suite,
  la carte ouvre d'elle-même le mode maintenance.
- **Identifiants :** le WiFi se saisit sur la page de maintenance. Aucun mot de passe n'est écrit dans le code.

## État au 24 décembre 2026

- Le programme tourne sur la vraie carte, à environ 13 images par seconde.
- Une nouvelle version, plus fluide et plus complète, est en cours d'écriture.
- Le montage a été vérifié sur le modèle 3D, pas encore sur des pièces imprimées.
