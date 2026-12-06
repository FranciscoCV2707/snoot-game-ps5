"""Auditoria de los capitulos extra (x1..x10) en los datos ya generados de cada port (T-829, solo lectura).

Reproduce la lectura que hace el motor del bloque UI01 de `GAME.BIN` (`engine/app/main.c:305-330`) y compara cada
entrada con la lista original de `src/extra_chapters_menu.rpy`, su nombre en `tl/es`, las lineas del guion original y
las cadenas que realmente guarda el port. Comprueba ademas los dos requisitos que hacen que `x10` se vea: los bits de
`bonus_chapters` que emiten los 9 primeros extras y las 4 imagenes de final que el bytecode muestra
(`games/snoot/game.c:5-13`). No escribe nada.
"""
import argparse
import json
import re
import struct
from pathlib import Path

from tools.snoot_source.config import GAME
from tools.snoot_source.tables import spanish_strings
from tools.snoot_source.vnb import Chapter, TextTable

# Arbol de datos generado por cada port (solo lectura; rutas documentadas en T-829).
PORTS = {
    "psp": Path("E:/Dev/renpy-console-project/build/psp-data"),
    "source-psp": Path("E:/Dev/renpy-console-project/build/source-psp"),
    "vita": Path("E:/Dev/renpy-console-project/build/vita-source"),
    "ps2": Path("E:/Dev/renpy-console-project/build/ps2-source"),
    "ps3": Path("E:/Dev/renpy-console-wt/int-ps3/build/ps3-source"),
    "ps1": Path("E:/Dev/snoot-ps1/build/engine"),
}
DISPLAY_OPS = ("SCENE", "SHOW", "BACKGROUND", "MARK_SEEN")


def original_extras() -> list[tuple[str, str]]:
    """(titulo en ingles, etiqueta) de la lista del menu original, con la misma expresion que usa el generador."""
    text = (GAME / "src" / "extra_chapters_menu.rpy").read_text(encoding="utf-8-sig")
    return re.findall(r'_\("([^"]+)"\),\s*"(chapter_\w+)"', text)


def read_ui01(blob: bytes) -> tuple[list[tuple[int, int, str]], list[int]]:
    """UI01 completo: cuenta los nombres de capitulo, salta el contador de extras y recorre sus registros."""
    start = blob.index(b"UI01")
    endings = list(struct.unpack_from("<4H", blob, start + 8))
    p = start + 16
    names = struct.unpack_from("<H", blob, p)[0]
    p += 2
    for _ in range(names):
        p += 1 + blob[p]
    count = blob[p]
    p += 1
    extras = []
    for _ in range(count):
        chapter, offset = struct.unpack_from("<HI", blob, p)
        size = blob[p + 6]
        extras.append((chapter, offset, blob[p + 7:p + 7 + size].decode("utf-8")))
        p += 7 + size
    return extras, endings


def meta_of(base: Path) -> dict:
    """El meta.json del port, donde lo dejan los perfiles de consola o el compilador directo."""
    for candidate in (base / "compiled" / "meta.json", base / "meta.json"):
        if candidate.is_file():
            return json.loads(candidate.read_text(encoding="utf-8"))
    raise FileNotFoundError(f"no hay meta.json bajo {base}")


def chapter_file(base: Path, index: int) -> Path | None:
    for candidate in (base / "compiled" / "SCRIPT" / f"C{index:02d}.VNB", base / "DATA" / f"C{index:02d}.VNB"):
        if candidate.is_file():
            return candidate
    return None


def generated_strings(base: Path, meta: dict) -> dict[int, int]:
    """Cadenas que guarda cada capitulo generado: TEXT_ES.BIN si existe, si no el T##.TXT del DATA."""
    for candidate in (base / "compiled" / "TEXT_ES.BIN", base / "TEXT_ES.BIN"):
        if candidate.is_file():
            blocks = TextTable(candidate.read_bytes()).blocks
            return {c["index"]: len(blocks[c["index"]]) for c in meta["chapters"]}
    counts = {}
    for chapter in meta["chapters"]:
        path = base / "DATA" / f"T{chapter['index']:02d}.TXT"
        if path.is_file():
            counts[chapter["index"]] = struct.unpack_from("<H", path.read_bytes(), 0)[0]
    return counts


def walk_chapters(base: Path, meta: dict, indices: set[int] | None = None):
    """Recorre (indice, instrucciones) de los capitulos pedidos; si no, los que tienen VNB generado."""
    for chapter in meta["chapters"]:
        if indices is not None and chapter["index"] not in indices:
            continue
        path = chapter_file(base, chapter["index"])
        if path is not None:
            yield chapter["index"], Chapter(path.read_bytes(), path.name).walk()


