"""Monta src/game/catalogs.inc: peças de carroceria, roupas, objetos, animações, lugares, animais e rádios.

    python -I tools/make_catalogs.py <pasta do gta6-hash-database> <pasta menu do ViceHook>

Fontes, as duas MIT: gta6-hash-database (Copyright (c) 2026 NotHGM) e as listas do ViceHook. A escolha, os grupos e os
textos são deste projeto. Modelos só entram se a chave do nome estiver na lista de modelos do jogo.
"""
import collections, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
db, hook = map(pathlib.Path, sys.argv[1:3])
M = 0xFFFFFFFFFFFFFFFF


def joaat(text):
    h = 0
    for c in text.lower().encode():
        h = (h + c) & 0xFFFFFFFF
        h = (h + (h << 10)) & 0xFFFFFFFF
        h ^= h >> 6
    h = (h + (h << 3)) & 0xFFFFFFFF
    h ^= h >> 11
    return (h + (h << 15)) & 0xFFFFFFFF


def key64(name):  # metade baixa do MurmurHash3 x64_128, semente 0
    data = name.lower().encode()
    a, b, h1, h2 = 0x87C37B91114253D5, 0x4CF5AD432745937F, 0, 0
    rot = lambda v, r: ((v << r) | (v >> (64 - r))) & M
    whole = len(data) // 16 * 16
    for i in range(0, whole, 16):
        k1, k2 = (int.from_bytes(data[i + j:i + j + 8], "little") for j in (0, 8))
        h1 ^= rot(k1 * a & M, 31) * b & M
        h1 = ((rot(h1, 27) + h2) * 5 + 0x52DCE729) & M
        h2 ^= rot(k2 * b & M, 33) * a & M
        h2 = ((rot(h2, 31) + h1) * 5 + 0x38495AB5) & M
    tail = data[whole:]
    if len(tail) > 8: h2 ^= rot(int.from_bytes(tail[8:], "little") * b & M, 33) * a & M
    if tail: h1 ^= rot(int.from_bytes(tail[:8], "little") * a & M, 31) * b & M
    h1 ^= len(data); h2 ^= len(data)
    h1 = (h1 + h2) & M; h2 = (h2 + h1) & M

    def mix(k):
        k = (k ^ k >> 33) * 0xFF51AFD7ED558CCD & M
        k = (k ^ k >> 33) * 0xC4CEB9FE1A85EC53 & M
        return k ^ k >> 33
    return (mix(h1) + mix(h2)) & M


quote = lambda t: '"' + t.replace("\\", "\\\\").replace('"', '\\"') + '"'
spawn = (hook / "spawnlist.h").read_text(encoding="utf-8")
known = {n.lower(): int(k, 16) for n, k in re.findall(r'\{"([^"]+)", 0x([0-9A-F]{16})ull\}', spawn)}
assert key64("prop_am_bench_03a") == known["prop_am_bench_03a"]
lists = (ROOT / "src/game/model_lists.inc").read_text(encoding="utf-8")
out = ["// Gerado por tools/make_catalogs.py. Não edite à mão.",
       "// Nomes do gta6-hash-database (MIT, Copyright (c) 2026 NotHGM) e das listas do ViceHook (MIT)."]


def table(name, rows):
    out.append(f"const CatalogEntry {name}[] = {{")
    out.extend("    {%s, %s, %s}," % (quote(g), quote(n), quote(i)) for g, n, i in rows)
    out.append("};")
    print(name, len(rows))


def pretty(words):
    return " ".join(w.capitalize() if i == 0 else w for i, w in enumerate(words))


# --- Peças de carroceria: grupo = modelo do veículo
PART = {"roof": "Roof", "spoiler": "Spoiler", "bumr": "Rear bumper", "bumf": "Front bumper", "exhaust": "Exhaust", "exhausts": "Exhaust",
        "splitter": "Splitter", "diffuser": "Diffuser", "intakes": "Intakes", "tb": "Truck bed", "truckbed": "Truck bed", "bonnet": "Hood",
        "bullbar": "Bull bar", "mudguard": "Mudguard", "towbar": "Tow bar", "towing": "Tow bar", "skidplate": "Skid plate", "induction": "Induction",
        "lights": "Lights", "wheeliebar": "Wheelie bar", "sprocket": "Sprocket", "fuel": "Fuel tank", "aerial": "Antenna", "fairing": "Fairing",
        "sumpguard": "Sump guard", "forks": "Forks", "int": "Interior", "seat": "Seat", "windshield": "Windshield", "handlebars": "Handlebars",
        "sissybar": "Sissy bar", "frame": "Frame", "drag": "Drag", "nplate": "License plate", "skirt": "Side skirts", "scoop": "Scoop",
        "whaletail": "Whale tail", "snorkel": "Snorkel", "sidestep": "Side step", "boot": "Trunk", "sunshade": "Sunshade"}
