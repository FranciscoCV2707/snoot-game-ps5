"""Arma el paquete de entrega de PS5: ELF por red + carpeta homebrew con icono (T-923, T-946).

  dist/ps5/snoot_ps5.elf + dist/ps5/data/snoot/... + dist/ps5/LEEME.txt
  + dist/ps5/SNOT00001/ (eboot.bin, eboot.elf, sce_sys/icon0.png, sce_sys/param.json)
  + dist/ps5/SnootGame-PS5-homebrew.zip (zip determinista con lo anterior)

No hay PKG instalable generable sin hardware: la via documentada y viva es la carpeta homebrew
(``/data/homebrew/SNOT00001``), con icono para websrv/Itemzflow/Nativehbl/ProsperoStore y registro
en ShadowMountPlus. El formato, las herramientas .pkg y la identidad se detallan en
``docs/platforms/research/ps5-pkg.md``.
"""
from __future__ import annotations

import json
import os
import shutil
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from platforms.ps5 import build as ps5build  # noqa: E402
from tools.snoot_source.package import stage_runtime_data  # noqa: E402

OUT = ROOT / "build" / "ps5"
SOURCE_DATA = ROOT / "build" / "ps5-source" / "DATA"
DIST = ROOT / "dist" / "ps5"
STAGED_ELF = "snoot_ps5.elf"
ZIP_NAME = "SnootGame-PS5-homebrew.zip"
# Fecha fija como en tools/snoot_source/package.py: misma entrada, mismo hash.
ZIP_DATE = (2026, 1, 1, 0, 0, 0)

# Carpeta homebrew (docs/platforms/research/ps5-pkg.md): titulo libre en el catalogo
# (0/220 con prefijo SNOT el 2026-11-21); editor casero IV9999, no UP9000 de Sony.
TITLE_ID = "SNOT00001"
CONTENT_ID = f"IV9999-{TITLE_ID}_00-SNOOTGAME000000"
ICON_SIZE = (512, 512)
DEFAULT_GAME = Path(os.environ.get("SNOOT_SOURCE", r"E:/snoot/snootgame/game"))

PARAM_JSON = {
    "titleId": TITLE_ID,
    "conceptId": "00001",
    "contentId": CONTENT_ID,
    "contentVersion": "01.000.000",
    "masterVersion": "01.00",
    "applicationCategoryType": 0,
    "applicationDrmType": "free",
    "localizedParameters": {
        "defaultLanguage": "es-ES",
        "en-US": {"titleName": "Snoot Game"},
        "es-ES": {"titleName": "Snoot Game"},
    },
}

LEEME = """Snoot Game para PS5 (homebrew, sin PKG instalable): ELF + datos + carpeta con icono.

Contenido: snoot_ps5.elf, data/snoot/ (datos del juego), carpeta SNOT00001/ y este LEEME.
El ELF espera los datos en /data/snoot (partidas en /data/snoot/save).

Uso por red (PS5 con exploit activo, en la misma LAN que el PC):
1. Arranca elfldr en la PS5 (puerto TCP 9021).
2. Copia data/snoot a /data/snoot de la PS5 por FTP.
3. Envia el ELF: nc -q0 <IP_PS5> 9021 < snoot_ps5.elf
4. Log: klogsrv en TCP 3232.

Carpeta homebrew con icono (websrv, Nativehbl, ProsperoStore, Itemzflow):
1. Copia SNOT00001/ a /data/homebrew/ de la PS5 por FTP.
2. Aparece con icono y nombre (param.json); eboot.bin y eboot.elf son el mismo ELF.
3. ShadowMountPlus la registra; armar un .pkg instalable desde ella requiere
   ps5-ultrapack o fpkg-cli + LibProsperoPkg y una consola (ver ps5-pkg.md).

Firmwares: 3.00-4.51, 7.61-10.01 y 10.20-12.70 (vectores recientes en curso).
Juego, arte y musica: Cavemanon y colaboradores. Port no oficial: Pako Tako.
"""


