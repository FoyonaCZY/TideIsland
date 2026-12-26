"""Draws the title lettering: three rows in one picture. Dry letters, the same letters full of water, and plain white ones for the foam line.
The game lets the tide rise and fall inside the letters (AHarborHUD::TitleScreen)."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
BOLD = str(ROOT / 'Content' / 'Fonts' / 'ResourceHanRoundedCN-Bold.ttf')
W, H, S = 1500, 690, 2  # final size of one row, supersampling


def grow(mask, r):
    """Round growth: a wide blur, cut where a straight edge has moved out by r."""
    small = mask.resize((mask.width // 2, mask.height // 2), Image.BOX)
    small = small.filter(ImageFilter.GaussianBlur(r / 2 / 1.28))
    a = np.clip((np.asarray(small.resize(mask.size, Image.BICUBIC)).astype(float) - 24) * 34, 0, 255).astype(np.uint8)
    return Image.fromarray(a)


def letters():
    """Three heavy letters that sit a little unevenly, like floats on water."""
    out = Image.new('L', (W * S, H * S))
    font = ImageFont.truetype(BOLD, 430 * S)
    for ch, x, y, turn in (('潮', 285, 300, 3.0), ('汐', 742, 318, -2.5), ('岛', 1196, 296, 2.2)):
        tile = Image.new('L', (620 * S, 620 * S))
        d = ImageDraw.Draw(tile)
        d.text((310 * S, 310 * S), ch, font=font, fill=255, anchor='mm', stroke_width=3 * S)
        tile = tile.rotate(turn, resample=Image.BICUBIC)
        layer = Image.new('L', out.size); layer.paste(tile, (int((x - 310) * S), int((y - 310) * S)))
        out = Image.fromarray(np.maximum(np.asarray(out), np.asarray(layer)))
    return out


def paint(mask, top, low, y0=70, y1=540):
    t = np.clip((np.arange(H * S) / S - y0) / (y1 - y0), 0, 1)[:, None, None]
    rgb = np.array(top)[None, None, :] * (1 - t) + np.array(low)[None, None, :] * t
    rgb = np.broadcast_to(rgb, (H * S, W * S, 3)).astype(np.uint8)
    im = Image.fromarray(rgb, 'RGB').convert('RGBA'); im.putalpha(mask)
    return im


def row(fill, inner, outer, soft, gloss):
    im = Image.new('RGBA', (W * S, H * S))
    shade = Image.new('RGBA', im.size, (6, 34, 44, 0)); shade.putalpha(soft); im.alpha_composite(shade)
    im.alpha_composite(paint(outer, (11, 58, 70), (8, 44, 58)))
    im.alpha_composite(paint(inner, *fill))
    if gloss is not None:
        g = Image.new('RGBA', im.size, (255, 255, 255, 0)); g.putalpha(gloss); im.alpha_composite(g)
    return im


face = letters()
outer = grow(face, 38 * S)
# the drop below the outline gives the word some weight
low = Image.new('L', face.size); low.paste(outer, (0, 11 * S)); outer = Image.fromarray(np.maximum(np.asarray(outer), np.asarray(low)))
soft = Image.new('L', face.size); soft.paste(outer, (0, 16 * S)); soft = soft.filter(ImageFilter.GaussianBlur(13 * S)).point(lambda v: int(v * .42))
# a thin light along the upper edge of every stroke
up = Image.new('L', face.size); up.paste(face, (3 * S, 7 * S))
edge = np.clip(np.asarray(face).astype(int) - np.asarray(up).astype(int), 0, 255).astype(np.uint8)
gloss = Image.fromarray(edge).filter(ImageFilter.GaussianBlur(1.6 * S)).point(lambda v: int(v * .75))

dry = row(((255, 255, 255), (255, 243, 219)), face, outer, soft, None)
wet = row(((86, 226, 208), (17, 134, 190)), face, outer, soft, gloss)
foam = Image.new('RGBA', face.size, (255, 255, 255, 0)); foam.putalpha(face)

# the line below the word
d = ImageDraw.Draw(dry); w2 = ImageDraw.Draw(wet)
small = ImageFont.truetype(BOLD, 50 * S)
text = 'TIDE ISLAND'; gap = 17 * S
wide = sum(small.getlength(c) + gap for c in text) - gap
for im in (dry, wet):
    line = Image.new('L', im.size); dd = ImageDraw.Draw(line); x = (W * S - wide) / 2
    for c in text:
        dd.text((x, 634 * S), c, font=small, fill=255, anchor='lm'); x += small.getlength(c) + gap
    halo = grow(line, 15 * S); back = Image.new('RGBA', im.size, (8, 44, 58, 0)); back.putalpha(halo.point(lambda v: int(v * .95))); im.alpha_composite(back)
    ink = Image.new('RGBA', im.size, (255, 255, 255, 0)); ink.putalpha(line); im.alpha_composite(ink)

sheet = Image.new('RGBA', (W, H * 3))
for i, im in enumerate((dry, wet, foam)): sheet.paste(im.resize((W, H), Image.LANCZOS), (0, i * H))
sheet.save(ROOT / 'Content' / 'Island' / 'Title.png', optimize=True)
demo = Image.new('RGB', (W, H * 3), (110, 176, 110)); demo.paste(sheet, (0, 0), sheet); demo.save(ROOT / 'Saved' / 'title_demo.png')
print('title', sheet.size)
