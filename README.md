# Figurine à écran rond

Un compagnon de bureau imprimé en 3D, dont le visage est un écran tactile rond piloté par un ESP32-S3.
Il sourit, rit quand on le chatouille, se fâche quand on l'embête et s'endort quand on l'oublie.
Il donne aussi l'heure et la météo, aide à se concentrer, réclame à manger et propose des jeux.

![Rendu 3D de la figurine montée](docs/images/00-figurine-montee.png)

*Rendu 3D. Le visage affiché ici est provisoire : les vrais écrans sont plus bas.*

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

- **Un visage vivant :** 16 expressions animées, qui clignent des yeux et suivent le doigt du regard.
- **Huit écrans :** visage, horloge, météo, minuteur, messages, jeux, souvenirs et mode nuit, plus un écran Spotify facultatif.
- **Sept activités :** repas, boule à réponses, bulles, écho, réflexe, dés et musique.
- **Sensible :** elle réagit aux caresses, aux chatouilles, quand on lui étire la joue ou qu'on lui cache les yeux, et quand on la secoue, la soulève ou la retourne.
- **Personnelle :** prénom, anniversaire, messages et réveil se règlent depuis un téléphone, sans application.
- **Des sons originaux :** 28 petits sons synthétisés en direct par la carte, sans fichier audio.
- **Utile sans connexion :** le WiFi ne sert qu'à l'heure, à la météo et à ce qui dépend de la date.
- **Compacte :** une boule de 80 mm, environ 107 × 86 × 80 mm avec les pieds et les bras.

![Les écrans de la figurine](docs/images/apercu-ecrans.png)

![Les jeux, les repas, les gestes du doigt et Spotify](docs/images/apercu-jeux.png)