def source_stats(name: str) -> tuple[int, int]:
    """(lineas del .rpy original, cadenas traducidas en tl/es) del guion de un capitulo."""
    original = GAME / "script" / name
    if not original.is_file():
        return 0, 0
    total = len(original.read_text(encoding="utf-8").splitlines())
    translated = GAME / "tl" / "es" / "script" / name
    blocks = len(re.findall(r"^translate es ", translated.read_text(encoding="utf-8"), re.MULTILINE)) \
        if translated.is_file() else 0
    return total, blocks


def report(port: str, base: Path, scan_all: bool) -> None:
    print(f"\n### {port}: {base}")
    game_bin = base / "GAME.BIN" if (base / "GAME.BIN").is_file() else base / "DATA" / "GAME.BIN"
    if not game_bin.is_file():
        print(f"  FALTA GAME.BIN (buscado en {game_bin})")
        return
    extras, endings = read_ui01(game_bin.read_bytes())
    es = spanish_strings()
    wanted = [es.get(title, title) for title, _ in original_extras()]
    orden = "correcto" if [e[2] for e in extras] == wanted else f"DISTINTO: {[e[2] for e in extras]}"
    print(f"  extras en UI01: {len(extras)}; orden {orden}")
    try:
        meta = meta_of(base)
    except FileNotFoundError as exc:
        print(f"  {exc}; se listan los registros crudos del UI01")
        for i, (chapter, offset, name) in enumerate(extras, 1):
            print(f"  x{i:<2} cap={chapter:3} off={offset:5} {name!r}")
        return
    counts = generated_strings(base, meta)
    names = {c["index"]: c["name"] for c in meta["chapters"]}
    bits: dict[int, list[int]] = {}
    shown: dict[int, int] = {}
    extras_only = {meta["entries"][label]["chapter"] for _, label in original_extras()}
    for index, walk in walk_chapters(base, meta, None if scan_all else extras_only):
        for _, op, args in walk:
            if op == "UNLOCK_BONUS":
                bits.setdefault(index, []).append(args["n"])
            elif op in DISPLAY_OPS and args.get("image") in endings:
                shown[args["image"]] = shown.get(args["image"], 0) + 1
    for i, (title, label) in enumerate(original_extras(), 1):
        want_name = es.get(title, title)
        entry = meta["entries"].get(label, {})
        got = extras[i - 1] if i <= len(extras) and extras[i - 1][2] == want_name else None
        problems = []
        if got is None:
            problems.append("NO ESTA en la posicion esperada de UI01")
            chapter, offset, name = -1, -1, "(ausente)"
        else:
            chapter, offset, name = got
            if entry.get("chapter") != chapter:
                problems.append(f"capitulo {chapter} != entries {entry.get('chapter')}")
            if entry.get("offset", 0) != offset:
                problems.append(f"offset {offset} != entries {entry.get('offset')}")
        total, translated = source_stats(names.get(chapter, "")) if chapter in names else (0, 0)
        stored = counts.get(chapter, 0)
        if got is not None and not stored:
            problems.append("sin texto generado")
        tail = f"  <-- {'; '.join(problems)}" if problems else ""
        print(f"  x{i:<2} cap={chapter:3} off={offset:5} guardado={stored:5} traducidas={translated:5} "
              f"lineas={total:5} bonus={bits.get(chapter, [])} {name!r}{tail}")
    unlocked = sorted({bit for _, label in original_extras()[:9]
                       for bit in bits.get(meta["entries"][label]["chapter"], [])})
    missing = sorted(set(range(9)) - set(unlocked))
    coverage = [shown.get(image, 0) for image in endings] if scan_all else "sin escanear (usa --finales)"
    print(f"  bonus_chapters: bits {unlocked}, faltan {missing}; imagenes de final {endings} veces_mostradas "
          f"{coverage}")
    print("  x10 aparece en el menu solo con los 4 finales vistos y los 9 bits de bonus "
          "(la misma regla del original, src/extra_chapters_menu.rpy:48-65)")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ports", nargs="*", default=sorted(PORTS), help="puertos a inspeccionar")
    parser.add_argument("--finales", action="store_true", help="recorrer todos los capitulos para contar cada "
                        "imagen de final mostrada (lento: todos los VNB del port)")
    args = parser.parse_args()
    print(f"Original {GAME / 'src' / 'extra_chapters_menu.rpy'}: {len(original_extras())} extras")
    for title, label in original_extras():
        print(f"  {label:12} {title!r} -> {spanish_strings().get(title, '(sin traduccion)')!r}")
    for name in args.ports:
        report(name, PORTS[name], args.finales)


if __name__ == "__main__":
    main()