# Textos de licencia que exige docs/licencias.md al distribuir (T-901, T-992).
AGPL_TEXT = "GNU Affero General Public License Version Three.txt"
CC_TEXT = "CC-BY-SA-4.0.txt"
# Bibliotecas enlazadas en el ELF de PS5 (Makefile LDFLAGS, Dockerfile) y su licencia (CREDITS.md).
LIB_NOTICES = """\
- SDL2 del port ps5-payload-dev (rama release-2.30.x-ps5, ee4c47d): zlib (ver aviso abajo).
- libogg y libvorbis (audio Ogg): BSD estilo Xiph (ver aviso abajo).
- ps5-payload-sdk (SDK de carga homebrew, enlace dinámico): licencia por verificar antes de
  publicar (github.com/ps5-payload-dev/sdk, docs/licencias.md).
- libsamplerate 0.2.2 (audio, estática en el ELF): licencia por verificar
  (docs/platforms/research/ps5-toolchain.md:47).
"""
ZLIB_NOTICE = (
    "Copyright (C) {years} Sam Lantinga <slouken@libsdl.org>\n"
    "  \n"
    "This software is provided 'as-is', without any express or implied\n"
    "warranty.  In no event will the authors be held liable for any damages\n"
    "arising from the use of this software.\n"
    "\n"
    "Permission is granted to anyone to use this software for any purpose,\n"
    "including commercial applications, and to alter it and redistribute it\n"
    "freely, subject to the following restrictions:\n"
    "  \n"
    "1. The origin of this software must not be misrepresented; you must not\n"
    "   claim that you wrote the original software. If you use this software\n"
    "   in a product, an acknowledgment in the product documentation would be\n"
    "   appreciated but is not required. \n"
    "2. Altered source versions must be plainly marked as such, and must not be\n"
    "   misrepresented as being the original software.\n"
    "3. This notice may not be removed or altered from any source distribution.\n"
)
XIPH_OGG_COPYING = """\
Copyright (c) 2002, Xiph.org Foundation

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

- Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.

- Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.

- Neither the name of the Xiph.org Foundation nor the names of its
contributors may be used to endorse or promote products derived from
this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
"""
XIPH_NOTICE = """\
libogg: BSD de 3 cláusulas, Copyright (c) 2002 Xiph.org Foundation (texto completo abajo).
libvorbis: licencia estilo BSD, (C) 1994-2001 Xiph.org Foundation (cabecera de vorbis/codec.h
de las imágenes de build); ver el COPYING del código fuente de libvorbis.
"""


def license_documents(game: Path, zlib_years: str, lib_notices: str) -> dict[str, str]:
    """Genera ``LICENCIAS.txt`` y ``CREDITOS.txt`` del paquete (docs/licencias.md, T-901).

    ``game`` es la carpeta del juego original (los textos AGPL/CC-BY-SA van en su
    carpeta madre, junto a ``game/``); ``CREDITS.md`` del repo aporta la atribución; ``zlib_years`` y ``lib_notices``
    cubren el SDL2 y las bibliotecas de cada consola.
    """
    agpl = (game.parent / AGPL_TEXT).read_text(encoding="utf-8")
    cc = (game.parent / CC_TEXT).read_text(encoding="utf-8")
    credits = (ROOT / "CREDITS.md").read_text(encoding="utf-8")
    licencias = f"""\
Snoot Game en consolas — licencias de distribución (port no oficial, sin afiliación con
Cavemanon, Sony, Nintendo, Microsoft ni los SDKs).
Código fuente del port (AGPL-3.0, obra derivada): se publica completo en un enlace junto a
cada descarga (docs/instalar.md, docs/licencias.md, PLAN.md sección 10).

== Port y juego: AGPL-3.0 (código) ==
Incluir el texto completo en el build y publicar el código fuente con los cambios realizados.

{agpl}\
== Recursos: CC-BY-SA 4.0 (guion, imágenes, audio, traducciones de Cavemanon y colaboradores) ==
Atribución a Cavemanon y a los autores del juego (título, autor).
Licencia: https://creativecommons.org/licenses/by-sa/4.0/
Cambios del port: resolución y paletas por consola, audio re-codificado, fuentes rasterizadas.
Los recursos nuevos o modificados heredan CC-BY-SA 4.0 (share-alike).
Audio de terceros con cláusula de atribución (Freesound.org, Sonniss GDC 2015-2017, imágenes de
stock): ver la lista del LICENSE del juego (CREDITS.md).

{cc}\
== Fuentes tipográficas ==
Noto Sans JP y Noto Sans Thai Looped (Google / Noto Project): SIL OFL 1.1
(notofonts.github.io); el texto de la OFL viaja pendiente (por verificar, T-901); respetar
los nombres reservados de la familia y no vender las fuentes sueltas.
FallingSky.otf (modificada por el juego): licencia por verificar, el juego no incluye archivo
de licencia (CREDITS.md).

== Bibliotecas enlazadas ==
{lib_notices}\
== SDL2 (zlib) ==
{ZLIB_NOTICE.format(years=zlib_years)}\
== libogg / libvorbis (BSD estilo Xiph) ==
{XIPH_OGG_COPYING}\
{XIPH_NOTICE}\
"""
    creditos = f"""\
Snoot Game en consolas — créditos (port no oficial)
Port no oficial del proyecto renpy-console-project a partir de Snoot Game de Cavemanon.
El código fuente completo del port se publica en un enlace junto a cada descarga.

{credits}\
"""
    return {"LICENCIAS.txt": licencias, "CREDITOS.txt": creditos}