![L'écran « Mode nuit » coupé puis activé, et la lune sur le visage](docs/images/apercu-nuit.png)

*Aperçus dessinés sur PC, avec des données d'exemple.*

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

Ouvre le moniteur série à 115200 bauds. Le diagnostic doit afficher OK pour l'écran, la PSRAM, le tactile, l'audio, le micro et l'accéléromètre.

| Commande | Effet |
| --- | --- |
| `A` à `P` (majuscules) | Affiche un des 16 visages |
| `s` | Joue tous les sons |
| `d` | Affiche le diagnostic, avec la température de la puce, le signal WiFi et les coupures |
| `p` | Passe à l'écran suivant |
| `j` | Passe à l'activité suivante |
| `k` | Lance la boule ou les dés |
| `q` | Pose une question |
| `c` | Lance le réglage du souffle |
| `t` | Coupe ou remet les économies d'énergie, pour comparer la température |
| `v` | Affiche les mesures du micro pendant 20 secondes |
| `m` | Ouvre les réglages |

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
Glisse le doigt à gauche ou à droite pour changer d'écran. Après 45 secondes sans contact, elle revient au visage,
sauf pendant une partie ou quand le minuteur tourne à l'écran.

### Le visage

| Geste | Réaction |
| --- | --- |
| Rien | Elle sourit et cligne des yeux, avec une mimique de temps en temps |
| Toucher le centre | Elle est choquée |
| Toucher le bord | Elle rit, fait un clin d'œil ou une tête folle, au hasard |
| Caresser | Elle rit, ronronne et des petits cœurs montent. Fâchée, elle se laisse consoler |
| Caresser pendant 9 secondes | Elle s'endort |
| Frotter vite, avec de grands allers-retours | Son visage ondule, puis elle gonfle les joues et te souffle dessus |
| Chatouiller, avec de petits allers-retours rapides | Elle rit et se tortille |
| Pincer une joue et tirer lentement | La joue s'étire, puis rebondit quand tu la lâches |
| Garder le doigt sur ses yeux | Elle les ferme, puis fait « coucou » quand tu l'enlèves |
| Tourner autour du visage, un peu plus d'un tour | Elle est étourdie |
| Garder le doigt immobile 1 seconde, ailleurs que sur les yeux | Elle gonfle les joues |
| 5 tapes rapides | Elle se fâche, puis grimace à chaque nouvelle tape |
| 5 tapes rapides de plus, tant qu'elle est fâchée | Elle est étourdie |
| Glisser vers le haut ou le bas | Le volume monte ou baisse |
| La secouer | Elle est étourdie |
| La soulever | Elle est surprise |
| La retourner | Elle grogne et grimace jusqu'à ce qu'on la redresse |
| Toucher la bulle où elle pense à un plat | Le repas s'ouvre |
| 30 secondes sans contact | L'écran baisse un peu sa lumière |
| 70 secondes sans contact | Elle s'inquiète |
| 2 minutes sans contact | Elle bâille, puis s'endort, baisse la lumière et affiche l'heure |
| Garder le doigt immobile 8 secondes | Elle ouvre les réglages |

### Les autres écrans

| Écran | Ce qu'il fait | Gestes |
| --- | --- | --- |
| Horloge | Heure, date, température et réveil | Glisser vers le haut ou le bas : luminosité |
| Météo | Temps actuel, minimum et maximum du jour | |
| Minuteur | 25 minutes de concentration, puis 5 minutes de pause | Tape : lancer ou arrêter. Glisser vers le haut ou le bas : durée |
| Messages | Un mot gentil tiré au hasard | Tape : un autre message |
| Jeux | Menu des sept activités | Tape : ouvrir une activité |
| Nous | Nombre de câlins et jours passés ensemble | |
| Nuit | Sons coupés, sauf le réveil, et écran tamisé | Tape sur la lune : activer ou couper. Tape sur « Auto » : suivre ou non l'horaire |

Pour ouvrir l'écran Nuit depuis le visage, glisse vers la droite. Avec « Auto », l'horaire reprend la main au changement suivant.
Sans « Auto », seul le bouton compte. Une petite lune en haut du visage rappelle que les sons sont coupés.

### Les jeux et le repas

| Activité | Comment jouer |
| --- | --- |
| Repas | Fais glisser un plat jusqu'à sa bouche. Son plat préféré change chaque jour. |
| Boule | Pose une question à voix haute, puis secoue la figurine ou touche l'écran. |
| Bulles | 30 secondes pour éclater les bulles : verte +1, dorée +3, piquante -2. |
| Écho | Répète la suite de couleurs et de notes, de plus en plus longue. |
| Réflexe | Touche l'écran dès qu'il devient vert. |
| Dés | Secoue ou touche pour lancer. Glisse vers le haut ou le bas pour passer d'un dé à deux. |
| Musique | Joue avec les ronds. Après quatre notes et un silence, elle rejoue ta mélodie. |

La flèche en bas de l'écran, ou un glissement sur le côté, ramène au menu.

### Ce qu'elle fait toute seule

- Elle salue au premier contact de la matinée, de l'après-midi et de la soirée.
- Elle a faim au bout de 5 heures environ.
- Elle pose de temps en temps une petite question, avec deux réponses à toucher.
- Elle affiche parfois un message, sans bruit. Un rappel de pause peut aussi être activé.
- Le réveil sonne pendant une minute au plus. Un contact sur l'écran l'arrête.
- De 23 h à 7 h, elle passe en mode nuit : silencieuse et tamisée. Seul le réveil peut sonner.
- Le jour de l'anniversaire, elle le souhaite en musique au premier contact.
- La neige tombe à partir du 15 décembre.

L'heure, la météo, le réveil, l'horaire du mode nuit, l'anniversaire et la neige ont besoin du WiFi. L'heure est perdue quand on débranche la figurine.

## Réglages et mises à jour

### Régler la figurine depuis un téléphone

1. Garde le doigt immobile 8 secondes sur l'écran. Un anneau se remplit à partir de 3 secondes.
2. Scanne le QR code avec l'appareil photo du téléphone pour rejoindre le WiFi de la figurine. Son nom et sa clé sont aussi affichés ; la clé change à chaque fois.
3. La page s'ouvre toute seule. Sinon, ouvre `http://192.168.4.1` dans le navigateur.
4. Choisis ton WiFi dans la liste, remplis le reste, puis touche « Enregistrer ». La figurine redémarre.

Si ton réseau manque dans la liste, il est peut-être en 5 GHz : la figurine ne voit que le 2,4 GHz. Tu peux aussi écrire son nom.

| Partie | Réglages |
| --- | --- |
| WiFi | Réseau (2,4 GHz), mot de passe, ville pour la météo |
| Toi | Prénom, anniversaire, messages |
| Réveil et pauses | Heure et jours du réveil, durées du minuteur, rappel de pause |
| Écran et son | Volume, luminosité, heures de nuit et suivi automatique de l'horaire, neige, réaction au souffle et son réglage, orientation de l'image |
| Spotify | Afficher l'écran, oublier le compte relié |

Pour quitter sans rien changer, appuie une seconde sur l'écran : une simple tape ne suffit pas. Sinon, elle redémarre seule après 10 minutes sans téléphone connecté.

Ces réglages restent dans la carte : ils ne sont ni dans le code ni dans les fichiers `.bin`.
La météo vient d'[Open-Meteo](https://open-meteo.com/), qui ne reçoit que la ville et ses coordonnées.

### Relier Spotify

Il faut un compte Premium, et le WiFi doit être réglé.

1. Sur la page de réglages, coche « Afficher l'écran Spotify » et enregistre.
2. Glisse jusqu'à l'écran Spotify, puis scanne le QR code avec un téléphone connecté au même WiFi.
3. Suis les trois étapes de la page : créer un accès sur [developer.spotify.com](https://developer.spotify.com/dashboard), donner l'autorisation, coller l'adresse obtenue.

L'écran montre la pochette, le titre, l'artiste et l'album, avec les boutons précédent, pause et suivant. Spotify doit être ouvert sur un appareil.
La figurine ne reçoit jamais le mot de passe Spotify, et l'autorisation est à renouveler environ tous les six mois.

### Souffle, micro et vie privée

Souffler sur la figurine la fait plisser les yeux et lance la boule. C'est un bonus : tous les jeux et toutes les réactions s'obtiennent aussi sans souffler. Les deux micros sont au dos de la carte,
de chaque côté de la prise USB-C, et la coque les étouffe. Pour régler le souffle une fois la figurine fermée :

1. Sur la page de réglages, coche « Régler le souffle » et enregistre.
2. Au redémarrage, touche « Allez ! » et attends en silence.
3. Souffle longtemps vers la prise USB quand elle le demande.

Le micro mesure seulement le volume et la part de sons graves. Rien n'est enregistré ni envoyé, et il se désactive sur la page de réglages.

### Installer une nouvelle version

| Méthode | Comment faire |
| --- | --- |
| Téléphone | Sur la page de réglages, ouvre « Installer un nouveau programme » et envoie [`mise-a-jour.bin`](programme/mise-a-jour.bin) |
| USB | Téléverse depuis l'IDE Arduino, par la prise arrière |
| WiFi de la maison | Dans « Avancé », choisis un mot de passe de mise à jour (8 caractères minimum), puis sélectionne le port réseau `kirby-robot` dans l'IDE |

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
| L'ordinateur ne voit pas la carte | Essaie un autre câble USB-C, puis sans la rallonge. Si cela marche seulement sans elle, change de rallonge. |
| Le visage n'est pas droit | Change l'orientation sur la page de réglages. |
| Les sons grésillent | Baisse le volume : glisse vers le bas sur le visage. |
| Aucun son, et une petite lune sur le visage | Le mode nuit est actif, comme chaque soir de 23 h à 7 h. Coupe-le sur l'écran Nuit, ou change les heures sur la page de réglages. |
| Elle réagit mal au souffle | Souffle 2 ou 3 secondes vers la prise USB, puis refais le [réglage du souffle](#souffle-micro-et-vie-privée). |
| L'animation ralentit | C'est normal quand personne ne la touche : elle chauffe moins. Touche l'écran, elle redevient fluide. |
| La coque devient chaude | Débranche-la et ouvre le capot. La température de la puce s'affiche avec `d` dans le moniteur série. |
| Le WiFi se coupe | Elle se reconnecte seule. Branche-la à un ordinateur et tape `d` dans le moniteur série pour voir le signal et la raison de la coupure. |
| Ni heure ni météo | Vérifie le WiFi (2,4 GHz seulement) et la ville sur la page de réglages. |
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
    Repos --> Etourdi : tour du visage
    Fache --> Content : caresse
    Repos --> Baille : 2 min sans contact
    Content --> Baille : 9 s de caresse
    Baille --> Dort : 2 s
    Dort --> Content : contact
```

*Schéma simplifié des humeurs, sans les mouvements. Les gestes comptent aussi pendant les réactions « content » et « surpris ».*

| Fichier | Rôle |
| --- | --- |
| `KirbyCompanion.ino` | Démarrage, boucle principale, capteurs, audio et moniteur série |
| `comportement.cpp` | Humeurs, tapes et caresses |
| `doigt.cpp` | Gestes sur le visage : frotter, chatouiller, étirer une joue, cacher les yeux, tourner |
| `compagnon.cpp` | Écrans, gestes, minuteur, réveil, messages, questions, souffle et jeu des bulles |
| `jeux.cpp` | Repas, boule, écho, réflexe, dés et musique |
| `souffle.cpp`, `micro.cpp` | Réglage du micro et détection du souffle |
| `spotify.cpp`, `lecture.cpp`, `pochette.cpp` | Liaison avec Spotify, lecture des réponses et pochettes |
| `codeqr.cpp` | QR codes |
| `mouvement.cpp` | Détection des secousses, du soulèvement et du retournement |
| `scene.cpp`, `toile.cpp` | Dessin des écrans, formes et textes |
| `affichage.cpp` | Envoi des images à l'écran |
| `sons.cpp` | Synthèse des sons |
| `reseau.cpp` | Heure, météo et mise à jour par WiFi |
| `maintenance.cpp`, `stockage.cpp` | Page de réglages et mémoire de la carte |
| `images.h`, `polices.h` | Visages et police, générés par les scripts de `outils/` |
| `config.h` | Broches et délais |

Les principaux choix techniques :

- **Affichage par bandes :** l'image est calculée par bandes de 16 lignes, découpées en carreaux de 32 pixels, et seuls ceux qui ont changé sont envoyés.
  Le tout premier programme affichait 13 images par seconde ; le visage en affichait 30 à 37 le 25 décembre, avant les économies d'énergie.
- **Travail réparti sur les deux cœurs :** l'envoi à l'écran, le son, la météo et Spotify ont chacun leur tâche FreeRTOS.
- **Logique séparée du matériel :** les humeurs, les écrans, les jeux, les gestes, le souffle et les mouvements se testent sur PC.
- **Moins de chaleur :** après 3 secondes sans contact, l'animation passe à environ 17 images par seconde et le processeur de 240 à 160 MHz, sauf pendant un jeu.
  Endormie, elle affiche 10 images par seconde. Au-dessus de 70 °C dans la puce, elle ralentit et baisse sa lumière. Les seuils sont dans `config.h`.
- **WiFi économe et tenace :** la radio dort entre deux messages. Après une coupure, elle reste éveillée jusqu'au prochain démarrage, et la connexion est relancée au bout de 20 secondes.
- **Mémoire flash ménagée :** les réglages et les câlins sont enregistrés par lots.
- **Retour en arrière :** si un programme reçu par WiFi plante dans ses 15 premières secondes, la carte doit reprendre l'ancien.
  Après trois plantages de suite, elle ouvre la page de réglages.
- **Fuseau horaire :** l'heure est celle de Paris. Pour en changer, modifie `reseau.cpp`.

## État du projet

Au 26 décembre 2026 :

**Vérifié**

- [x] Modèle 3D de 80 mm terminé : les 5 pièces sont étanches, sans défaut de maillage
- [x] Code compilé depuis ce dépôt : le résultat est identique à `mise-a-jour.bin`, à la date de compilation près
- [x] Version « moins de chaleur » installée sur la vraie carte par USB, sans toucher BOOT
- [x] Transfert de données et programmation à travers la rallonge USB-C
- [x] Mise à jour sans câble par la page de réglages, avec la version du 25 décembre
- [x] Température de la puce au repos, coque ouverte : 41,6 °C avec les économies, 54,4 °C sans (mesure courte)
- [x] Avec la version du 25 décembre : tous les écrans et jeux passés sans plantage, et deux programmations de suite sans toucher BOOT
- [x] Heure, météo et Spotify (titre et pochette)
- [x] WiFi : 9 min 40 sans aucune perte avec la version du 25 décembre, et aucune coupure pendant les mesures de température

**À vérifier**

- [ ] Installation sur la carte de la version actuelle : écran Nuit et correction des sons très courts, pas encore confirmés sur la carte
- [ ] Température coque fermée : une heure de marche, **avec les vis seulement, avant de coller les pieds**
- [ ] Souffle et secousses sur la vraie carte
- [ ] Test de plusieurs heures
- [ ] Pièces imprimées et figurine montée : le montage n'a été vérifié que sur le modèle 3D

## Licences et droits

Ce projet utilise [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) (BSD),
[SensorLib](https://github.com/lewisxhe/SensorsLib) (MIT), les pilotes `es8311` et `es7210` d'Espressif (Apache 2.0),
la police [Fredoka](programme/outils/OFL.txt) (SIL OFL 1.1) et les données météo d'[Open-Meteo](https://open-meteo.com/) (CC BY 4.0).
Les détails sont dans [LICENCES.md](LICENCES.md).

Kirby appartient à Nintendo et HAL Laboratory. Spotify est une marque de Spotify AB.
Projet personnel de fan, sans lien avec eux.
