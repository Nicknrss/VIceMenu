"""Monta as imagens do README em docs/images: as telas de build/shots.exe sobre um fundo desenhado aqui. Sem arte do jogo.

    python tools/make_shots.py <telas do shots.exe> <fundo.png> <tela do celular.png>
"""
import pathlib, sys
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
shots, backdrop, phone = map(pathlib.Path, sys.argv[1:4])
out = ROOT / "docs/images"
out.mkdir(parents=True, exist_ok=True)
scene = Image.open(backdrop).convert("RGBA")
for shot in sorted(shots.glob("*.png")):
    layer = Image.open(shot).convert("RGBA")
    if shot.stem == "main":
        Image.alpha_composite(scene, layer).convert("RGB").save(out / "menu.webp", quality=88, method=6)
        continue
    # Só o menu e um pouco da cena; os avisos ficam no outro canto e entram ao lado dele
    left = scene.crop((0, 0, 1060, 800))
    left.alpha_composite(layer.crop((0, 0, 1060, 800)))
    left.alpha_composite(layer.crop((1390, 30, 1890, 190)), (560, 30))
    left.convert("RGB").save(out / f"{shot.stem}.webp", quality=86, method=6)
card = scene.crop((430, 0, 1490, 800)).convert("RGBA")
screen = Image.open(phone).convert("RGBA").resize((430, 688), Image.LANCZOS)
frame = Image.new("RGBA", (462, 720), (0, 0, 0, 0))
ImageDraw.Draw(frame).rounded_rectangle((0, 0, 461, 719), 44, fill=(12, 9, 20, 255), outline=(107, 68, 112, 255), width=2)
mask = Image.new("L", screen.size, 0)
ImageDraw.Draw(mask).rounded_rectangle((0, 0, 429, 687), 30, fill=255)
frame.paste(screen, (16, 16), mask)
card.alpha_composite(frame, (299, 40))
card.convert("RGB").save(out / "phone.webp", quality=86, method=6)
for file in sorted(out.glob("*.webp")):
    print(file.name, file.stat().st_size // 1024, "KB")
