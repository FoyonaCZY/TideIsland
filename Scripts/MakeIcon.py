"""Application icon and splash screen, put together from the game's own renders.

    python MakeIcon.py                     Build/Windows/Application.ico
    python MakeIcon.py picture.png         and Content/Splash/Splash.bmp from a 16:9 picture of the island without interface
"""
import math
import re
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
SIZE = 1024


def atlas(name, columns):
    image = Image.open(ROOT / f'Content/Island/{name}.png').convert('RGBA')
    cell = image.width // columns

    def take(index, height):
        x, y = index % columns * cell, index // columns * cell
        part = image.crop((x, y, x + cell, y + cell))
        part = part.crop(part.getchannel('A').getbbox())
        return part.resize((round(part.width * height / part.height), height), Image.LANCZOS)
    return take


def kinds():
    text = (ROOT / 'Source/TideIsland/IslandData.h').read_text(encoding='utf-8-sig')
    body = re.search(r'enum[^{]*\{([^}]*\bJuiceBar\b[^}]*)\}', text).group(1)
    return [x.split('=')[0].strip() for x in re.sub(r'//.*', '', body).split(',') if x.strip()]


def mix(a, b, k):
    return tuple(round(a[i] + (b[i] - a[i]) * k) for i in range(3)) + (255,)


def picture(small):
    """The small one leaves out what a few pixels cannot show."""
    image = Image.new('RGBA', (SIZE, SIZE))
    draw = ImageDraw.Draw(image)
    horizon = SIZE * (.66 if small else .62)
    for y in range(SIZE):
        draw.line((0, y, SIZE, y), fill=mix((72, 190, 238), (196, 240, 246), y / horizon) if y < horizon else mix((38, 178, 190), (10, 112, 146), (y - horizon) / (SIZE - horizon)))
    icons, houses, names = atlas('Icons', 8), atlas('Buildings3', 7), kinds()
    if small:
        sun = icons(0, 400)
        image.alpha_composite(sun, (600, 40))
        draw.ellipse((60, 640, 964, 960), fill=(250, 230, 180, 255))
        draw.ellipse((130, 616, 894, 860), fill=(122, 206, 84, 255))
        tower = houses(names.index('Beacon'), 1180)
        image.alpha_composite(tower.crop((0, 0, tower.width, 880)), (400 - tower.width // 2 + 30, 40))
    else:
        image.alpha_composite(icons(0, 316), (668, 58))
        glow = Image.new('RGBA', (SIZE, SIZE))
        ImageDraw.Draw(glow).ellipse((40, 600, 984, 960), fill=(126, 226, 224, 150))
        image.alpha_composite(glow.filter(ImageFilter.GaussianBlur(10)))
        for box, tint in (((92, 622, 932, 900), (244, 222, 170)), ((92, 606, 932, 872), (252, 236, 192)), ((160, 598, 864, 812), (108, 196, 74)), ((160, 588, 864, 790), (134, 216, 92))):
            draw.ellipse(box, fill=tint + (255,))
        shade = Image.new('RGBA', (SIZE, SIZE))
        ImageDraw.Draw(shade).ellipse((330, 668, 800, 770), fill=(30, 80, 50, 110))
        image.alpha_composite(shade.filter(ImageFilter.GaussianBlur(14)))
        tower = houses(names.index('Beacon'), 690)
        image.alpha_composite(tower, (SIZE // 2 - tower.width // 2 + 20, 70))
        image.alpha_composite(icons(19, 290), (150, 470))
        image.alpha_composite(houses(names.index('JuiceBar'), 300), (620, 540))
    front = Image.new('RGBA', (SIZE, SIZE))
    pen = ImageDraw.Draw(front)
    for y, tint in ((866 if small else 880, (255, 255, 255, 240)), (896 if small else 894, (30, 160, 182, 255))):
        pen.polygon([(x, y + 16 * math.sin(x / SIZE * math.tau * (2 if small else 3) + .6)) for x in range(0, SIZE + 1, 8)] + [(SIZE, SIZE), (0, SIZE)], fill=tint)
    image.alpha_composite(front)
    corner = Image.new('L', (SIZE * 2, SIZE * 2))
    ImageDraw.Draw(corner).rounded_rectangle((16, 16, SIZE * 2 - 17, SIZE * 2 - 17), 440, fill=255)
    image.putalpha(ImageChops.multiply(image.getchannel('A'), corner.resize((SIZE, SIZE), Image.LANCZOS)))
    return image


def splash(source):
    """What Windows shows while the engine starts: the island and its name."""
    image = Image.open(source).convert('RGB').resize((720, 405), Image.LANCZOS).convert('RGBA')
    shade = Image.new('L', (720, 1))
    shade.putdata([round(150 * max(0, 1 - x / 470) ** 1.2) for x in range(720)])
    image.alpha_composite(Image.merge('RGBA', [Image.new('L', (720, 405), v) for v in (10, 46, 66)] + [shade.resize((720, 405))]))
    names = Image.open(ROOT / 'Content/Island/Title.png').convert('RGBA')
    name = names.crop((0, 0, names.width, names.height // 3))
    name = name.crop(name.getchannel('A').getbbox())
    name = name.resize((330, round(name.height * 330 / name.width)), Image.LANCZOS)
    image.alpha_composite(name, (34, 34))
    target = ROOT / 'Content/Splash/Splash.bmp'
    target.parent.mkdir(parents=True, exist_ok=True)
    image.convert('RGB').save(target)
    print(target, target.stat().st_size, 'bytes')


if __name__ == '__main__':
    big, little = picture(False), picture(True)
    sizes = [256, 128, 96, 64, 48, 40, 32, 24, 20, 16]
    frames = [(big if s >= 64 else little).resize((s, s), Image.LANCZOS) for s in sizes]
    target = ROOT / 'Build/Windows/Application.ico'
    target.parent.mkdir(parents=True, exist_ok=True)
    frames[0].save(target, sizes=[(s, s) for s in sizes], append_images=frames[1:])
    print(target, target.stat().st_size, 'bytes', Image.open(target).info.get('sizes'))
    if len(sys.argv) > 1:
        splash(sys.argv[1])
