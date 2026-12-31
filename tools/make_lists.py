"""Monta src/game/model_lists.inc: os personagens e veículos que o menu oferece.

    python tools/make_lists.py <pasta do gta6-hash-database>

Fonte: https://github.com/NotHGM/gta6-hash-database (MIT, Copyright (c) 2026 NotHGM). Daqui saem só nomes de modelo,
nome de exibição, marca e página do compêndio. A escolha, os grupos e os textos são deste projeto. Cada nome é
conferido contra o hash que a tabela do jogo guarda.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Na ordem de vehicleGroups(), em src/game/models.cpp.
GROUPS = ["Supercars", "Sports", "Muscle Cars", "Coupes", "Sedans", "SUVs", "Pickups", "Vans", "Bikes",
          "Utility", "Trucks", "Emergency", "Military", "Aircraft", "Watercraft", "Trailers"]
# O que o compêndio do jogo não classifica.
EXTRA = {
    "Trucks": "airbus benson biff brigade bulldozer bus2 coach crane dump flatdeck guardiantx2 hauler mb210 mule packer "
              "phantom3 rubble spreader sprayer stockade tankercar tiptruck tractor2 wastelander",
    "Emergency": "ambulance ambulance2 coastguard firetruk2 polmav riot",
    "Military": "apc buzzard cargobob lazer rhino valkyrie",
    "Trailers": "baletrailer quadtrailer trailerboats2",
    "Muscle Cars": "dominatorbuggy",
    "SUVs": "bandito bfinjection4 marshall patriot3",
    "Pickups": "bison4 ridgway",
    "Vans": "voyager",
    "Sports": "iota",
    "Bikes": "blast dzy200 dzy80 outlaw pulsebike wheelchair",
    "Watercraft": "inflatableflamingo seacab",
}
KNOWN = [("cs_hitman", "Niko Bellic (The Hitman)"), ("cs_brian_heder", "Brian Heder"), ("cs_vicki", "Vicki"),
         ("cs_cal", "Cal Hampton"), ("cs_boobie_ike", "Boobie Ike"), ("cs_drequan", "Dre'Quan Priest"),
         ("cs_raul", "Raul Bautista"), ("cs_lori_heder", "Lori Heder"),
         ("cs_nastydimez_baelux", "Bae-Luxe"), ("cs_nastydimez_roxyrashad", "Roxy"),
         ("cs_roman_olson", "Roman Olson"), ("cs_jimmy_de_santa", "Jimmy De Santa"),
         ("cs_phil_cassidy", "Phil Cassidy"), ("cs_kent_paul", "Kent Paul"),
         ("cs_mister_mangrove", "Mister Mangrove"), ("cs_lorena_caminos", "Lorena Caminos"),
         ("player_story000_00", "Lucia"), ("player_story000_01", "Jason")]
# Sem nome que diga quem é, ou fora de lugar numa lista de escolher.
SKIP = re.compile(r"cs_(null|dwnply|dick_pic|kat_baby|y_valet_svr|tal_.*|party_exassist)")


def joaat(text):
    h = 0
    for c in text.encode():
        h = (h + c) & 0xFFFFFFFF
        h = (h + (h << 10)) & 0xFFFFFFFF
        h ^= h >> 6
    h = (h + (h << 3)) & 0xFFFFFFFF
    h ^= h >> 11
    return (h + (h << 15)) & 0xFFFFFFFF


def rows(path):
    lines = path.read_text(encoding="utf-8").splitlines()
    head = lines[0].split("\t")
    for line in lines[1:]:
        yield dict(zip(head, line.split("\t")))


def quote(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def vehicles(db):
    page = {r["model"]: r["page"] for r in rows(db / "data/save/vehicle_compendium.tsv")}
    for group, models in EXTRA.items():
        page.update({m: group for m in models.split()})
    found = {}
    for r in rows(db / "data/game/vehicles.tsv"):
        model, name = r["model"], r["display_name"].strip()
        if model not in page or not name or model == "sandking_4dr":  # só tem as peças; o carro não está no jogo
            continue
        assert int(r["model_hash"], 16) == joaat(model), model
        found[model] = [GROUPS.index(page[model]), name, r["make"].strip()]
    missing = {m for v in EXTRA.values() for m in v.split()} - set(found)
    assert not missing, missing
    names = [tuple(v[:2]) for v in found.values()]
    for v in found.values():
        if names.count(tuple(v[:2])) > 1:
            v[1] += f" ({v[2]})"
    return sorted(((g, n, m, model) for model, (g, n, m) in found.items()),
                  key=lambda v: (v[0], re.sub(r"^'\d\d ", "", v[1]).casefold(), v[1]))


def people(db):
    game = {int(r["hash"], 16) for r in rows(db / "data/game/game_data.tsv") if r["kind"] == "ped"}
    story, street = set(), set()
    for path in sorted((db / "data/community").glob("hashes_?.tsv")):
        for line in path.read_text(encoding="utf-8").splitlines()[1:]:
            value, names, sources = line.split("\t")[:3]
            if int(value, 16) not in game or not {"game-files", "ahmed605"} & set(sources.split(",")):
                continue
            for name in {n.strip().lower() for n in names.split(" | ")}:
                if joaat(name) != int(value, 16):
                    continue
                if name.startswith("cs_") and not SKIP.fullmatch(name):
                    story.add(name)
                elif re.fullmatch(r"a_[fm]_\w+", name):
                    street.add(name)
    for model, _ in KNOWN:
        assert joaat(model) in game, model
    known = {m for m, _ in KNOWN}
    label = lambda m: " ".join(w.upper() if w in ("bj", "dj", "ej", "kd", "sj") else w.capitalize() for w in m[3:].split("_"))
    return sorted(((label(m), m) for m in story - known), key=lambda p: p[0].casefold()), sorted(street)


def main():
    db = Path(sys.argv[1])
    cars = vehicles(db)
    story, street = people(db)
    out = ["// Gerado por tools/make_lists.py. Não edite à mão.",
           "// Nomes de modelo do gta6-hash-database (MIT, Copyright (c) 2026 NotHGM).", "",
           "const VehicleModel kVehicles[] = {"]
    out += [f"    {{{g}, {quote(m)}, {quote(n)}, {quote(make)}}}," for g, n, make, m in cars]
    out += ["};", "", "const PersonModel kKnownPeople[] = {"]
    out += [f"    {{{quote(m)}, {quote(n)}}}," for m, n in KNOWN]
    out += ["};", "", "const PersonModel kStoryPeople[] = {"]
    out += [f"    {{{quote(m)}, {quote(n)}}}," for n, m in story]
    out += ["};", "", "const char* const kStreetPeople[] = {"]
    out += [f"    {quote(m)}," for m in street]
    out += ["};", ""]
    (ROOT / "src/game/model_lists.inc").write_text("\n".join(out), encoding="utf-8", newline="\n")
    print(len(cars), "veículos,", len(KNOWN) + len(story), "personagens,", len(street), "pedestres")
    for i, group in enumerate(GROUPS):
        print(f"  {group}: {sum(c[0] == i for c in cars)}")


main()
