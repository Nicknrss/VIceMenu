"""Desenha a faixa do título e o ícone do VIceMenu. Tudo é traçado aqui, sem fonte nem imagem de terceiros.

Uso: python tools/make_art.py   (precisa do Pillow)
"""
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
S = 3  # desenha maior e reduz, para as bordas ficarem lisas

PLUM, NIGHT = (74, 27, 79), (26, 13, 38)
PINK, ORANGE, GOLD = (255, 92, 147), (255, 158, 94), (255, 214, 140)
CREAM, CYAN, INK = (246, 237, 243), (90, 209, 224), (22, 9, 30)


def mix(a, b, t):
    return tuple(round(x + (y - x) * max(0, min(1, t))) for x, y in zip(a, b))


def ramp(size, stops, vertical=True):
    """Degradê com paradas [(0..1, cor), ...]."""
    w, h = size
    n = h if vertical else w
    line = Image.new("RGB", (1, n) if vertical else (n, 1))
    for i in range(n):
        t = i / max(n - 1, 1)
        for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
            if t <= t1:
                line.putpixel((0, i) if vertical else (i, 0), mix(c0, c1, (t - t0) / (t1 - t0)))
                break
    return line.resize(size)


def stroke(draw, points, width, end_width=None):
    """Linha de pontas redondas, que pode afinar."""
    end_width = width if end_width is None else end_width
    total = len(points) - 1
    for i, ((x0, y0), (x1, y1)) in enumerate(zip(points, points[1:])):
        steps = max(1, int(math.hypot(x1 - x0, y1 - y0) / 1.5))
        for s in range(steps + 1):
            t = (i + s / steps) / total
            r = (width + (end_width - width) * t) / 2
            x, y = x0 + (x1 - x0) * s / steps, y0 + (y1 - y0) * s / steps
            draw.ellipse((x - r, y - r, x + r, y + r), fill=255)


def arc(cx, cy, rx, ry, start, end, n=40):
    return [(cx + rx * math.cos(math.radians(start + (end - start) * i / n)),
             cy + ry * math.sin(math.radians(start + (end - start) * i / n))) for i in range(n + 1)]


# Letras em caixa de altura 1, com a origem na linha de base. (traços, avanço)
X = 0.68  # altura das minúsculas
R = X / 2
LETTERS = {
    "V": ([[(0, -1), (0.36, 0), (0.72, -1)]], 0.90),
    "I": ([[(0.06, -1), (0.06, 0)]], 0.30),
    "c": ([arc(R, -R, R, R, -48, -312)], 0.82),
    "e": ([[(0.02, -R), (X, -R)] + arc(R, -R, R, R, 0, -312)], 0.94),
    "M": ([[(0, 0), (0.08, -1), (0.45, -0.32), (0.82, -1), (0.90, 0)]], 1.10),
    "n": ([[(0, -X), (0, 0)], [(0, -R)] + arc(0.28, -X + 0.28, 0.28, 0.28, 180, 360) + [(0.56, 0)]], 0.84),
    "u": ([[(0, -X)] + arc(0.28, -0.28, 0.28, 0.28, 180, 0) + [(0.56, -X)], [(0.56, -X), (0.56, 0)]], 0.70),
}


def word(size, text, x, baseline, height, weight, slant=0.14):
    mask = Image.new("L", size, 0)
    draw = ImageDraw.Draw(mask)
    for ch in text:
        strokes, advance = LETTERS[ch]
        for points in strokes:
            stroke(draw, [(x + px * height - py * height * slant, baseline + py * height) for px, py in points], weight)
        x += advance * height
    return mask, x


def sun(size, cx, cy, r, slits=5):
    mask = Image.new("L", size, 0)
    draw = ImageDraw.Draw(mask)
    draw.ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    for i in range(slits):
        t = i / slits
        y = cy + r * (0.12 + 0.86 * t)
        draw.rectangle((cx - r, y, cx + r, y + r * (0.035 + 0.075 * t)), fill=0)
    return mask


def palm(size, x, base, height, lean):
    mask = Image.new("L", size, 0)
    draw = ImageDraw.Draw(mask)
    top = (x + lean, base - height)
    trunk = [(x + lean * t ** 1.8, base - height * t) for t in [i / 20 for i in range(21)]]
    stroke(draw, trunk, height * 0.055, height * 0.03)
    for angle, length in [(-172, .46), (-148, .50), (-118, .40), (-78, .38), (-42, .47), (-10, .47), (18, .36), (162, .36)]:
        a = math.radians(angle)
        frond = []
        for i in range(15):
            t = i / 14
            frond.append((top[0] + math.cos(a) * height * length * t,
                          top[1] + math.sin(a) * height * length * t + height * 0.30 * t * t))
        stroke(draw, frond, height * 0.052, height * 0.008)
    return mask


