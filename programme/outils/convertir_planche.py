"""Convertit planche.png (4 x 4 visages de David) en KirbyCompanion/images.h.

Usage : python convertir_planche.py   (demande : pip install pillow numpy)
Chaque visage est recadré, agrandi à 466 x 466, ramené aux 4 couleurs de la planche
(ce qui rend les bords nets), puis compressé en suites (longueur, couleur).
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

ICI = Path(__file__).parent
TAILLE, SUR = 466, 3  # SUR : suréchantillonnage pour lisser les bords
COULEURS = np.array([[254, 174, 201], [0, 0, 0], [255, 255, 255], [237, 28, 36]], np.float32)
NOMS = ["SOURIRE", "PETIT_O", "FACHE", "RIRE", "CHOC", "GRIMACE", "ETOURDI", "JOUES",
        "SOMMEIL", "BAILLEMENT", "FOU", "JOYEUX", "CLIN", "INQUIET", "ECLAT", "MALIN"]


def cadre(masque):
    ys, xs = np.where(masque.sum(1) > 12)[0], np.where(masque.sum(0) > 12)[0]
    return xs[0], ys[0], xs[-1] + 1, ys[-1] + 1


def sans_lisere(indice, distances):
    """Retire les traits et points très fins nés du flou entre deux autres couleurs."""
    for k, taille in ((3, 9), (0, 9), (2, 5)):
        m = Image.fromarray((indice == k).astype(np.uint8) * 255)
        solide = np.asarray(m.filter(ImageFilter.MinFilter(taille)).filter(ImageFilter.MaxFilter(taille + 4))) > 0
        fin = (indice == k) & ~solide
        d = distances.copy()
        d[k] = np.inf
        if k == 0:
            d[3] = np.inf
        indice = np.where(fin, d.argmin(0), indice)
    return indice


def visage(image, case):
    ligne, colonne = divmod(case, 4)
    l, h = image.width / 4, image.height / 4
    x0, y0 = int(5 + colonne * 175 / 736 * image.width), int((20 + ligne * 176) / 736 * image.height)
    zone = np.asarray(image.crop((x0, y0, int(x0 + l - 10), int(min(y0 + h - 12, image.height))))).astype(int)
    a, b, c, d = cadre(np.abs(zone - COULEURS[0]).sum(-1) < 60)
    cx, cy, rayon = x0 + (a + c) / 2, y0 + (b + d) / 2, min(c - a, d - b) / 2 - 1

    n = TAILLE * SUR
    boite = (cx - rayon, cy - rayon, cx + rayon, cy + rayon)
    grand = np.asarray(image.resize((n, n), Image.BICUBIC, box=boite)).astype(np.float32)
    distances = np.stack([((grand - k) ** 2).sum(-1) for k in COULEURS])
    indice = sans_lisere(distances.argmin(0), distances)
    y, x = np.mgrid[:n, :n] - n / 2
    indice[x * x + y * y > (0.965 * n / 2) ** 2] = 0  # hors du disque : rose, pas le blanc de la page
    net = COULEURS[indice].astype(np.uint8)
    return np.asarray(Image.fromarray(net).resize((TAILLE, TAILLE), Image.BOX)).astype(int)


def compresser(p):
    """Chaque ligne devient une suite de paires (longueur, couleur) ; les lignes identiques sont partagées."""
    v = (p[..., 0] >> 3) << 11 | (p[..., 1] >> 2) << 5 | p[..., 2] >> 3
    donnees, lignes, connues = [], [], {}
    for ligne in v:
        debuts = np.concatenate([[0], np.flatnonzero(np.diff(ligne)) + 1])
        longueurs = np.diff(np.concatenate([debuts, [ligne.size]]))
        paires = tuple(int(m) for n, c in zip(longueurs, ligne[debuts]) for m in (n, c))
        if paires not in connues:
            connues[paires] = len(donnees)
            donnees += paires
        lignes.append(connues[paires])
    assert len(donnees) < 65536
    return donnees, lignes


def tableau(nom, mots):
    return [f"static const uint16_t {nom}[] = {{"] + [
        ",".join(map(str, mots[j:j + 24])) + "," for j in range(0, len(mots), 24)] + ["};"]


def main():
    image = Image.open(ICI / "planche.png").convert("RGB")
    sortie = ["// Fichier généré par outils/convertir_planche.py à partir de planche.png. Ne pas modifier.",
              "#pragma once", "#include <stdint.h>", "", "enum Image : uint8_t {"]
    sortie += [f"  IMG_{n}," for n in NOMS] + ["  NB_IMAGES", "};", ""]
    total = 0
    for i, nom in enumerate(NOMS):
        donnees, lignes = compresser(visage(image, i))
        total += (len(donnees) + len(lignes)) * 2
        sortie += tableau(f"DONNEES_{nom}", donnees) + tableau(f"LIGNES_{nom}", lignes)
    sortie += ["// Une ligne = paires (longueur, couleur RGB565) dont la somme fait 466",
               "struct ImageRle { const uint16_t *donnees, *lignes; };",
               "static const ImageRle IMAGES[NB_IMAGES] = {" +
               ", ".join(f"{{DONNEES_{n}, LIGNES_{n}}}" for n in NOMS) + "};"]
    (ICI.parent / "KirbyCompanion" / "images.h").write_text("\n".join(sortie) + "\n", encoding="utf-8")
    print(f"{len(NOMS)} visages, {total // 1024} Ko en flash")


if __name__ == "__main__":
    main()
