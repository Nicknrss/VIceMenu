"""Monta as imagens do README em docs/images: as telas de build/shots.exe sobre um fundo desenhado aqui. Sem arte do jogo.

    python tools/make_shots.py <telas do shots.exe> <fundo.png>
"""
import pathlib, sys
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
shots, backdrop = map(pathlib.Path, sys.argv[1:3])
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
for file in sorted(out.glob("*.webp")):
    print(file.name, file.stat().st_size // 1024, "KB")
