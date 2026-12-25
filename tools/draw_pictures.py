"""Draws the pictures of this mod: the tool and its choices (assets/), the badge beside the name (data/icons/) and the banner of the README."""
from pathlib import Path
import math

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

SIZE, SCALE = 128, 8
WHITE, GREY = 255, 196
ROOT = Path(__file__).resolve().parents[1]
FONTS = Path("C:/Windows/Fonts")


def mask(draw):
    """A shape from a function that draws into a large picture, in units of the final picture."""
    big = Image.new("L", (SIZE * SCALE,) * 2)
    draw(ImageDraw.Draw(big))
    return big


def circle(d, x, y, r, fill=255): d.ellipse([(x - r) * SCALE, (y - r) * SCALE, (x + r) * SCALE, (y + r) * SCALE], fill=fill)
def shape(d, points, fill=255): d.polygon([(x * SCALE, y * SCALE) for x, y in points], fill=fill)
def box(d, x0, y0, x1, y1, r, fill=255): d.rounded_rectangle([x0 * SCALE, y0 * SCALE, x1 * SCALE, y1 * SCALE], radius=int(r * SCALE), fill=fill)


def line(d, points, width):
    d.line([(x * SCALE, y * SCALE) for x, y in points], fill=255, width=int(width * SCALE), joint="curve")
    for x, y in (points[0], points[-1]): circle(d, x, y, width / 2)


def moved(m, x, y):
    out = Image.new("L", m.size)
    out.paste(m, (int(x * SCALE), int(y * SCALE)))
    return out


class Picture:
    """White shapes with a light grey side, as on the buttons of the game."""
    def __init__(self): self.tone, self.alpha = Image.new("L", (SIZE * SCALE,) * 2, WHITE), Image.new("L", (SIZE * SCALE,) * 2)
    def add(self, m, tone=WHITE):
        self.tone.paste(tone, mask=m); self.alpha = ImageChops.lighter(self.alpha, m); return self
    def cut(self, m): self.alpha = ImageChops.subtract(self.alpha, m); return self
    def solid(self, m, x=6, y=-6):
        self.add(m, GREY); return self.add(ImageChops.multiply(m, moved(m, x, y)))
    def save(self, name):
        small = (SIZE, SIZE)
        tone, alpha = self.tone.resize(small, Image.LANCZOS), self.alpha.resize(small, Image.LANCZOS)
        Image.merge("RGBA", (tone, tone, tone, alpha)).save(ROOT / "assets" / f"{name}.png", optimize=True)


def crown(x, y, wide, high, grow=0.0):
    """A crown whose lower edge stands at y."""
    half = wide / 2
    def draw(d):
        points = [(x - half, y), (x - half - 3, y - high * .72), (x - half * .46, y - high * .38), (x, y - high), (x + half * .46, y - high * .38), (x + half + 3, y - high * .72), (x + half, y)]
        shape(d, points)
        if grow: line(d, points + points[:1], grow * 2)
        for px, py in (points[1], points[3], points[5]): circle(d, px, py, 4.6 + grow)
    return draw


def person(x, y, size, grow=0.0):
    """Head and shoulders; y is the lower edge."""
    def draw(d):
        circle(d, x, y - 48 * size, 17 * size + grow)
        top = y - 27 * size
        d.pieslice([(x - 32 * size - grow) * SCALE, (top - grow) * SCALE, (x + 32 * size + grow) * SCALE, (top + 60 * size + grow) * SCALE], 180, 360, fill=255)
    return draw


def pictures():
    Picture().solid(mask(person(64, 119, 1.12))).solid(mask(crown(64, 42, 40, 29)), 4, -4).save("gamemaster")
    # A flag at the goal of a walk
    flag = lambda d: (line(d, [(42, 24), (42, 100)], 9), shape(d, [(46, 22), (100, 40), (46, 62)]))
    goal = lambda d: d.ellipse([18 * SCALE, 92 * SCALE, 82 * SCALE, 114 * SCALE], fill=255)
    hole = lambda d: d.ellipse([28 * SCALE, 96.5 * SCALE, 72 * SCALE, 109.5 * SCALE], fill=255)
    Picture().add(mask(goal), GREY).cut(mask(hole)).solid(mask(flag), 5, -5).save("send")
    # A game pad for direct control
    pad = Picture().solid(mask(lambda d: (box(d, 18, 40, 110, 84, 22), circle(d, 32, 82, 17), circle(d, 96, 82, 17))))
    pad.cut(mask(lambda d: (box(d, 34, 50, 43, 76, 2), box(d, 25.5, 58.5, 51.5, 67.5, 2), circle(d, 91, 55, 5.4), circle(d, 91, 73, 5.4), circle(d, 81, 64, 5.4), circle(d, 101, 64, 5.4)))).save("play")
    # Two arrows in a circle for a character that decides on its own
    def turn(d):
        for start in (200, 20): d.arc([26 * SCALE, 26 * SCALE, 102 * SCALE, 102 * SCALE], start, start + 128, fill=255, width=12 * SCALE)
        for angle in (328, 148):
            a = math.radians(angle)
            x, y, tx, ty = 64 + math.cos(a) * 32, 64 + math.sin(a) * 32, -math.sin(a), math.cos(a)
            shape(d, [(x + tx * 24, y + ty * 24), (x + math.cos(a) * 18, y + math.sin(a) * 18), (x - math.cos(a) * 18, y - math.sin(a) * 18)])
    Picture().solid(mask(turn), 5, -5).save("free")
    # A door with an arrow
    door = Picture().solid(mask(lambda d: box(d, 24, 20, 76, 108, 7)), 6, -6).cut(mask(lambda d: box(d, 35, 31, 77, 97, 3)))
    door.solid(mask(lambda d: (line(d, [(52, 64), (88, 64)], 11), shape(d, [(84, 42), (112, 64), (84, 86)]))), 4, -4).save("leave")


