"""Compila Snoot para PS5 con ps5-payload-sdk y SDL2 en Docker: snoot_ps5.elf (T-896).

Reutiliza la imagen de T-881 (SDK + SDL2 + samplerate fijados por commit); aqui solo se
compila el motor + backend SDL con datos --profile ps5 (D29). Sin emulador ni ejecucion:
el objetivo es que compile y enlace.
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from platforms.sdl import build as sdlbuild  # noqa: E402  (view_flags/presentation_flags: una sola tabla)
from tools.snoot_source.__main__ import data_is_fresh  # noqa: E402

PLATFORM = ROOT / "platforms" / "ps5"
OUT = ROOT / "build" / "ps5"
IMAGE = "snoot-ps5-toolchain"
SDK_COMMIT = "4122b714c7e7a9449d403812b9d640bf7a55af3f"
SDL_COMMIT = "ee4c47dc0d617b3bc8f35108f9956baf228a1322"
SAMPLERATE_COMMIT = "b9c20b93660c3683fda12e3c2a01f0021bf96c56"
OG_COMMIT = "e1774cd77f471443541596e09078e78fdc342e4f"
VORBIS_COMMIT = "0657aee69dec8508a0011f47f3b69d7538e9d262"
ELF = "snoot_ps5.elf"
SOURCE_OUT = ROOT / "build" / "ps5-source"


def ensure_image() -> None:
    """Construye la imagen del toolchain (T-881); con capas en cache es inmediato."""
    subprocess.run(
        [
            "docker", "build", "-t", IMAGE,
            "--build-arg", f"SDK_COMMIT={SDK_COMMIT}",
            "--build-arg", f"SDL_COMMIT={SDL_COMMIT}",
            "--build-arg", f"SAMPLERATE_COMMIT={SAMPLERATE_COMMIT}",
            "--build-arg", f"OG_COMMIT={OG_COMMIT}",
            "--build-arg", f"VORBIS_COMMIT={VORBIS_COMMIT}",
            "-f", str(PLATFORM / "Dockerfile"), str(PLATFORM),
        ],
        cwd=ROOT,
        check=True,
    )


def ensure_source_data(profile: str = "ps5") -> Path:
    """Genera (si falta) los datos del perfil ``ps5`` desde el juego original en ``build/ps5-source/``.

    La fuente es siempre el juego original via tools/snoot_source (regla D29): nunca el disco de PS1.
    """
    data_dir = SOURCE_OUT / "DATA"
    game = Path(os.environ.get("SNOOT_SOURCE", r"E:/snoot/snootgame/game"))
    if data_is_fresh(SOURCE_OUT, profile, game):
        return data_dir
    subprocess.run(
        [sys.executable, "-m", "tools.snoot_source", "--game", str(game), "--out", str(SOURCE_OUT),
         "--profile", profile],
        cwd=ROOT,
        check=True,
    )
    if not data_dir.is_dir():
        raise RuntimeError(f"no se generaron los datos del perfil {profile} en {data_dir}")
    return data_dir


def docker_sh(script: str) -> str:
    result = subprocess.run(
        ["docker", "run", "--rm", "--entrypoint", "/bin/bash", "-v", f"{ROOT.as_posix()}:/src",
         "-w", "/src/build/ps5", IMAGE, "-c", script],
        cwd=ROOT,
        check=True,
        capture_output=True,
        text=True,
    )
    return result.stdout


def build(trace: bool = False) -> Path:
    out = OUT
    generated = out / "generated"
    generated.mkdir(parents=True, exist_ok=True)
    config = generated / "game_config.h"
    text = (
        '#pragma once\n#define VN_SEEN_BYTES 2048\n#define VN_SAVE_TITLE "SNOOT GAME"\n'
        '#define VN_SAVE_PREFIX "BASLUS-99999SNOOT"\n#define VN_SAVE_MAGIC "SNS1"\n'
    )
    # Solo si cambia: con dependencias de headers, reescribirlo recompilaria todo en cada build
    if not config.is_file() or config.read_text(encoding="utf-8") != text:
        config.write_text(text, encoding="utf-8", newline="\n")
    # Los objetos van por modo (obj/ u obj-trace/); el ELF se reenlaza siempre para no mezclar modos
    (out / ELF).unlink(missing_ok=True)
    ensure_image()
    ensure_source_data()
    make_cmd = "make -f /src/platforms/ps5/Makefile"
    if trace:
        make_cmd += " VN_TRACE=1"
    flags = sdlbuild.view_flags("ps5") + sdlbuild.presentation_flags("ps5")
    if flags:
        # El make va dentro de bash -c: sin comillas, make recibe cada -D como opcion suya y muere con "invalid option"
        make_cmd += " EXTRA_CFLAGS='" + " ".join(flags) + "'"
    # make no compara CFLAGS para decidir que recompilar: sin limpiar, los objetos se quedan con la vista
    # del perfil anterior aunque el perfil ps5 pida 1920x1080.
    if sdlbuild.flags_changed(out, [*(["-DVN_TRACE"] if trace else []), *flags]):
        for objdir in ("obj", "obj-trace"):
            shutil.rmtree(out / objdir, ignore_errors=True)
    docker_sh(make_cmd)
    target = out / ELF
    if not target.is_file():
        raise RuntimeError(f"el build no dejo {target}")
    print(docker_sh(f"file {ELF} && /usr/lib/llvm-18/bin/llvm-readelf -h -d {ELF}").strip())
    return target


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--trace", action="store_true")
    args = parser.parse_args()
    print(build(args.trace))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
