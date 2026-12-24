# Programme de la figurine

## Installer la première fois (carte nue, avant montage)

**Sans IDE** : dans Chrome ou Edge, ouvre https://espressif.github.io/esptool-js/, connecte la carte,
puis écris `premiere-installation.bin` à l'adresse `0x0`. Cela efface tout le contenu de la carte, y compris la démo d'usine.

**Avec l'IDE Arduino** : dans Fichier > Préférences, choisis ce dossier comme emplacement du carnet de croquis
(il contient `libraries/`, les versions fournies par Waveshare). Installe le noyau `esp32` d'Espressif en **3.3.10**, ouvre
`KirbyCompanion/KirbyCompanion.ino`, puis règle le menu Outils :

| Réglage | Valeur |
| --- | --- |
| Carte | ESP32S3 Dev Module |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| Flash Size | 16MB |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| PSRAM | OPI PSRAM |

Si la carte n'est pas détectée : maintiens BOOT, branche l'USB, puis relâche BOOT.

## Utilisation

| Geste | Réaction |
| --- | --- |
| Rien | Sourire, avec une courte mimique de temps en temps (petit o, joyeux, clin d'œil, malin) |
| Toucher le centre | Choc |
| Toucher le bord | Au hasard : rire, joyeux, clin d'œil, éclat de rire, fou |
| Caresser | Rire et ronronnement |
| Doigt immobile 1 seconde | Joues gonflées |
| 5 tapes rapides | Fâché, puis grimace à chaque nouvelle tape |
| 5 tapes rapides de plus | Étourdi |
| 70 secondes sans contact | Inquiet |
| 2 minutes sans contact | Bâille puis s'endort, écran assombri |
| Doigt immobile 8 secondes | Mode maintenance |

Pour changer les visages : remplace `outils/planche.png` (même grille de 4 x 4), lance `python outils/convertir_planche.py`,
puis recompile. Les associations sont dans `KirbyCompanion/comportement.cpp`.

## Reprogrammer une fois la figurine fermée

1. **USB** : par la rallonge arrière. L'ordinateur redémarre la puce lui-même, BOOT n'est normalement pas nécessaire.
2. **Mode maintenance** : garde le doigt immobile 8 s. L'écran affiche un réseau WiFi et son mot de passe. Connecte ton
   téléphone, ouvre `http://192.168.4.1` et envoie `mise-a-jour.bin`. Pour ton propre fichier : Croquis > Exporter les binaires
   compilés, puis prends `KirbyCompanion.ino.bin` (pas `merged`). La même page règle l'orientation, le volume et le WiFi.
3. **WiFi de la maison** : saisis le WiFi et un mot de passe de mise à jour (8 caractères minimum) sur cette page.
   La figurine apparaît ensuite dans les ports réseau de l'IDE sous le nom `kirby-robot`.

Si un programme reçu par WiFi plante dans ses 15 premières secondes, la carte doit reprendre l'ancien. Après trois plantages
de suite, elle doit ouvrir le mode maintenance. Un programme qui démarre mais supprime ce mode ne laisse que l'USB.

## Tests à faire AVANT de fermer la figurine

Moniteur série à 115200 bauds. Commandes : `A` à `P` (majuscules) pour les 16 visages, `s` tous les sons, `m` maintenance, `d` diagnostic.

- [ ] Le diagnostic affiche OK pour la PSRAM, le tactile et l'audio.
- [ ] **Programmer deux fois de suite à travers la rallonge USB-C, sans toucher BOOT.** Certaines rallonges ne transportent que
      l'alimentation : dans ce cas l'ordinateur ne voit pas la carte, et il faut changer de rallonge.
- [ ] **Débrancher, attendre 10 s, rebrancher : elle démarre sans appuyer sur PWR.** Sinon, il faut garder un accès à ce bouton.
- [ ] Carte tenue comme dans la figurine : le visage est droit. Sinon, change l'orientation dans la page de maintenance.
- [ ] Le visage suit le doigt : choc au centre, rires sur les bords. Vérifie de nouveau après un changement d'orientation.
- [ ] Doigt immobile 8 s : la maintenance s'ouvre. Envoie `mise-a-jour.bin` par la page, jusqu'au redémarrage.
- [ ] Les sons sortent sans grésiller. Sinon, baisse le volume.
- [ ] Une heure de marche : la carte reste tiède. Refais ce test dans la coque, avant de coller quoi que ce soit.

## État des vérifications

- Compilé pour cette carte (noyau esp32 3.3.10) : oui.
- Logique des gestes, sons et dessins : testés sur PC.
- Démarrage dans un émulateur ESP32-S3 : oui, avec une variante sans écran. Écran, tactile, audio et WiFi n'y sont pas simulés.
- Sur la vraie carte : programme installé, PSRAM, tactile et audio OK au diagnostic, environ 13 images/s.
  La liste de tests ci-dessus reste à faire avant de fermer la figurine.

Pilote `es8311` : Espressif, licence Apache 2.0, repris du dépôt Waveshare.