def badge():
    """A golden shield with a crown and the letters GM, readable at a few pixels."""
    side = SIZE * SCALE
    def shield(grow):
        points = []
        for i in range(25): points.append((64 + math.cos(math.radians(i * 7.5)) * (50 + grow), 74 + math.sin(math.radians(i * 7.5)) * (42 + grow)))
        return mask(lambda d: (shape(d, [(14 - grow, 26 - grow), (114 + grow, 26 - grow), (114 + grow, 74), (14 - grow, 74)]), shape(d, points)))
    picture = Image.new("RGBA", (side, side))
    ramp = Image.new("RGB", (1, side))
    for y in range(side):
        t = min(max((y / side - .18) / .7, 0), 1)
        ramp.putpixel((0, y), tuple(int(a + (b - a) * t) for a, b in zip((255, 214, 92), (226, 126, 18))))
    gold = ramp.resize((side, side))
    edge = Image.new("RGB", (side, side), (74, 36, 8))
    picture.paste(edge, mask=shield(8))
    picture.paste(Image.new("RGB", (side, side), (255, 240, 176)), mask=shield(2))
    picture.paste(gold, mask=shield(-2))
    picture.paste(edge, mask=mask(crown(64, 31, 44, 20, 4)))
    picture.paste(Image.new("RGB", (side, side), (255, 232, 130)), mask=mask(crown(64, 31, 44, 20)))
    font = ImageFont.truetype(str(FONTS / "arialbd.ttf"), 50 * SCALE)
    ImageDraw.Draw(picture).text((64 * SCALE, 68 * SCALE), "GM", font=font, fill=(255, 255, 255), anchor="mm", stroke_width=5 * SCALE, stroke_fill=(74, 36, 8))
    out = ROOT / "data" / "icons" / "gamemaster.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    # Transparent pixels keep the dark edge colour, so the game draws no light seam around the badge.
    small = picture.resize((256, 256), Image.LANCZOS)
    below = Image.new("RGB", small.size, (74, 36, 8))
    below.paste(small.convert("RGB"), mask=small.getchannel("A").point(lambda a: 255 if a > 8 else 0))
    below.putalpha(small.getchannel("A"))
    # The game puts the middle of the picture closely beside the name. The free part on the right keeps the badge off the letters.
    wide = Image.new("RGBA", (512, 256), (74, 36, 8, 0))
    wide.paste(below, (64, 0))
    wide.save(out, optimize=True)
    return small


def banner(shield):
    wide, high = 1600, 500
    picture = Image.new("RGB", (wide, high))
    draw = ImageDraw.Draw(picture)
    for y in range(high):
        t = y / high
        draw.line([(0, y), (wide, y)], fill=tuple(int(a + (b - a) * t) for a, b in zip((32, 52, 92), (18, 26, 48))))
    glow = Image.new("L", (wide, high))
    ImageDraw.Draw(glow).ellipse([60, -20, 620, 540], fill=120)
    picture.paste((214, 140, 40), mask=glow.filter(ImageFilter.GaussianBlur(90)))
    big = shield.resize((360, 360), Image.LANCZOS)
    picture.paste(big, (160, 66), big)
    draw.text((600, 180), "Game Master", font=ImageFont.truetype(str(FONTS / "arialbd.ttf"), 124), fill=(255, 255, 255), anchor="lm")
    draw.text((606, 290), "Your own character in your MMORPG Tycoon 2 world", font=ImageFont.truetype(str(FONTS / "arialbd.ttf"), 38), fill=(255, 214, 92), anchor="lm")
    out = ROOT / "assets" / "brand" / "banner.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    picture.save(out, optimize=True)


def main():
    (ROOT / "assets").mkdir(exist_ok=True)
    pictures()
    banner(badge())
    print("info: 5 pictures, the badge and the banner in", ROOT)


if __name__ == "__main__": main()