def paste(image, color, mask, opacity=1.0):
    if opacity < 1:
        mask = mask.point(lambda v: round(v * opacity))
    image.paste(color, (0, 0), mask)


def header():
    w, h = 1408 * S, 320 * S
    size = (w, h)
    horizon = int(h * 0.80)
    image = ramp(size, [(0, PLUM), (0.8, (96, 34, 84)), (0.801, NIGHT), (1, NIGHT)])
    # O clarão do pôr do sol, só do lado direito
    glow = Image.new("L", size, 0)
    draw = ImageDraw.Draw(glow)
    cx, r = int(w * 0.815), int(h * 0.36)
    for i in range(60):
        k = 1 - i / 60
        draw.ellipse((cx - r * 4.2 * k, horizon - r * 2.7 * k, cx + r * 4.2 * k, horizon + r * 2.7 * k), fill=int(150 * (1 - k)))
    draw.rectangle((0, horizon, w, h), fill=0)
    paste(image, (232, 84, 118), glow)
    disc = sun(size, cx, int(h * 0.52), r)
    ImageDraw.Draw(disc).rectangle((0, horizon, w, h), fill=0)
    image.paste(ramp(size, [(0, GOLD), (0.25, GOLD), (0.5, ORANGE), (0.8, PINK), (1, PINK)]), (0, 0), disc)
    # Reflexo na água
    water = ImageDraw.Draw(image)
    for i in range(7):
        y = horizon + int((h - horizon) * (0.12 + i * 0.125))
        half = r * (1.05 - i * 0.10) * (0.75 if i % 2 else 1)
        water.rounded_rectangle((cx - half, y, cx + half, y + 2.2 * S), 1.1 * S, fill=mix(ORANGE, PLUM, 0.15 + i * 0.09))
    water.rectangle((0, horizon, w, horizon + 1.6 * S), fill=mix(CYAN, PLUM, 0.35))
    for x, height, lean in [(0.928, 0.60, 0.016), (0.970, 0.44, -0.008)]:
        paste(image, INK, palm(size, w * x, horizon + 2 * S, h * height, w * lean))
    # O nome: "VI" no degradê do sol, o resto claro
    base, tall, weight = int(h * 0.70), h * 0.40, h * 0.066
    first, x = word(size, "VI", w * 0.045, base, tall, weight)
    rest, _ = word(size, "ceMenu", x, base, tall, weight)
    shadow = ImageChops.offset(ImageChops.lighter(first, rest), 3 * S, 4 * S)
    paste(image, NIGHT, shadow, 0.75)
    image.paste(ramp(size, [(0, ORANGE), (0.28, ORANGE), (0.70, PINK), (1, PINK)]), (0, 0), first)
    paste(image, CREAM, rest)
    # Cantos de cima redondos (os do painel) e a base se dissolvendo no fundo dele
    radius = round(w * 0.036)
    shape = Image.new("L", size, 0)
    ImageDraw.Draw(shape).rounded_rectangle((0, 0, w - 1, h + radius * 2), radius, fill=255)
    fade = Image.new("L", (1, h))
    for y in range(h):
        fade.putpixel((0, y), 255 if y < h * 0.74 else round(255 * (1 - (y / h - 0.74) / 0.26)))
    image.putalpha(ImageChops.multiply(shape, fade.resize(size)))
    return image.resize((1408, 320), Image.LANCZOS)