STYLE = {"offr": "off-road", "histr": "street racing", "hiend": "high-end", "hrmu": "hot rod", "mu": "muscle", "retro": "retro", "derby": "derby",
         "allbk": "black", "att": "", "uni": "", "sml": "small", "med": "medium", "lrg": "large", "mnt": "mount", "acc": "accessory"}
models = set(re.findall(r'\{\d+, "([a-z0-9_]+)"', lists))
names = set()
for folder in ("community", "community-sixmics", "save", "game", "traffic"):
    for file in (db / "data" / folder).glob("*.tsv"):
        names.update(re.findall(r"\bvehiclemod_[a-z0-9_]+", file.read_text(encoding="utf-8")))
parts = []
for full in names:
    model, *rest = full[len("vehiclemod_"):].split("_")
    if model == "cmn" and rest and rest[0] == "stwheel": rest, model = rest[1:], "*"; kind = "Steering wheel"
    elif model in models and rest and rest[0] in PART: kind = PART[rest.pop(0)]
    else: continue
    words = [w for w in (STYLE.get(w, w) for w in rest) if w]
    parts.append((model, (kind + " " + " ".join(words)).strip(), full[len("vehiclemod_"):]))
table("kBodyParts", sorted(parts))

# --- Roupas: grupo = tipo; o id é o nome do item
KIND = [("shoes|boots", "Shoes"), ("hat|helmet|beanie|visor", "Hats"), ("shades|glasses|goggles", "Glasses"), ("fingernails", "Nails"),
        ("tshirt|tanktop|shirtcrop", "T-shirts and tops"), ("shirt|blouse", "Shirts"), ("sweat|hoodie|sweater", "Sweatshirts and hoodies"),
        ("jacket|coat|vest|gilet|armor", "Jackets and vests"), ("pants|leggings", "Pants"), ("shorts", "Shorts"), ("skirt", "Skirts"),
        ("dress|jumpsuit|romper|coverall", "Dresses and jumpsuits"), ("bra|undies|swimsuit|bodysuit|socks|tights|stockings", "Underwear and swimwear"),
        ("mask|bandana|balaclava", "Masks"), ("gloves", "Gloves"), ("bag|backpack|purse", "Bags"),
        ("earring|necklace|ring|bracelet|watch|chain|piercing", "Jewelry and watches")]
seen, clothes = set(), []
for line in (db / "data/save/items.tsv").read_text(encoding="utf-8").splitlines()[1:]:
    cells = line.split("\t")
    p = cells[1].split("_")
    if p[0] != "garment" or not cells[3] or len(p) < 4 or int(cells[0], 16) != joaat(cells[1]): continue
    group = next((g for r, g in KIND if re.match(r, p[2])), "Other")
    who = {"m": "men", "f": "women"}.get(p[3][:1])
    if who and (group, who, cells[3]) not in seen:
        seen.add((group, who, cells[3]))
        clothes.append((f"{group}|{who}", cells[3], cells[1]))
table("kClothes", sorted(clothes))

# --- Objetos: só um de cada desenho, dos tipos que servem para montar alguma coisa
PROPS = {"Furniture": "chair table sofa bench bed desk cabinet shelf lounger parasol pool", "Barriers and fences": "barrier fence gate bollard racing",
         "Boxes and containers": "box crate container barrel pallet bin dumpster bucket trolley cart", "Lights": "light streetlight trafficlight walllight ceilinglight pathlight festoonlight",
         "Street and signs": "sign flag flagpole atm mailbox utilitypole headstone statue target", "Machines and sound": "speaker tv aircon turntable antenna tank crane",
         "Vehicles and wrecks": "wreck scrap boat trailer car buoy dock", "Leisure": "inflatable golf trophy beach fire punching toy telescope", "Buildings": "house roof garden plant woodpile"}
