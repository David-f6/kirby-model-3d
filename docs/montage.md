# Montage de la figurine à écran rond

Le montage se fait en 8 étapes, par l’arrière de la figurine. La colle des pieds vient en dernier, une fois que tout fonctionne.

![Figurine montée, écran allumé](images/00-figurine-montee.png)

## Ce qu’il te faut

| Élément | Quantité | Sert à |
| --- | --- | --- |
| Pièces imprimées : corps, capot, bride, pied droit, pied gauche | 5 | La figurine |
| Carte écran Waveshare 1.75 | 1 | Le visage |
| Haut-parleur 30 × 20 × 6 mm | 1 | Le son |
| Rallonge USB-C à prise coudée | 1 | L’alimentation et la programmation |
| Vis M2×5 | 3 | Fixer la bride sur la carte |
| Vis M2,5×8 | 3 | Fixer la bride dans le corps |
| Vis M2,5×10 | 4 | Fermer le capot |
| Collier de serrage de 2,5 mm de large | 1 | Tenir l’embout USB-C |
| Colle chaude, colle cyanoacrylate (type Super Glue) | un peu | L’embout, puis les pieds |

![Vue éclatée de toutes les pièces](images/00-vue-eclatee.png)

Prévois aussi un petit tournevis adapté à tes vis, une pince coupante et du papier de verre fin.

Les vis M2,5 creusent elles-mêmes leur filetage dans le plastique. Visse lentement et arrête-toi dès que la tête touche.

## Avant de commencer

1. **Nettoie les pièces.** Retire les restes de supports, surtout dans les logements de l’écran et du haut-parleur.
2. **Essaie tout à blanc**, sans vis ni colle : l’écran dans le corps, le haut-parleur et l’embout USB-C dans le capot, les pieds sur leurs tenons.
3. **Programme et teste la carte seule.** Les boutons BOOT et PWR ne seront plus accessibles ensuite.
4. **Teste à travers la rallonge.** L’ordinateur doit voir la carte et pouvoir la programmer deux fois de suite sans toucher BOOT. Certaines rallonges ne transportent que le courant.
5. **Débranche, attends 10 secondes, rebranche.** La carte doit démarrer sans appuyer sur PWR.

La liste complète des tests est dans le [LISEZMOI du programme](../programme/LISEZMOI.md).

## Étape 1 : visser la bride sur la carte

Pose la carte sur un chiffon doux, écran vers le bas et barrette noire vers toi. Pose la bride sur les trois entretoises dorées, son ouverture du côté de la prise USB-C. Mets les 3 vis M2×5 et serre doucement : elles ne prennent que sur 2 mm environ.

![Bride et trois vis M2×5 au dos de la carte](images/01-bride.png)

## Étape 2 : brancher le haut-parleur et la rallonge

Branche la fiche du haut-parleur sur **SPK**, à gauche de l’entretoise du haut. N’utilise pas **BAT**, à droite : c’est l’entrée de la batterie, et elle a la même forme. Le [schéma de Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75) montre les deux connecteurs.

Passe ensuite la prise USB-C coudée par l’ouverture de la bride et enfonce-la à fond, câble vers l’arrière.

![Fiche du haut-parleur sur SPK et prise USB-C coudée](images/02-branchements.png)

## Étape 3 : glisser la carte dans le corps

Présente la carte par l’arrière du corps, écran vers l’avant et barrette noire en bas. La prise USB-C se trouve à droite, en face de son passage. Le visage regarde un peu vers le haut : incline donc la carte de la même façon. Pousse sur la bride, jamais sur les composants.

![Carte présentée par l'arrière du corps](images/03-carte-dans-le-corps.png)

## Étape 4 : visser la bride dans le corps

Mets les 3 vis M2,5×8 sans les serrer, puis serre-les un peu chacune à leur tour. Pour la vis du bas, incline le tournevis d’environ 10° : le bord du corps gêne en ligne droite. Regarde l’écran de face : il doit être bien à plat dans son logement.

![Trois vis M2,5×8 de la bride](images/04-vis-de-la-bride.png)

## Étape 5 : placer le haut-parleur et l’embout dans le capot

Glisse le haut-parleur jusqu’au fond de son logement, membrane vers la grille. Son câble sort par le côté ouvert, à gauche ou à droite.

Passe le collier de serrage dans la gorge du support USB-C sans le serrer. Glisse ensuite l’embout femelle dans la gouttière, à travers le collier.

![Haut-parleur et embout USB-C face au capot](images/05-pieces-du-capot.png)

## Étape 6 : bloquer l’embout USB-C

Aligne l’embout au ras de l’extérieur du capot, puis branche un câble USB-C pour vérifier qu’il entre à fond. Serre le collier et coupe ce qui dépasse. Ajoute un point de colle chaude entre l’embout et la gouttière, sans en mettre dans la prise. Si le haut-parleur bouge, bloque aussi un de ses coins avec une goutte de colle chaude.

![Haut-parleur, collier et embout en place](images/06-capot-equipe.png)

## Étape 7 : tester, puis fermer le capot

Avant de fermer, branche la figurine par l’embout arrière et vérifie l’image, le tactile et le son. Débranche-la ensuite.

Range les câbles dans l’espace libre sous la carte. Approche le capot, grille en haut et prise USB-C en bas. S’il ne se pose pas à plat, un câble est pincé : ne force pas. Mets les 4 vis M2,5×10 et serre-les en croix.

![Capot face au corps, câbles à l'intérieur](images/07-fermeture.png)

## Étape 8 : coller les pieds

Laisse d’abord la figurine fonctionner une heure : elle doit rester tiède. Débranche-la.

Essaie chaque pied sans colle. Vu de face, `foot_right` va à droite sur le tenon couché, et `foot_left` à gauche sur le tenon debout. Chaque pied entre aussi à l’envers : tourne-le comme sur l’image, le haut penché vers l’extérieur. Si un pied force, ponce le tenon. Mets ensuite un peu de colle cyanoacrylate sur le tenon et tiens le pied en place une minute. Garde la colle loin de l’écran et aère la pièce.

![Deux pieds rouges face à leurs tenons](images/08-pieds.png)

## Si quelque chose coince

| Problème | Quoi faire |
| --- | --- |
| L’écran n’entre pas dans le corps | Cherche un reste de support au bord du logement, puis ponce légèrement. Ne force pas sur la vitre. |
| Un pied n’entre pas sur son tenon | Ponce les faces du tenon : le jeu prévu n’est que de 0,2 mm par côté. |
| Une vis force beaucoup | Dévisse d’un tour, puis reprends. Au besoin, repasse le trou au foret de 2 mm. |
| Le capot ne se ferme pas | Un câble est coincé : rouvre et range-le dans l’espace libre sous la carte. |
| Aucun son | Vérifie que la fiche est sur SPK et bien enfoncée. |
| L’ordinateur ne voit pas la carte | Essaie sans la rallonge. Si cela marche, change de rallonge. |

Les images viennent des fichiers envoyés à l’impression. La carte, le haut-parleur, les câbles et les vis y sont simplifiés. Ce montage a été vérifié sur le modèle 3D, pas encore sur des pièces réelles.