def icons():
    """Ícones de traço, num quadro de 24 x 24."""
    circle = lambda x, y, r: arc(x, y, r, r, 0, 360, 48)
    star = [(12 + (9.2 if i % 2 == 0 else 4.0) * math.sin(math.pi * i / 5), 12.6 - (9.2 if i % 2 == 0 else 4.0) * math.cos(math.pi * i / 5)) for i in range(11)]
    ray = lambda a, r0, r1: [(12 + r0 * math.cos(a), 12 + r0 * math.sin(a)), (12 + r1 * math.cos(a), 12 + r1 * math.sin(a))]
    turn = [math.pi * i / 4 for i in range(8)]
    return {
        "player": [circle(12, 7.6, 4.1), arc(12, 21, 7.8, 6.6, 180, 360)],
        "wanted": [star],
        "money": [[(2.8, 6.4), (21.2, 6.4), (21.2, 17.6), (2.8, 17.6), (2.8, 6.4)], circle(12, 12, 2.7), [(6.2, 12), (6.21, 12)], [(17.8, 12), (17.81, 12)]],
        "profile": [[(12, 2.9), (19.6, 5.7), (19.6, 11.6), (18, 16), (12, 21.1), (6, 16), (4.4, 11.6), (4.4, 5.7), (12, 2.9)], [(8.6, 11.8), (11.2, 14.4), (15.6, 9.4)]],
        "vehicle": [[(3, 16.5), (3, 12.4), (5.2, 11.2), (7.4, 6.6), (16.6, 6.6), (18.8, 11.2), (21, 12.4), (21, 16.5), (3, 16.5)],
                    [(5.2, 11.2), (18.8, 11.2)], [(6, 16.5), (6, 19)], [(18, 16.5), (18, 19)]],
        "weapon": [circle(12, 12, 6.8)] + [ray(math.pi * i / 2, 4.2, 9.8) for i in range(4)] + [[(12, 12), (12.01, 12)]],
        "teleport": [arc(12, 9.8, 6.8, 6.8, 155, 385) + [(12, 21.2)] + [arc(12, 9.8, 6.8, 6.8, 155, 156)[0]], circle(12, 9.8, 2.4)],
        "world": [circle(12, 12, 4.4)] + [ray(a, 7.6, 9.8) for a in turn],
        "music": [circle(7, 17.6, 2.7), circle(17.2, 15.8, 2.7), [(9.7, 17.6), (9.7, 5.8), (19.9, 4), (19.9, 15.8)]],
        "settings": [[(3.5, 7), (12.6, 7)], [(18.4, 7), (20.5, 7)], circle(15.5, 7, 2.6), [(3.5, 17), (5.6, 17)], [(11.4, 17), (20.5, 17)], circle(8.5, 17, 2.6)],
        "about": [circle(12, 12, 9), [(12, 11.2), (12, 16.4)], [(12, 7.7), (12.01, 7.7)]],
    }


def draw_icon(strokes):
    k = 16
    mask = Image.new("L", (24 * k, 24 * k), 0)
    draw = ImageDraw.Draw(mask)
    for points in strokes:
        stroke(draw, [(x * k, y * k) for x, y in points], 1.9 * k)
    image = Image.new("RGBA", mask.size, (255, 255, 255, 0))
    image.putalpha(mask)
    return image.resize((48, 48), Image.LANCZOS)


def icon():
    """O sol com as persianas viradas em linhas de menu; a escolhida leva o cursor."""
    n = 256 * 4
    size = (n, n)
    image = ramp(size, [(0, (108, 38, 98)), (0.55, PLUM), (1, NIGHT)])
    disc = Image.new("L", size, 0)
    ImageDraw.Draw(disc).ellipse((n * .20, n * .13, n * .80, n * .73), fill=255)
    image.paste(ramp(size, [(0, GOLD), (0.18, GOLD), (0.45, ORANGE), (0.72, PINK), (1, PINK)]), (0, 0), disc)
    # O V do nome, vazado no sol
    v = Image.new("L", size, 0)
    stroke(ImageDraw.Draw(v), [(n * .335, n * .27), (n * .5, n * .60), (n * .665, n * .27)], n * .095)
    paste(image, NIGHT, v)
    draw = ImageDraw.Draw(image)
    for i, (color, left, right) in enumerate([(PINK, .16, .84), (mix(CREAM, PLUM, .35), .26, .74)]):
        y = n * (.755 + i * .105)
        draw.rounded_rectangle((n * left, y, n * right, y + n * .062), n * .031, fill=color)
    corner = Image.new("L", size, 0)
    ImageDraw.Draw(corner).rounded_rectangle((0, 0, n - 1, n - 1), n * .22, fill=255)
    image = image.convert("RGBA")
    image.putalpha(corner)
    return image.resize((256, 256), Image.LANCZOS)


if __name__ == "__main__":
    images = ROOT / "data" / "VIceMenu" / "images"
    images.mkdir(parents=True, exist_ok=True)
    header().save(images / "header.png", optimize=True)
    for name, strokes in icons().items():
        draw_icon(strokes).save(images / f"{name}.png", optimize=True)
    art = icon()
    (ROOT / "assets").mkdir(exist_ok=True)
    art.save(ROOT / "assets" / "vicemenu.png", optimize=True)
    art.save(ROOT / "assets" / "vicemenu.ico", sizes=[(s, s) for s in (16, 20, 24, 32, 40, 48, 64, 128, 256)])
