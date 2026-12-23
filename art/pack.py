"""Makes app/art from the renders: a large picture with its shadow, and a small one for lists. Usage: python pack.py folder-with-renders"""
import sys
from pathlib import Path
from PIL import Image, ImageFilter

HERE, SRC = Path(__file__).resolve().parent.parent / "app" / "art", Path(sys.argv[1])
HERE.mkdir(exist_ok=True)
for name in "mic stack bubble coil flag pencil page clip deck".split():
    im = Image.open(SRC / f"{name}.png").convert("RGBA")
    im = im.crop(im.getbbox())
    k = 400 / max(im.size)
    big = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    if name not in ("page", "clip", "deck"):
        sheet, at = Image.new("RGBA", (512, 512)), ((512 - big.width) // 2, (512 - big.height) // 2 - 18)
        shade = Image.new("RGBA", (512, 512))
        shade.paste((40, 16, 24, 105), (at[0], at[1] + 34), big.getchannel("A"))
        sheet = shade.filter(ImageFilter.GaussianBlur(20))
        sheet.alpha_composite(big, at)
        sheet.save(HERE / f"{name}.png", optimize=True)
    k = 116 / max(im.size)
    small, icon = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS), Image.new("RGBA", (128, 128))
    icon.alpha_composite(small, ((128 - small.width) // 2, (128 - small.height) // 2))
    icon.save(HERE / f"{name}-small.png", optimize=True)
