"""Gera src/game/part_lists.inc: rodas, película, neon e peças de desempenho, das tabelas do ViceHook (MIT).
   python -I tools/make_parts.py <spawnlist.h> <perflist.h>"""
import pathlib, re, sys

looks, perf = (pathlib.Path(p).read_text(encoding="utf-8") for p in sys.argv[1:3])

def ids(text, name):
    return re.findall(r"0x[0-9A-Fa-f]{8}", re.search(name + r"\[\] = \{(.*?)\};", text).group(1))

def names(text, name):
    return re.findall(r'"(?:[^"\\]|\\.)*"|nullptr', re.search(name + r"\[\] = \{(.*?)\};", text).group(1))

out = ["// Gerado por tools/make_parts.py a partir das tabelas do ViceHook (MIT). Não edite."]
for title, slot in (("kRims", "5fbd8e4d"), ("kTints", "8fa5bfc6"), ("kNeons", "e709e2d2")):
    pairs = [(i, n) for i, n in zip(ids(looks, "kLook" + slot), names(looks, "kLookName" + slot)) if n != "nullptr"]
    if title == "kRims": pairs.sort(key=lambda p: p[1].lower())
    out.append(f"constexpr PartModel {title}[] = {{" + ", ".join("{%s, %s}" % (i, n) for i, n in pairs) + "};")
for title, slot, count in (("kEngines", "1324c9da", 44), ("kGearboxes", "03bc4fb4", 3), ("kSuspensions", "e6de018f", 60)):
    found = ids(perf, "kPerf" + slot)
    assert len(found) == count, (title, len(found))
    out.append(f"constexpr uint32_t {title}[] = {{" + ", ".join(found) + "};")
pathlib.Path(__file__).parent.parent.joinpath("src/game/part_lists.inc").write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
