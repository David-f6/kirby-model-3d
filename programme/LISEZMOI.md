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

Glisse le doigt à gauche ou à droite pour changer d'écran : visage, horloge, météo, minuteur, messages, jeux, nous,
Spotify s'il est activé dans les réglages, et nuit.

| Geste sur le visage | Réaction |
| --- | --- |
| Toucher le centre / le bord | Choc / un rire au hasard |
| Caresser | Rire, ronronnement et petits cœurs. Fâchée, elle se laisse consoler. Une caresse de 9 secondes l'endort |
| Frotter vite, en grand | Son visage ondule, puis elle gonfle les joues et te souffle dessus |
| Chatouiller (petits va-et-vient rapides) | Elle rit et se tortille |
| Pincer une joue et tirer lentement | La joue s'étire, puis rebondit quand tu la lâches |
| Garder le doigt sur ses yeux | Elle ferme les yeux ; « coucou » quand tu l'enlèves |
| Tourner autour du visage, un peu plus d'un tour | Étourdie |
| 5 tapes rapides, puis 5 de plus | Fâché, puis étourdi |
| Glisser vers le haut ou le bas | Volume (luminosité sur l'horloge) |
| Secouer, soulever, retourner | Étourdi, surpris, grimace |
| 2 minutes sans contact | Bâille puis s'endort en affichant l'heure |
| Toucher la bulle où elle pense à un plat | Ouvre le repas (elle a faim) |
| Doigt immobile 8 secondes | Réglages |

- **Minuteur** : une tape lance ou arrête, glisser vers le haut ou le bas change la durée. La pause s'enchaîne toute seule.
- **Repas** : fais glisser un plat jusqu'à sa bouche. Son plat préféré change chaque jour. Elle a faim au bout de 5 heures environ.
- **Boule** : pose une question à voix haute, puis secoue-la, souffle dessus ou touche l'écran.
- **Bulles** : 30 secondes pour éclater les bulles. Verte +1, dorée +3, piquante -2.
- **Écho** : répète la suite de couleurs et de notes, de plus en plus longue.
- **Réflexe** : touche l'écran dès qu'il devient vert.
- **Dés** : secoue ou touche pour lancer. Glisse vers le haut pour passer à deux dés.
- **Musique** : joue avec les ronds. Après quatre notes et un silence, elle rejoue ta mélodie.
- **Petites questions** : de temps en temps, elle en pose une, avec deux réponses à toucher. Elle n'en pose pas la nuit ni pendant le minuteur.
- **Nuit** : depuis le visage, glisse vers la droite. Le gros bouton active ou coupe le mode nuit (sons coupés sauf le réveil, écran tamisé).
  Avec « Auto », l'horaire (23 h à 7 h par défaut, à changer dans les réglages) reprend la main au changement suivant. Sans « Auto », seul
  le bouton compte. Une petite lune en haut du visage rappelle que les sons sont coupés.
- Dans une activité, la flèche en bas ou un glissement sur le côté ramène au menu.
- **Nous** : compte les câlins et les jours passés ensemble.
- **Sans WiFi** : visages, sons, souffle, mouvements, minuteur, messages, repas et jeux fonctionnent. L'heure, la météo, le réveil, la nuit,
  l'anniversaire et la neige ont besoin du WiFi pour connaître la date. L'heure est perdue quand on débranche.

## Réglages au téléphone (pour la personne qui reçoit la figurine)

1. Garde le doigt immobile 8 secondes, puis scanne le QR code avec l'appareil photo du téléphone.
2. La page s'ouvre toute seule. Sinon, ouvre `http://192.168.4.1`.
3. Choisis ton WiFi dans la liste (2,4 GHz seulement), son mot de passe, le prénom, la ville, les messages, le réveil, puis enregistre.

Un appui d'une seconde sur l'écran quitte les réglages sans rien changer. La météo vient d'open-meteo.com, qui ne reçoit que la ville et ses coordonnées.
Les réglages restent dans la carte. Ils ne sont ni dans le code ni dans les fichiers `.bin`.

## Spotify

Il faut un compte Premium. Cela se règle avec la personne qui l'utilise, sur son téléphone :

1. Dans les réglages, coche « Afficher l'écran Spotify » et enregistre. Le WiFi doit être configuré.
2. Glisse jusqu'à l'écran Spotify et scanne le QR code avec un téléphone sur le même WiFi.
3. Suis les trois étapes de la page : créer un accès sur developer.spotify.com, donner l'autorisation, coller l'adresse obtenue.

L'écran montre la pochette, le titre, l'artiste et l'album, avec précédent, pause et suivant. Spotify doit être ouvert sur un appareil.
Spotify demande de renouveler l'autorisation tous les 180 jours. Le mot de passe Spotify n'est jamais donné à la figurine.

## Micro

Il sert seulement à mesurer le volume pour reconnaître un souffle. Rien n'est enregistré ni envoyé, et il se désactive dans les réglages.
Le souffle est un bonus. Pour le régler, coche « Régler le souffle » dans les réglages : au démarrage suivant, touche « Allez ! »,
attends en silence, puis souffle longtemps quand elle le demande.
Les deux micros sont au dos de la carte, de chaque côté de la prise USB-C : c'est là qu'elle sent le mieux le souffle.
Fais-le une fois la figurine fermée, car la coque étouffe le micro.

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

Moniteur série à 115200 bauds. Commandes : `A` à `P` (majuscules) pour les 16 visages, `s` tous les sons, `p` écran suivant, `j` jeu suivant, `k` lancer (boule, dés),
`q` question, `t` couper ou remettre les économies (pour comparer la température), `c` régler le souffle, `v` mesures du micro pendant 20 s, `m` réglages, `d` diagnostic (dont le signal WiFi, le nombre de coupures et la raison de la dernière).

- [ ] Le diagnostic affiche OK pour l'écran, la PSRAM, le tactile, l'audio, le micro et l'accéléromètre.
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
- 25 décembre 2026 : réglages corrigés, puis repas, souffle, questions, sept activités et Spotify ajoutés.
- Même jour : redémarrage en boucle sur le visage corrigé (la tâche qui parle à l'écran ne laissait aucun repos au cœur 0).
- Même jour : gestes du doigt et affichage plus fluide installés, 7 minutes sans plantage, 30 à 37 images/s sur le visage.
- Même jour, derniers tests : deux programmations de suite sans BOOT, tous les écrans et jeux sans plantage, Spotify relié.
  Le WiFi décrochait et les réglages se fermaient seuls : la radio reste maintenant éveillée, la connexion est relancée
  après 20 s, et il faut un appui franc pour quitter les réglages. Mise à jour envoyée par la page web, sans câble.
- Version suivante, contre la chaleur : cadence, vitesse du processeur et luminosité réduites quand personne ne la touche, radio WiFi
  en veille entre deux messages, et refroidissement automatique au-dessus de 70 °C dans la puce (seuils dans `config.h`).
  Installée le 26 décembre 2026 : puce à 41,6 °C au repos avec les économies, 54,4 °C sans (coque ouverte). À remesurer coque fermée.
- Rallonge USB-C : elle transmet les données, vérifié en programmant à travers elle.
- Ensuite : écran « Nuit » et silence de 64 ms avant un son, pour que l'ampli ne mange pas les sons courts.

Police Fredoka : licence SIL OFL 1.1 (`outils/OFL.txt`). Réglage du micro repris du pilote `es7210` d'Espressif, licence Apache 2.0. Pilote `es8311` : Espressif, licence Apache 2.0, repris du dépôt Waveshare.
