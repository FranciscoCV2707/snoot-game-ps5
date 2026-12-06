# PS5: paquete instalable con icono (fPKG frente a carpeta homebrew)

> **Fecha de verificación:** 2026-11-21 · **Tarea:** T-946
> **Documento padre:** [ps5-rutas.md](ps5-rutas.md) (cargadores y firmwares)

## 1. Conclusión

No hay PKG instalable de PS5 generable ni verificable sin hardware para un ELF nuevo: los
constructores libres existen, pero empaquetan una **carpeta homebrew ya preparada** y la
instalación solo se puede probar en una consola con jailbreak. La vía documentada y viva que
sí se genera y valida sin hardware es la **carpeta homebrew con icono** (`SNOT00001/` con
`eboot.bin`/`eboot.elf` + `sce_sys/icon0.png` + `sce_sys/param.json`), que `package.py` arma
desde el juego original y que sirve para websrv, Nativehbl, ProsperoStore, Itemzflow y
ShadowMountPlus (y como entrada de los constructores `.pkg`).

## 2. Formato carpeta homebrew (el que se genera)

```
SNOT00001/
├── eboot.bin            # ELF del juego (SMP y el catálogo piden .bin)
├── eboot.elf            # mismo ELF (websrv pide .elf)
└── sce_sys/
    ├── icon0.png        # PNG 512x512 (websrv, Nativehbl y ProsperoStore lo exigen así)
    └── param.json       # titleId, contentId, contentVersion... (SMP lo exige para registrar)
```

Copiar la carpeta a `/data/homebrew/` por FTP: websrv la lista con su icono en el carrusel,
Nativehbl la indexa (título desde `param.json`), ProsperoStore la instala/actualiza como
carpeta y ShadowMountPlus la registra. `param.json` ausente no rompe el índice (títulos
genéricos), pero SMP no registra sin él.

## 3. Identidad elegida

| Campo | Valor | Por qué |
|---|---|---|
| `titleId` | `SNOT00001` | 4 letras + 5 dígitos; 0/220 registros `SNOT*` en el catálogo el 2026-11-21; ya es nuestro dir en PS3 |
| `conceptId` | `00001` | los dígitos del title ID (boilerplate nativo) |
| `contentId` | `IV9999-SNOT00001_00-SNOOTGAME000000` | editor casero `IV9999` (el que usa websrv), no `UP9000` de Sony |
| `contentVersion` | `01.000.000` | primera versión, formato `NN.NNN.NNN` |
| `masterVersion` | `01.00` | base compatible |
| `applicationDrmType` | `free` | homebrew |
| `applicationCategoryType` | `0` | juego (como el loader de websrv) |
| `defaultLanguage` | `es-ES` | el juego solo está en español (D16), con `en-US` de reserva |

## 4. Herramientas `.pkg` libres (versión y licencia)

| Herramienta | Versión vista | Licencia | Qué hace |
|---|---|---|---|
| knutwurst/ps5-ultrapack | sin versión (app .NET de escritorio) | GPL-3.0 | arma `.pkg` instalables desde la carpeta; probado en 11.60 con kstuff-lite |
| rdmrocha/fpkg-cli | 0.6.9 ( Obliga a LibProsperoPkg 0.6.9) | sin licencia declarada (`null` en la API) | CLI macOS/Linux que arma debug FPKG desde carpeta o imagen, con verificación |
| drakmor/LibProsperoPkg | 0.6.9 (la que pide fpkg-cli) | GPL-3.0 | librería que usan las dos anteriores (ingeniería inversa de las herramientas de Sony) |
| pearlxcore/PS5PKGTool | releases con builder FPKG | (no verificada) | alternativa con empaquetado desde dump o imagen |

