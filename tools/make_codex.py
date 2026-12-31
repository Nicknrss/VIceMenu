"""Monta src/vice/codex_data.inc com os lugares e os códigos de cofre do VIce Codex, do mesmo autor (GPL-3.0).

    python -I tools/make_codex.py <pasta do vice-codex>

Os lugares vêm do Open GTA 6 Map e do gtadb.org (CC BY 4.0), pelo map.json do VIce Codex. Mudanças: só as categorias abaixo e
as coordenadas passadas de pixels para metros do jogo (x = 2px - 12288, y = 12288 - 2py), conta conferida em 365 pontos
que também estão nas listas do ViceHook: diferença mediana de 4 metros.
"""
import json, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
codex = pathlib.Path(sys.argv[1])
WANTED = """easteregg portal gang bank safe payday smash store fence kittylab weapon loot flamingo card scoop waink magazine underwater
playlist doubloon watch clothing package meteorite treasure bottle bookswap mural streetart vehicle meditation hoop stunt race drone range
arcade basejump fishing hunting bret leisure safehouse shop landmark""".split()
quote = lambda t: '"' + t.replace("\\", "\\\\").replace('"', '\\"') + '"'
data = json.loads((codex / "public/map/map.json").read_text(encoding="utf-8"))
text = lambda v: v if isinstance(v, str) else v.get("pt-BR") or v.get("en") or ""
names = {c["id"]: text(c["name"]) for c in data["categories"]}
out = ["// Gerado por tools/make_codex.py. Não edite à mão. Lugares: Open GTA 6 Map e gtadb.org, CC BY 4.0, adaptados.", "const CodexKind kCodexKinds[] = {"]
out += ["    {%s, %s}," % (quote(k), quote(names[k])) for k in WANTED]
out += ["};", "const CodexPlace kCodexPlaces[] = {"]
count = 0
for i, kind in enumerate(WANTED):
    for m in data["markers"]:
        name = text(m["name"]).strip()
        if m["category"] != kind or len(name) < 2: continue
        out.append("    {%d, %s, %.1ff, %.1ff}," % (i, quote(name), 2 * m["x"] - 12288, 12288 - 2 * m["y"]))
        count += 1
out.append("};")
source = (codex / "src/content/codes.ts").read_text(encoding="utf-8")
banks = dict(re.findall(r"const (BANK_\w) = '([\d ]+)'", source))
codes = []
for line in source.splitlines():
    m = re.match(r"\s*c\('(\w+)', (?:'((?:[^'\\]|\\.)*)'|\"([^\"]*)\"), (?:'((?:[^'\\]|\\.)*)'|\"([^\"]*)\"), (?:'([^']*)'|(BANK_\w))", line)
    if not m: continue
    name, area = (m[2] or m[3] or "").replace("\\'", "'"), (m[4] or m[5] or "").replace("\\'", "'")
    codes.append((name, area, m[6] or banks[m[7]]))
wrote = len(re.findall(r"^\s*c\('", source, re.M))
assert len(codes) == wrote, (len(codes), wrote)
out.append("const CodexCode kCodexCodes[] = {")
out += ["    {%s, %s, %s}," % tuple(map(quote, c)) for c in codes]
out.append("};")
(ROOT / "src/vice/codex_data.inc").write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
print(count, "lugares,", len(codes), "códigos")
