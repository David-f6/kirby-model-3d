# Figurine à écran rond

Un compagnon de bureau imprimé en 3D, dont le visage est un écran tactile rond piloté par un ESP32-S3.
Il sourit, rit quand on le caresse, se fâche quand on l'embête et s'endort quand on l'oublie.

![Rendu 3D de la figurine montée](docs/images/00-figurine-montee.png)

*Rendu 3D. Le visage affiché ici est provisoire : les vraies expressions sont plus bas.*

## Sommaire

1. [Présentation](#présentation)
2. [Matériel](#matériel)
3. [Impression 3D](#impression-3d)
4. [Installer le programme](#installer-le-programme)
5. [Montage](#montage)
6. [Utilisation](#utilisation)
7. [Réglages et mises à jour](#réglages-et-mises-à-jour)
8. [Dépannage](#dépannage)
9. [Fonctionnement du code](#fonctionnement-du-code)
10. [État du projet](#état-du-projet)
11. [Licences et droits](#licences-et-droits)

## Présentation

- **Un visage vivant :** 16 expressions sur un écran AMOLED de 466 × 466 pixels.
- **Tactile :** la réaction change selon l'endroit touché, la caresse, l'appui long ou les tapes répétées.
- **Des sons originaux :** 8 petits sons synthétisés en direct par la carte, sans fichier audio.
- **Compacte :** une boule de 80 mm, environ 107 × 86 × 80 mm avec les pieds et les bras.
- **Facile à mettre à jour une fois fermée :** par USB, depuis un téléphone ou par le WiFi de la maison.

![Les 16 expressions](docs/images/apercu-visages.png)

| Dossier | Contenu |
| --- | --- |
| [`programme/`](programme/) | Code Arduino, bibliothèques, fichiers `.bin` prêts à installer |
| [`impression-3d/`](impression-3d/) | Les 5 pièces en STL et le projet 3MF |
| [`docs/images/`](docs/images/) | Images de ce README |

## Matériel

| Élément | Quantité | Sert à |
| --- | --- | --- |
| Carte [Waveshare ESP32-S3-Touch-AMOLED-1.75](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75), sans boîtier | 1 | L'écran, le tactile, le son et le calcul |
| Haut-parleur 30 × 20 × 6 mm, fiche MX1.25 à 2 broches | 1 | Le son |
| Rallonge USB-C à prise coudée, **avec transfert de données** | 1 | L'alimentation et la programmation |
| Vis M2×5 | 3 | Fixer la bride sur la carte |
| Vis M2,5×8 | 3 | Fixer la bride dans le corps |
| Vis M2,5×10 | 4 | Fermer le capot |
| Collier de serrage de 2,5 mm de large | 1 | Tenir l'embout USB-C |
| Colle chaude et colle cyanoacrylate (type Super Glue) | un peu | L'embout, puis les pieds |

Outils : un petit tournevis adapté aux vis, une pince coupante et du papier de verre fin.

## Impression 3D

Environ 82 g de PLA, plus les supports. Couches de 0,2 mm et 3 parois pour toutes les pièces.

| Pièce | Couleur | Remplissage | Supports |
| --- | --- | --- | --- |
| [`body.stl`](impression-3d/body.stl) (corps) | Rose | 12 % | Oui |
| [`lid.stl`](impression-3d/lid.stl) (capot arrière) | Rose | 15 % | Oui |
| [`bracket.stl`](impression-3d/bracket.stl) (bride) | Au choix, elle est cachée | 40 % | Non |
| [`foot_right.stl`](impression-3d/foot_right.stl) et [`foot_left.stl`](impression-3d/foot_left.stl) (pieds) | Rouge | 15 % | Oui |

[`figurine-80mm.3mf`](impression-3d/figurine-80mm.3mf) réunit les 5 pièces.

![Vues de la figurine](impression-3d/images/apercu.png)

## Installer le programme

À faire **avant le montage**, sur la carte seule : les boutons BOOT et PWR ne sont plus accessibles ensuite.

### Sans logiciel, depuis le navigateur

1. Télécharge [`premiere-installation.bin`](programme/premiere-installation.bin).
2. Branche la carte en USB et ouvre [esptool-js](https://espressif.github.io/esptool-js/) dans Chrome ou Edge.
3. Connecte la carte, puis écris le fichier à l'adresse `0x0`. **Cela efface tout le contenu de la carte**, y compris la démo d'usine.

Si la carte n'est pas détectée, maintiens BOOT, branche l'USB, puis relâche BOOT.

### Avec l'IDE Arduino

1. Dans Fichier > Préférences, choisis le dossier `programme/` comme emplacement du carnet de croquis : il contient les bibliothèques.
2. Installe le noyau `esp32` d'Espressif en version **3.3.10**.
3. Ouvre `programme/KirbyCompanion/KirbyCompanion.ino` et règle le menu Outils :

| Réglage | Valeur |
| --- | --- |
| Carte | ESP32S3 Dev Module |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| Flash Size | 16MB |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| PSRAM | OPI PSRAM |

### Vérifier la carte

Ouvre le moniteur série à 115200 bauds. Le diagnostic doit afficher OK pour la PSRAM, le tactile et l'audio.

| Commande | Effet |
| --- | --- |
| `A` à `P` (majuscules) | Affiche un des 16 visages |
| `s` | Joue tous les sons |
| `d` | Affiche le diagnostic |
| `m` | Ouvre le mode maintenance |

La liste complète des tests à faire avant de fermer la figurine est dans le [LISEZMOI du programme](programme/LISEZMOI.md).

## Montage

Le montage se fait en 8 étapes, par l'arrière de la figurine. La colle des pieds vient en dernier, une fois que tout fonctionne.

![Vue éclatée de toutes les pièces](docs/images/00-vue-eclatee.png)

Les vis M2,5 creusent elles-mêmes leur filetage dans le plastique. Visse lentement et arrête-toi dès que la tête touche.

### Avant de commencer

1. **Nettoie les pièces.** Retire les restes de supports, surtout dans les logements de l'écran et du haut-parleur.
2. **Essaie tout à blanc**, sans vis ni colle : l'écran dans le corps, le haut-parleur et l'embout USB-C dans le capot, les pieds sur leurs tenons.
3. **Programme et teste la carte seule.** Les boutons BOOT et PWR ne seront plus accessibles ensuite.
4. **Teste à travers la rallonge.** L'ordinateur doit voir la carte et pouvoir la programmer deux fois de suite sans toucher BOOT. Certaines rallonges ne transportent que le courant.
5. **Débranche, attends 10 secondes, rebranche.** La carte doit démarrer sans appuyer sur PWR.

### Étape 1 : visser la bride sur la carte

Pose la carte sur un chiffon doux, écran vers le bas et barrette noire vers toi. Pose la bride sur les trois entretoises dorées, son ouverture du côté de la prise USB-C. Mets les 3 vis M2×5 et serre doucement : elles ne prennent que sur 2 mm environ.

![Bride et trois vis M2×5 au dos de la carte](docs/images/01-bride.png)

### Étape 2 : brancher le haut-parleur et la rallonge

Branche la fiche du haut-parleur sur **SPK**, à gauche de l'entretoise du haut. N'utilise pas **BAT**, à droite : c'est l'entrée de la batterie, et elle a la même forme. Le [schéma de Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75) montre les deux connecteurs.

Passe ensuite la prise USB-C coudée par l'ouverture de la bride et enfonce-la à fond, câble vers l'arrière.

![Fiche du haut-parleur sur SPK et prise USB-C coudée](docs/images/02-branchements.png)

### Étape 3 : glisser la carte dans le corps

Présente la carte par l'arrière du corps, écran vers l'avant et barrette noire en bas. La prise USB-C se trouve à droite, en face de son passage. Le visage regarde un peu vers le haut : incline donc la carte de la même façon. Pousse sur la bride, jamais sur les composants.

![Carte présentée par l'arrière du corps](docs/images/03-carte-dans-le-corps.png)

### Étape 4 : visser la bride dans le corps

Mets les 3 vis M2,5×8 sans les serrer, puis serre-les un peu chacune à leur tour. Pour la vis du bas, incline le tournevis d'environ 10° : le bord du corps gêne en ligne droite. Regarde l'écran de face : il doit être bien à plat dans son logement.

![Trois vis M2,5×8 de la bride](docs/images/04-vis-de-la-bride.png)

### Étape 5 : placer le haut-parleur et l'embout dans le capot

Glisse le haut-parleur jusqu'au fond de son logement, membrane vers la grille. Son câble sort par le côté ouvert, à gauche ou à droite.

Passe le collier de serrage dans la gorge du support USB-C sans le serrer. Glisse ensuite l'embout femelle dans la gouttière, à travers le collier.

![Haut-parleur et embout USB-C face au capot](docs/images/05-pieces-du-capot.png)

### Étape 6 : bloquer l'embout USB-C

Aligne l'embout au ras de l'extérieur du capot, puis branche un câble USB-C pour vérifier qu'il entre à fond. Serre le collier et coupe ce qui dépasse. Ajoute un point de colle chaude entre l'embout et la gouttière, sans en mettre dans la prise. Si le haut-parleur bouge, bloque aussi un de ses coins avec une goutte de colle chaude.

![Haut-parleur, collier et embout en place](docs/images/06-capot-equipe.png)

### Étape 7 : tester, puis fermer le capot

Avant de fermer, branche la figurine par l'embout arrière et vérifie l'image, le tactile et le son. Débranche-la ensuite.

Range les câbles dans l'espace libre sous la carte. Approche le capot, grille en haut et prise USB-C en bas. S'il ne se pose pas à plat, un câble est pincé : ne force pas. Mets les 4 vis M2,5×10 et serre-les en croix.

![Capot face au corps, câbles à l'intérieur](docs/images/07-fermeture.png)

### Étape 8 : coller les pieds

Laisse d'abord la figurine fonctionner une heure : elle doit rester tiède. Débranche-la.

Essaie chaque pied sans colle. Vu de face, `foot_right` va à droite sur le tenon couché, et `foot_left` à gauche sur le tenon debout. Chaque pied entre aussi à l'envers : tourne-le comme sur l'image, le haut penché vers l'extérieur. Si un pied force, ponce le tenon. Mets ensuite un peu de colle cyanoacrylate sur le tenon et tiens le pied en place une minute. Garde la colle loin de l'écran et aère la pièce.

![Deux pieds rouges face à leurs tenons](docs/images/08-pieds.png)

*Les images viennent des fichiers envoyés à l'impression. La carte, le haut-parleur, les câbles et les vis y sont simplifiés.*

## Utilisation

Branche la figurine sur un chargeur ou un port USB : elle doit démarrer seule et dire bonjour.

| Geste | Réaction |
| --- | --- |
| Rien | Elle sourit, avec une mimique de temps en temps |
| Toucher le centre | Elle est choquée |
| Toucher le bord | Elle rit, fait un clin d'œil ou une tête folle, au hasard |
| Caresser | Elle rit et ronronne |
| Garder le doigt immobile 1 seconde | Elle gonfle les joues |
| 5 tapes rapides | Elle se fâche, puis grimace à chaque nouvelle tape |
| 5 tapes rapides de plus, tant qu'elle est fâchée | Elle est étourdie |
| 70 secondes sans contact | Elle s'inquiète |
| 2 minutes sans contact | Elle bâille, puis s'endort et baisse la lumière |
| La toucher quand elle dort | Elle se réveille |
| Garder le doigt immobile 8 secondes | Elle ouvre le mode maintenance |

## Réglages et mises à jour

### Mode maintenance, depuis un téléphone

1. Garde le doigt immobile 8 secondes sur l'écran. Un anneau de points se remplit à partir de 3 secondes.
2. Connecte le téléphone au réseau WiFi `Figurine-…` affiché à l'écran, avec le mot de passe affiché. Il change à chaque fois.
3. Ouvre `http://192.168.4.1` dans le navigateur.

La page permet de régler l'orientation de l'image, le volume et le WiFi de la maison, ou d'installer un nouveau programme.
Pour quitter, enregistre les réglages, attends 5 minutes sans utiliser la page, ou débranche puis rebranche la figurine.

### Installer une nouvelle version

| Méthode | Comment faire |
| --- | --- |
| Téléphone | Envoie [`mise-a-jour.bin`](programme/mise-a-jour.bin) depuis la page de maintenance |
| USB | Téléverse depuis l'IDE Arduino, par la prise arrière |
| WiFi de la maison | Saisis le WiFi et un mot de passe de mise à jour (8 caractères minimum) sur la page, puis choisis le port réseau `kirby-robot` dans l'IDE |

Pour envoyer ton propre programme par téléphone : Croquis > Exporter les binaires compilés, puis prends
`KirbyCompanion.ino.bin`, pas la version `merged`.

### Changer les visages

Remplace [`programme/outils/planche.png`](programme/outils/planche.png) par une image avec la même grille de 4 × 4, puis :

```bash
pip install pillow numpy
python programme/outils/convertir_planche.py
```

Recompile ensuite le programme.

## Dépannage

| Problème | Quoi faire |
| --- | --- |
| L'écran n'entre pas dans le corps | Cherche un reste de support au bord du logement, puis ponce légèrement. Ne force pas sur la vitre. |
| Un pied n'entre pas sur son tenon | Ponce les faces du tenon : le jeu prévu n'est que de 0,2 mm par côté. |
| Une vis force beaucoup | Dévisse d'un tour, puis reprends. Au besoin, repasse le trou au foret de 2 mm. |
| Le capot ne se ferme pas | Un câble est coincé : rouvre et range-le dans l'espace libre sous la carte. |
| Aucun son | Vérifie que la fiche est sur SPK et bien enfoncée. |
| L'ordinateur ne voit pas la carte | Essaie sans la rallonge. Si cela marche, change de rallonge. |
| Le visage n'est pas droit | Change l'orientation sur la page du mode maintenance. |
| Les sons grésillent | Baisse le volume sur la page du mode maintenance. |
| La figurine ne démarre qu'avec le bouton PWR | Règle-le avant de fermer : ce bouton ne sera plus accessible. |

## Fonctionnement du code

```mermaid
stateDiagram-v2
    direction LR
    state "Repos" as Repos
    state "Content" as Content
    state "Surpris" as Surpris
    state "Fâché" as Fache
    state "Étourdi" as Etourdi
    state "Bâille" as Baille
    state "Dort" as Dort
    [*] --> Content : démarrage
    Content --> Repos : fin de la réaction
    Repos --> Content : bord ou caresse
    Repos --> Surpris : centre ou appui long
    Surpris --> Repos : fin de la réaction
    Repos --> Fache : 5 tapes rapides
    Fache --> Etourdi : 5 tapes de plus
    Fache --> Repos : 3 s
    Etourdi --> Repos : 3,5 s
    Repos --> Baille : 2 min sans contact
    Baille --> Dort : 2 s
    Dort --> Content : contact
```

*Schéma simplifié : les gestes comptent aussi pendant les réactions « content » et « surpris ».*

| Fichier | Rôle |
| --- | --- |
| `KirbyCompanion.ino` | Démarrage, boucle principale, tactile, audio et moniteur série |
| `comportement.cpp` | Gestes, humeurs et durées, sans dépendance au matériel |
| `visage.cpp` | Dessin et animation des visages |
| `images.h` | Les 16 visages compressés, générés par `convertir_planche.py` |
| `sons.cpp` | Synthèse des sons |
| `maintenance.cpp` | Réglages, page web et mises à jour |
| `config.h` | Broches, délais, luminosité et volume |

Les principaux choix techniques :

- **Pas de scintillement :** chaque image est composée en PSRAM, puis envoyée d'un bloc à l'écran.
- **Images compactes :** les visages sont compressés en suites (longueur, couleur RGB565) dans la mémoire flash.
- **Son indépendant de l'affichage :** il a sa propre tâche FreeRTOS, sur l'autre cœur du processeur.
- **Retour en arrière :** si un programme reçu par WiFi plante dans ses 15 premières secondes, la carte doit reprendre l'ancien.
  Après trois plantages de suite, elle ouvre le mode maintenance.
- **Pas de mot de passe dans le code :** le WiFi se saisit sur la page et reste dans la mémoire de la carte.

## État du projet

Au 24 décembre 2026 :

- [x] Modèle 3D de 80 mm terminé
- [x] Programme installé sur la vraie carte : PSRAM, tactile et audio OK, environ 13 images par seconde
- [ ] Pièces imprimées et figurine montée : le montage n'a été vérifié que sur le modèle 3D
- [ ] Nouvelle version du programme, plus fluide et plus complète, en cours de test

## Licences et droits

Ce projet utilise [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) (BSD),
[SensorLib](https://github.com/lewisxhe/SensorsLib) (MIT) et le pilote `es8311` d'Espressif (Apache 2.0).
Les détails sont dans [LICENCES.md](LICENCES.md).

Kirby appartient à Nintendo et HAL Laboratory. Projet personnel de fan, sans lien avec eux.