def stage_tree(data: Path, elf: Path, dist: Path) -> Path:
    """Prepara ``dist/``: el ELF, ``data/snoot/`` sin pruebas ni partidas, y el LEEME."""
    if not elf.is_file():
        raise FileNotFoundError(elf)
    if not data.is_dir():
        raise FileNotFoundError(data)
    if dist.exists():
        shutil.rmtree(dist)
    dist.mkdir(parents=True)
    shutil.copy2(elf, dist / STAGED_ELF)
    staged_data = dist / "data" / "snoot"
    staged_data.mkdir(parents=True)
    stage_runtime_data(data, staged_data)
    (dist / "LEEME.txt").write_text(LEEME, encoding="utf-8", newline="\n")
    return dist


def _make_icon(window_icon_path: Path) -> Image.Image:
    """Icono 512x512 del juego original (``gui/window_icon.png``, ``config.window_icon`` en options.rpy)."""
    with Image.open(window_icon_path) as source:
        icon = source.convert("RGBA")
    scale = min(ICON_SIZE[0] / icon.width, ICON_SIZE[1] / icon.height)
    fitted = icon.resize((round(icon.width * scale), round(icon.height * scale)), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", ICON_SIZE, (0, 0, 0, 0))
    canvas.alpha_composite(fitted, ((ICON_SIZE[0] - fitted.width) // 2, (ICON_SIZE[1] - fitted.height) // 2))
    return canvas


def param_json_text() -> str:
    """Metadatos de la carpeta homebrew, con orden fijo y salto final (zip determinista)."""
    return json.dumps(PARAM_JSON, ensure_ascii=False, indent=2) + "\n"


def stage_app(elf: Path, game: Path, dist: Path) -> Path:
    """Prepara la carpeta homebrew ``SNOT00001/``: ELF como eboot, icono y param.json del juego original."""
    window_icon = game / "gui" / "window_icon.png"
    if not window_icon.is_file():
        raise FileNotFoundError(window_icon)
    app = dist / TITLE_ID
    if app.exists():
        shutil.rmtree(app)
    (app / "sce_sys").mkdir(parents=True)
    data = elf.read_bytes()
    (app / "eboot.bin").write_bytes(data)
    (app / "eboot.elf").write_bytes(data)
    _make_icon(window_icon).save(app / "sce_sys" / "icon0.png", format="PNG")
    (app / "sce_sys" / "param.json").write_text(param_json_text(), encoding="utf-8", newline="\n")
    return app


def write_zip(dist: Path, zip_path: Path) -> Path:
    """Escribe el zip determinista con el contenido de ``dist/`` (ordenado, fecha fija)."""
    names = sorted(
        p.relative_to(dist).as_posix() for p in dist.rglob("*") if p.is_file() and p != zip_path
    )
    with ZipFile(zip_path, "w", compression=ZIP_DEFLATED, compresslevel=6) as archive:
        for name in names:
            archive.writestr(ZipInfo(name, ZIP_DATE), (dist / name).read_bytes(),
                             compress_type=ZIP_DEFLATED)
    return zip_path


def package() -> Path:
    """Genera ``dist/ps5/SnootGame-PS5-homebrew.zip`` con build release, datos del perfil ps5 y carpeta homebrew."""
    elf = ps5build.build(trace=False)
    stage_tree(SOURCE_DATA, elf, DIST)
    for name, text in license_documents(DEFAULT_GAME, "1997-2025", LIB_NOTICES).items():
        (DIST / name).write_text(text, encoding="utf-8", newline="\n")

    stage_app(elf, DEFAULT_GAME, DIST)
    return write_zip(DIST, DIST / ZIP_NAME)


if __name__ == "__main__":
    print(package())
