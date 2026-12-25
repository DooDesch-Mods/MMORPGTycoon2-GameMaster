"""Draws the GM badge beside the name (data/icons/gamemaster.png) in the shape and the orange of the game's own buttons."""
from pathlib import Path

from PIL import Image, ImageDraw

SIZE, SCALE = 256, 8
ORANGE, WHITE = (190, 122, 21), (255, 255, 255)
EDGE, CUT = 8, 44  # free margin and the cut corners of a button
TOP, BOTTOM, STROKE = 76, 180, 23
OUT = Path(__file__).resolve().parents[1] / "data" / "icons" / "gamemaster.png"


def draw():
    big = Image.new("RGBA", (SIZE * SCALE,) * 2, (*ORANGE, 0))
    d = ImageDraw.Draw(big)
    def shape(points, fill): d.polygon([(x * SCALE, y * SCALE) for x, y in points], fill=(*fill, 255))
    low, high = EDGE, SIZE - EDGE
    shape([(low, low), (high - CUT, low), (high, low + CUT), (high, high), (low + CUT, high), (low, high - CUT)], ORANGE)
    # G: a square stroke with cut corners, like the letters of the game
    a, b, s, c = 28, 112, STROKE, 14
    middle = (TOP + BOTTOM) / 2
    shape([(a + c, TOP), (b, TOP), (b, TOP + s), (a + s + 6, TOP + s), (a + s, TOP + s + 6), (a + s, BOTTOM - s - 6), (a + s + 6, BOTTOM - s), (b - s, BOTTOM - s),
           (b - s, middle + s * .55), (b - s - 17, middle + s * .55), (b - s - 17, middle - s * .4), (b, middle - s * .4), (b, BOTTOM), (a + c, BOTTOM), (a, BOTTOM - c), (a, TOP + c)], WHITE)
    # M
    a, b = 130, 228
    center = (a + b) / 2
    shape([(a, BOTTOM), (a, TOP), (a + s + 3, TOP), (center, TOP + 50), (b - s - 3, TOP), (b, TOP), (b, BOTTOM), (b - s, BOTTOM), (b - s, TOP + 42), (center + 8, TOP + 84), (center - 8, TOP + 84), (a + s, TOP + 42), (a + s, BOTTOM)], WHITE)
    # Transparent pixels keep the orange, so the game draws no light seam around the badge.
    return big.resize((SIZE, SIZE), Image.LANCZOS)


if __name__ == "__main__":
    OUT.parent.mkdir(parents=True, exist_ok=True)
    draw().save(OUT, optimize=True)
    print("info: badge in", OUT)