Por qué `package.py` no las invoca: piden descargas externas versionadas entre sí (fpkg-cli no corre
en Windows; ultrapack es GUI), y el `.pkg` resultante solo se instala y valida en una consola con
jailbreak (`Installing it needs a console that accepts one`). La carpeta que generamos es
exactamente su entrada documentada (`Any input can become a .pkg`).

## 5. Lanzadores que consumen la carpeta (versión y licencia)

| Lanzador | Licencia | Qué lee de la carpeta |
|---|---|---|
| ps5-payload-dev/websrv | GPL-3.0 | lista `/data/homebrew/*/` con `eboot.elf` o `homebrew.js`; muestra `sce_sys/icon0.png` |
| Rufidj/Nativehbl | GPL-3.0 | `eboot.elf`/`eboot.bin`/otros; título desde `param.json`; `icon0.png` y `snd0.ogg` opcionales |
| ProsperoStore + darkxex/ps5-homebrew-catalog | catálogo comunitario | solo acepta `.zip` de la carpeta; instala/actualiza carpetas |
| LightningMods/Itemzflow | GPL-3.0 | gestor e instalador de PKG; lanza lo instalado |
| drakmor/ShadowMountPlus | (ver repo) | registra carpetas con `eboot.bin` + `sce_sys/param.json` |

## 6. Lo que genera `package.py` y cómo se valida

`stage_app()` (nuevo en T-946): `SNOT00001/eboot.bin` y `eboot.elf` (mismos bytes del ELF),
`sce_sys/icon0.png` (512x512 RGBA desde `gui/window_icon.png` del original, D29) y
`sce_sys/param.json` (§3). Entra en `dist/ps5/` y en el zip determinista. `tests/test_ps5_package.py`
valida: icono 512x512, JSON con `titleId`, `eboot.*` iguales al ELF y determinismo byte a byte.
Sin consola no se valida ni instalación ni registro.

## 7. Fuentes (verificadas 2026-11-21)

1. Carpeta websrv: `ps5-payload-dev/websrv` (docs de homebrew + commit `e1f142e`, `assets/homebrew.js`).
2. `Rufidj/Nativehbl` (`HOMEBREW_FORMAT.md`: layout, `param.json` recomendado, licencia GPL-3.0 vía API).
3. `darkxex/ps5-homebrew-catalog` (`docs/artifact-formats.md`, `docs/metadata.md`, `docs/submitting.md`: solo `.zip`
   de la carpeta; `param.json` con `titleId`/`contentVersion`; API del catálogo: 0 `SNOT*` en 220 registros).
4. `kvaps/ProsperoWeb` (`docs/store-submission.md`: assets, `contentId IV9999`, SMP y catálogo).
5. `heydemoura/ps5-forwarder-format` (`SPEC.md` v1: esquema `param.json` de un tile).
6. `psdevwiki.com/ps5/Param.json` (campos `titleId`, `contentId`, `contentVersion`...).
7. `drakmor/ps5-native-app-boilerplate` (plantilla `PPSA99999`, campos mínimos de `param.json`).
8. Constructores: `knutwurst/ps5-ultrapack` (GPL-3.0, verificado en 11.60), `rdmrocha/fpkg-cli` 0.6.9
   (sin licencia declarada), `drakmor/LibProsperoPkg` (GPL-3.0 vía API), `pearlxcore/PS5PKGTool`.
9. Instalación: `etaHEN/etaHEN` (DPI en puertos 9090/12800, `sceAppInstUtilInstallByPackage`,
   `PS5 technical writeups/pkg-writeup.md`), `1nk1.github.io/ps5-bundle-autoloader` (SMP registra
   carpetas con `param.json`; Itemzflow instala PKG), `store.brewology.com/ps5/guides` (apps como
   carpetas en `/data/homebrew`, PKGs por DPI, ELFs por elfldr:9021).
10. Licencias vía API de GitHub (`/license` y campo `license` del repo): websrv, Nativehbl, Itemzflow,
    LibProsperoPkg = GPL-3.0; fpkg-cli = `null`.
