"""Combine selected captures into one small PNG and print it as base64, so the evidence is readable from the job log."""
import base64, io, pathlib
from PIL import Image, ImageDraw

names = [
    ("no protection", "plain_popup_none__control__dxgi"),
    ("WDA_MONITOR", "plain_popup_MONITOR_dxgi"),
    ("WDA_EXCLUDEFROMCAPTURE", "plain_popup_EXCLUDE_dxgi"),
    ("excluded, then hidden and shown", "GDI__hidden__shown__nothing_else_EXCLUDE_dxgi"),
]
sheet = Image.new("RGB", (2 * 420, 2 * 340), "white")
draw = ImageDraw.Draw(sheet)
for i, (label, name) in enumerate(names):
    path = pathlib.Path("shots") / f"{name}.bmp"
    x, y = (i % 2) * 420 + 10, (i // 2) * 340 + 24
    draw.text((x, y - 16), label, fill="black")
    if path.exists():
        sheet.paste(Image.open(path).convert("RGB").resize((400, 300)), (x, y))
    draw.rectangle((x - 1, y - 1, x + 400, y + 300), outline="gray")
sheet = sheet.quantize(32)
buf = io.BytesIO()
sheet.save(buf, "PNG")
print("SHEET", base64.b64encode(buf.getvalue()).decode())

# The app's own interface, captured with protection switched off.
for name in ("ui_idle", "ui_playing", "ui_font", "ui_opacity", "ui_pace", "ui_look", "ui_locked", "ui_write_empty", "ui_write_report", "ui_write_text", "ui_points", "ui_duplicated", "leak_during_run", "app_LEAK_editor"):
    path = pathlib.Path("shots") / f"{name}.bmp"
    if path.exists():
        image = Image.open(path).convert("RGB")
        buf = io.BytesIO()
        image.crop((0, 0, image.width, image.height if name.startswith("leak") else 330)).quantize(256).save(buf, "PNG", optimize=True)
        print("UI", name, base64.b64encode(buf.getvalue()).decode())

for path in sorted(pathlib.Path("shots").glob("share_*.png")) + sorted(pathlib.Path("shots").glob("obs_*.png")):
    buf = io.BytesIO(); image = Image.open(path).convert("RGB"); image.crop((0, 0, image.width, 400)).quantize(64).save(buf, "PNG", optimize=True)
    print("UI", path.stem, base64.b64encode(buf.getvalue()).decode())