kinds = {t: g for g, ts in PROPS.items() for t in ts.split()}
props = []
for name in known:
    p = name.split("_")
    if name.startswith("prop_am_") and p[2] in kinds and re.search(r"_\d\da$", name) and not re.search(r"_(dmg|lod|proxy|frag)", name):
        props.append((kinds[p[2]], pretty(p[2:]), name))
table("kProps", sorted(props))

# --- Animações: a primeira de cada pasta
clips = (hook / "cliplist.h").read_text(encoding="utf-8")
titles = {n: t for t, n in re.findall(r'\{"([A-Za-z ]+)", (kClips\d), \d+\}', clips)}
rows = []
for table_name, body in re.findall(r"inline const ClipDict (kClips\d)\[\] = \{(.*?)\n\};", clips, re.S):
    if titles[table_name] == "Scenario loops": continue  # quase cinco mil, sem nome que diga o que são
    for folder, inside in re.findall(r'\{"([^"]+)", "([^"]+)"\}', body):
        clip = inside.split("|")[0]
        if re.search(r"enter|exit|react|trans", folder): continue
        label = " ".join(w for w in re.split(r"[@_]", folder) if w not in ("ambient", "scenarios", "base", "idles", "world", "human"))
        rows.append((titles[table_name], pretty(label.split()), folder + "|" + clip))
table("kClips", sorted(rows))

# --- Lugares
PLACES = {"gas station": "Gas stations", "property": "Properties", "City or town": "Cities and towns", "Neighbourhood": "Neighborhoods"}
source = (hook / "placelist.h").read_text(encoding="utf-8")
kind_names = re.findall(r'"([^"]+)"', re.search(r"kPlaceKinds\[\] = \{(.*?)\}", source).group(1))
rows = []
for name, kind, named, water, x, y in re.findall(r'\{"((?:[^"\\]|\\.)*)", (?:nullptr|"[^"]*"), (\d+), (true|false), (true|false), 0x\w+, ([-\d.]+)f, ([-\d.]+)f\}', source):
    kind = kind_names[int(kind)]
    if kind not in PLACES or water == "true" or (kind[0].isupper() and named == "false"): continue
    rows.append((PLACES[kind], name.replace(", " + kind, ""), f"{x} {y}"))
number = lambda t: [int(p) if p.isdigit() else p for p in re.split(r"(\d+)", t)]
rows.sort(key=lambda r: (r[0], number(r[1])))
table("kMapPlaces", rows)

# --- Animais: das listas de modelos do jogo
rows = []
for title, ref in re.findall(r'\{"Animals: ([^"]+)", (kM\d+), \d+\}', spawn):
    body = re.search(r"SpawnModel " + ref + r"\[\] = \{(.*?)\n\};", spawn, re.S).group(1)
    for name in re.findall(r'\{"([^"]+)",', body):
        words = [w for w in name.split("_")[1:] if w not in ("00", "01")]
        rows.append((title.capitalize(), pretty(words), name))
table("kAnimalModels", sorted(rows))

rows = [("", c[1], c[0]) for c in (l.split("\t") for l in (db / "data/radio/stations.tsv").read_text(encoding="utf-8").splitlines()[1:]) if c[0].startswith("radio_")]
table("kStations", sorted(rows))
(ROOT / "src/game/catalogs.inc").write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")

# Confere os modelos escritos à mão nas páginas.
for file in ("people.cpp", "workshop.cpp"):
    for name in re.findall(r'"((?:a_c|cr[abcfmr]|prop_am|s_m)_[a-z0-9_]+)"', (ROOT / "src/pages" / file).read_text(encoding="utf-8")):
        if key64(name) not in known.values(): print("NÃO EXISTE NO JOGO:", file, name)
for name in re.findall(r'"((?:cs|a|s|g|u|player)_[a-z0-9_]+)"', lists) + re.findall(r'\{\d+, "([a-z0-9_]+)"', lists):
    if key64(name) not in known.values(): print("NÃO EXISTE NO JOGO: model_lists.inc", name)
