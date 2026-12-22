"""Draws the app icon in every size the package needs, and app/app.ico. Run it after changing the drawing: python package/icons.py"""
from pathlib import Path
from PIL import Image, ImageDraw

HERE = Path(__file__).parent
ASSETS = HERE / "assets"


def icon(size, pad=0.0):
    """A dark card with three lines of script; the middle one is the line being read."""
    s = max(size * 8, 512)
    im = Image.new("RGBA", (s, s))
    d = ImageDraw.Draw(im)
    a = s * pad
    u = s - 2 * a

    def bar(x0, y0, x1, y1, colour):
        d.rounded_rectangle([a + x0 * u, a + y0 * u, a + x1 * u, a + y1 * u], radius=(y1 - y0) * u / 2, fill=colour)

    d.rounded_rectangle([a, a, a + u - 1, a + u - 1], radius=u * .22, fill=(34, 37, 46, 255))
    small = size * (1 - 2 * pad) <= 24      # fine lines blur at this size, so draw fewer and thicker ones
    if small:
        bar(.20, .24, .80, .38, (171, 173, 178, 255))
        bar(.20, .62, .80, .78, (255, 196, 84, 255))
    else:
        bar(.20, .24, .72, .33, (160, 162, 168, 255))
        bar(.20, .44, .80, .56, (255, 196, 84, 255))
        bar(.20, .67, .60, .76, (160, 162, 168, 255))
    return im.resize((size, size), Image.LANCZOS)


def main():
    ASSETS.mkdir(exist_ok=True)
    for old in ASSETS.glob("*.png"):
        old.unlink()
    for scale in (100, 125, 150, 200, 400):
        for name, base, pad in (("Square44x44Logo", 44, 0), ("Square150x150Logo", 150, .25), ("StoreLogo", 50, 0)):
            icon(round(base * scale / 100), pad).save(ASSETS / f"{name}.scale-{scale}.png")
    for size in (16, 24, 32, 48, 256):
        for form in ("", "_altform-unplated", "_altform-lightunplated"):
            icon(size).save(ASSETS / f"Square44x44Logo.targetsize-{size}{form}.png")
    icon(256).save(HERE.parent / "app" / "app.ico", sizes=[(n, n) for n in (16, 24, 32, 48, 64, 256)], append_images=[icon(n) for n in (16, 24, 32, 48, 64)])
    (HERE / "store").mkdir(exist_ok=True)
    icon(300).save(HERE / "store" / "logo-300.png")


if __name__ == "__main__":
    main()
