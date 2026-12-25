"""Convertit Fredoka.ttf (licence OFL, voir OFL.txt) en KirbyCompanion/polices.h : glyphes lissés sur 4 bits."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ICI = Path(__file__).parent
TEXTE = "".join(map(chr, range(32, 127))) + "".join(map(chr, range(0xA1, 0x180))) + "’‘“”…–—€"
CHIFFRES = "0123456789:°-–/ "
POLICES = [("PETITE", 27, 500, TEXTE), ("MOYENNE", 38, 600, TEXTE),
           ("GRANDE", 66, 600, CHIFFRES), ("ENORME", 122, 600, CHIFFRES)]

s = ["// Fichier généré par outils/convertir_police.py. Police Fredoka, licence SIL OFL 1.1.",
     "#pragma once", "#include <stdint.h>",
     "struct Glyphe { uint16_t code; uint8_t l, h; int8_t dx, dy; uint8_t avance; uint32_t debut; };",
     "struct Police { const Glyphe *glyphes; uint16_t nb; const uint8_t *points; uint8_t ligne, montant; };"]
total = 0
for nom, taille, graisse, lettres in POLICES:
    f = ImageFont.truetype(str(ICI / "Fredoka.ttf"), taille)
    f.set_variation_by_axes([graisse, 100])
    montant, descente = f.getmetrics()
    points, glyphes = [], []
    for c in sorted(set(lettres)):
        x0, y0, x1, y1 = f.getbbox(c)
        l, h = max(0, x1 - x0), max(0, y1 - y0)
        if c == " ":
            l = h = 0
        debut = len(points)
        if l and h:
            im = Image.new("L", (l, h))
            ImageDraw.Draw(im).text((-x0, -y0), c, font=f, fill=255)
            q = [(v + 8) // 17 for v in im.getdata()]
            q += [0] * (len(q) % 2)
            points += [q[i] << 4 | q[i + 1] for i in range(0, len(q), 2)]
        glyphes.append(f"{{{ord(c)},{l},{h},{x0},{y0},{round(f.getlength(c))},{debut}}}")
    total += len(points)
    s.append(f"static const uint8_t POINTS_{nom}[] = {{")
    s += [",".join(map(str, points[i:i + 40])) + "," for i in range(0, len(points), 40)] + ["};"]
    s.append(f"static const Glyphe GLYPHES_{nom}[] = {{" + ",".join(glyphes) + "};")
    s.append(f"static const Police {nom} = {{GLYPHES_{nom}, {len(glyphes)}, POINTS_{nom}, {montant + descente}, {montant}}};")
(ICI.parent / "KirbyCompanion" / "polices.h").write_text("\n".join(s) + "\n", encoding="utf-8")
print(f"{total // 1024} Ko de glyphes")
