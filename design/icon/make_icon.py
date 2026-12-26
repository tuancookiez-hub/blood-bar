"""Draws the icon: a white bar that drips, on blood red. Small sizes get fewer and thicker parts.
python design/icon/make_icon.py"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

here = Path(__file__).resolve().parent
SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]
K = 4  # drawn on 1024, thought of as 256


def tile():
    column = Image.new("RGB", (1, 1024))
    top, low = (236, 38, 54), (150, 8, 24)
    for y in range(1024): column.putpixel((0, y), tuple(round(a + (b - a) * y / 1023) for a, b in zip(top, low)))
    mask = Image.new("L", (1024, 1024), 0)
    ImageDraw.Draw(mask).rounded_rectangle((16, 16, 1007, 1007), 57 * K, fill=255)
    out = Image.new("RGBA", (1024, 1024)); out.paste(column.resize((1024, 1024)), mask=mask)
    return out


def glyph(size):
    m = Image.new("L", (1024, 1024), 0); d = ImageDraw.Draw(m)
    r = lambda box, k: d.rounded_rectangle([v * K for v in box], k * K, fill=255)
    if size <= 24:
        r((36, 74, 220, 134), 30); r((56, 100, 92, 176), 18); r((146, 100, 184, 220), 19)
        soft = 5
    else:
        r((34, 74, 222, 130), 28); r((56, 100, 80, 164), 12); r((104, 100, 124, 146), 10); r((156, 100, 186, 210), 15)
        d.ellipse([v * K for v in (152, 182, 190, 220)], fill=255); d.ellipse([v * K for v in (53, 144, 83, 174)], fill=255)
        soft = 7
    # Blurred and cut again, the corners between bar and drops run together like liquid.
    return m.filter(ImageFilter.GaussianBlur(soft * K)).point(lambda v: max(0, min(255, (v - 116) * 11)))


def icon(size):
    out = tile(); out.paste((255, 255, 255, 255), mask=glyph(size))
    return out.resize((size, size), Image.Resampling.LANCZOS)


all_ = [icon(n) for n in SIZES]
all_[-1].save(here.parents[1] / "assets/bar.ico", sizes=[(n, n) for n in SIZES], append_images=all_[:-1])
sheet = Image.new("RGB", (900, 300), "#202020"); x = 16
for im in reversed(all_): sheet.paste(im, (x, 22), im); x += im.width + 14
sheet.save(here / "sheet.png")
