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

Glisse le doigt à gauche ou à droite pour changer d'écran : visage, horloge, météo, minuteur, messages, jeu, nous.

| Geste sur le visage | Réaction |
| --- | --- |
| Toucher le centre / le bord | Choc / un rire au hasard |
| Caresser | Rire et ronronnement |
| 5 tapes rapides, puis 5 de plus | Fâché, puis étourdi |
| Glisser vers le haut ou le bas | Volume (luminosité sur l'horloge) |
| Secouer, soulever, retourner | Étourdi, surpris, grimace |
| 2 minutes sans contact | Bâille puis s'endort en affichant l'heure |
| Doigt immobile 8 secondes | Réglages |

- **Minuteur** : une tape lance ou arrête, glisser vers le haut ou le bas change la durée. La pause s'enchaîne toute seule.
- **Jeu « Pluie de bulles »** : 30 secondes pour éclater les bulles. Verte +1, dorée +3, piquante -2.
- **Nous** : compte les câlins et les jours passés ensemble.
- **Sans WiFi** : visages, sons, mouvements, minuteur, messages et jeu fonctionnent. L'heure, la météo, le réveil, la nuit,
  l'anniversaire et la neige ont besoin du WiFi pour connaître la date. L'heure est perdue quand on débranche.

## Réglages au téléphone (pour la personne qui reçoit la figurine)

1. Garde le doigt immobile 8 secondes, puis scanne le QR code avec l'appareil photo du téléphone.
2. La page s'ouvre toute seule. Sinon, ouvre `http://192.168.4.1`.
3. Choisis ton WiFi dans la liste (2,4 GHz seulement), son mot de passe, le prénom, la ville, les messages, le réveil, puis enregistre.

Une tape sur l'écran quitte les réglages sans rien changer. La météo vient d'open-meteo.com, qui ne reçoit que la ville et ses coordonnées.
Les réglages restent dans la carte. Ils ne sont ni dans le code ni dans les fichiers `.bin`.

## Reprogrammer une fois la figurine fermée

1. **USB** : par la rallonge arrière. L'ordinateur redémarre la puce lui-même, BOOT n'est normalement pas nécessaire.
2. **Page de réglages** : garde le doigt immobile 8 s, scanne le QR code, puis envoie `mise-a-jour.bin` dans
   « Installer un nouveau programme ». Pour ton propre fichier : Croquis > Exporter les binaires
   compilés, puis prends `KirbyCompanion.ino.bin` (pas `merged`). 
3. **WiFi de la maison** : saisis le WiFi et, dans « Avancé », un mot de passe de mise à jour (8 caractères minimum).
   La figurine apparaît ensuite dans les ports réseau de l'IDE sous le nom `kirby-robot`.

Si un programme reçu par WiFi plante dans ses 15 premières secondes, la carte doit reprendre l'ancien. Après trois plantages
de suite, elle doit ouvrir la page de réglages. Un programme qui démarre mais supprime cette page ne laisse que l'USB.

## Tests à faire AVANT de fermer la figurine

Moniteur série à 115200 bauds. Commandes : `A` à `P` (majuscules) pour les 16 visages, `s` tous les sons, `p` écran suivant, `m` réglages, `d` diagnostic.

- [ ] Le diagnostic affiche OK pour l'écran, la PSRAM, le tactile, l'audio et l'accéléromètre.
- [ ] **Programmer deux fois de suite à travers la rallonge USB-C, sans toucher BOOT.** Certaines rallonges ne transportent que
      l'alimentation : dans ce cas l'ordinateur ne voit pas la carte, et il faut changer de rallonge.
- [ ] **Débrancher, attendre 10 s, rebrancher : elle démarre sans appuyer sur PWR.** Sinon, il faut garder un accès à ce bouton.
- [ ] Carte tenue comme dans la figurine : le visage est droit. Sinon, change l'orientation dans les réglages.
- [ ] Le visage suit le doigt : choc au centre, rires sur les bords. Vérifie de nouveau après un changement d'orientation.
- [ ] Doigt immobile 8 s : les réglages s'ouvrent. Envoie `mise-a-jour.bin` par la page, jusqu'au redémarrage.
- [ ] Les sons sortent sans grésiller. Sinon, baisse le volume.
- [ ] Une heure de marche : la carte reste tiède. Refais ce test dans la coque, avant de coller quoi que ce soit.

## État des vérifications

- Compilé pour cette carte (noyau esp32 3.3.10) et démarré dans un émulateur ESP32-S3, sans écran ni WiFi.
- Logique, gestes, mini-jeu, réveil, mouvements, dessins et sons : testés sur PC.
- Installé sur la vraie carte le 24 décembre 2026 : diagnostic OK, 45 à 49 images/s.
- 25 décembre 2026 : correction de l'écran de réglages, qui plantait à l'affichage du QR code, liste des réseaux plus visible
  et minuteur plus rapide.
- Restent à essayer : météo, sensibilité aux mouvements.

Police Fredoka : licence SIL OFL 1.1 (`outils/OFL.txt`). Pilote `es8311` : Espressif, licence Apache 2.0, repris du dépôt Waveshare.
