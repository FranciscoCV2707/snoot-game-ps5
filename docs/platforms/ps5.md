# PS5 — Ruta nativa (ps5-payload-sdk + SDL2 de ps5-payload-dev)

> Estado: toolchain, SDL2, perfil `ps5`, laboratorio y carpeta homebrew con icono existen ya (T-881, T-882,
> T-883, T-885, T-946); falta probar en hardware real. Lo pendiente se marca con su tarea.
> Investigación de base: `docs/platforms/research/ps5.md` y `ps5-rutas.md` (reports/T-880.md, verificación web al
> 2026-11-21), más `ps5-toolchain.md` (T-881), `ps5-sdl.md` (T-882) y `ps5-pkg.md` (T-946).

## Ruta elegida

- **Ruta A — nativa:** ELF `x86_64` compilado con `ps5-payload-sdk` más la bifurcación `SDL2` de
  `ps5-payload-dev` (rama `release-2.30.x-ps5`), que soporta video, audio y mando DualSense sobre Prospero OS
  (docs/platforms/research/ps5.md:1-2).
- **Ruta B descartada:** retrocompatibilidad con el FPKG de PS4; el proyecto no depende del port de PS4
  (docs/platforms/research/ps5-rutas.md:1).
- **Regla de datos (D29):** los datos salen exclusivamente del juego original de Ren'Py
  (`E:\snoot\snootgame\game`) vía `tools/snoot_source --profile ps5`; nunca del port de PS1 ni de PS4
  (docs/platforms/research/ps5-rutas.md:1).
- **Firmware más reciente posible hoy:** `10.20–12.70` mediante vectores userland recientes (*LuaCore* / *SWRR*
  con cargadores/HEN como etaHEN), con parches experimentales en curso hacia `13.60` (sin confirmar). También
  valen `3.00–4.51` (WebKit / BD-JB) y `7.61–10.01` (cadenas browser/kernel como *Relapse*)
  (docs/platforms/research/ps5.md:4, ps5-rutas.md:2). Sin confirmar cobertura uniforme de SDL2 en firmwares
  > 10.01 (ps5-rutas.md:2).

## Fuente de datos (perfil `ps5`, T-883)

- El perfil `ps5` existe y **comparte los valores de `ps4`** sin duplicarlos: `tools/snoot_source/config.py:36`
  (`replace(PROFILES["ps4"], name="ps5")`) y `tools/assetpipe/profiles.py:127-129`; el CLI ya lo acepta
  (`tools/snoot_source/__main__.py:63`). Vista 1920×1080, texto 42, nombre 45 (reports/T-883.md, T-861.md).
- Generación desde el juego original (D29):

  ```sh
  E:/Dev/renpy-console-project/.venv/Scripts/python.exe -m tools.snoot_source --profile ps5 --out build/ps5-source
  ```

  `build/ps5-source/DATA`: medido al regenerar siguiendo esta guía (T-966): **1340 archivos, 1.538.307.796 bytes**
  (~1,43 GiB) — 1075 IMG (las 711 del fuente más el arte HD de menús), 107 OGG + 72 PCM, 40 VNB, 40 TXT, 3 BIN,
  2 json, 1 AUD; el `manifest.json` da profile=ps5, chapters=40, images=711, audio=179 y el FNT2 sale de 372
  glifos a 42/45 px (igual que ps4) (reports/T-883.md).
- El target PC acepta el perfil: `platforms/sdl/build.py:110-116` (`--profile ps5` → vista 1920×1080,
  `-DVN_NATIVE_AUDIO` y vorbis); pruebas en `tests/test_ps5_profile.py` (6 tests) (reports/T-883.md).
- **Verificado sin consola:** `VN_PROFILE=ps5 python -m tools.ctl run --target pc --scenario .../snoot-route-ruta-1.yaml`
  da `traces match` 7039/7039 SAY contra Ren'Py (reports/T-883.md).
- `ps5` ya está en `tools/ctl/snoot_map.PROFILES` (`snoot_map.py:20`, T-894), así que `ctl compare` lo acepta.
  Nota pendiente: chapter_x2 en PC+ps5 necesita el combo del menú de desarrollo, que solo existe con
  `VN_VITA_NATIVE_MENU` (reports/T-883.md).

## Toolchain (T-881)

- **Imagen Docker propia:** `platforms/ps5/Dockerfile` sobre `ubuntu:24.04` construye la imagen local
  `snoot-ps5-toolchain` (1,36 GB); no se usa ninguna imagen de terceros (la única de Docker Hub es arm64 y sin
  commits fijados) (reports/T-881.md, docs/platforms/research/ps5-toolchain.md).
- **SDK:** `ps5-payload-dev/sdk` @ `4122b714c7e7a9449d403812b9d640bf7a55af3f`, instalado en
  `/opt/ps5-payload-sdk`; compilador host Clang 18.1.3 con wrapper `prospero-clang`
  (`-target x86_64-sie-ps5`, enlace dinámico a `.sprx` del sistema) (reports/T-881.md).
- **SDL2:** `ps5-payload-dev/SDL` @ `ee4c47dc0d617b3bc8f35108f9956baf228a1322` (rama `release-2.30.x-ps5`, SDL
  2.30.12), más libsamplerate @ `b9c20b9`; todo fijado por commit y compilado en la imagen
  (`platforms/ps5/build.py:16-20`, reports/T-881.md).
- **ELF de prueba verificado:** el `Dockerfile` compila `/out/hello_ps5.elf` **dentro de la imagen** al hacer
  `docker build` (1.630.376 bytes, `NEEDED`
  libSceSystemService/VideoOut/AudioOut/Pad/.../libkernel_web/libSceLibcInternal), ventana 1920×1080 con
  rectángulo rojo y lectura del mando. **No sale a `build/ps5/`**: `build.py` solo deja ahí `snoot_ps5.elf`
  (comprobado siguiendo la guía paso a paso, T-966) (reports/T-881.md).
- Shim `platforms/ps5/compat.c` por los `wchar` que faltan en los stubs (`wcslcpy`/`wcslcat`/`wcscasecmp`/
  `wcsncasecmp`) (reports/T-881.md).
- **SDK oficial de Sony:** prohibido (NDA) (docs/platforms/research/ps5.md:2).
- PS5 es x86-64 little-endian como PS4: no aplican los arreglos de orden de bytes de PS3.

## Qué ofrece el SDL2 de PS5 a nuestro backend (T-882)

Inventario completo con archivo:línea del fork en `docs/platforms/research/ps5-sdl.md` (reports/T-882.md):

- **Video:** el único renderer es el **software** de SDL; framebuffer `ABGR8888` tileado por CPU a `sceVideoOut`,
  flip bloqueante y 1080p60 fijo; no hay driver GPU ni `src/render/ps5` (OpenGL es OSMesa por CPU).
- **Audio:** S16/F32, mono o estéreo, a **48000 Hz fijo** (SDL remuestrea nuestro 44100).
- **Mando:** DualSense con 17 botones, 6 ejes y 1 hat; **SELECT sin mapear** (iría al clic del panel táctil,
  botón 4); conexión tardía vía usuarios con sesión.
- Otros: pthread/timers unix; `exit` limpio solo desde el `main()` del fork (que no enlazamos).
- Bloque `__PROSPERO__` ya escrito en `sdl_target.h` por T-896 (`:426+`): vista 1920×1080, `RENDERER_FLAGS
  SDL_RENDERER_SOFTWARE`, `HAS_JOYSTICK 1`/`HAS_GAME_CONTROLLER 0`, caché 40 entradas / 256 MiB
  (`:457-462`, el punto de partida de PS4) (docs/platforms/research/ps5-sdl.md:113-134 propuso los valores;
  reports/T-882.md, T-896.md).

## Cómo se compila

- `platforms/ps5/build.py` construye la imagen Docker (T-881; con capas en caché es inmediato) y, con
  `platforms/ps5/Makefile` (T-896), compila el motor completo con `prospero-clang` + el SDL2 del fork:
  `build/ps5/snoot_ps5.elf` (2.061.496 bytes ≈ 2,0 MB en release, medido al seguir la guía, T-966; `NEEDED`
  libSce*.sprx), con los datos `--profile ps5` en `build/ps5-source/DATA` (reports/T-896.md).
- `build.py --trace` mete `VN_TRACE=1` al make (T-900) y `tools/ctl/ps5.py` ya lo llama así
  (`tools/ctl/ps5.py:127`); el ELF del juego es explícito (`snoot_ps5.elf`, no el `hello_ps5.elf` de prueba)
  (reports/T-900.md).
- `platforms/ps5/package.py` (T-946) arma la entrega en `dist/ps5/`: `snoot_ps5.elf`, `data/snoot/` (datos del
  perfil sin archivos de prueba), `LEEME.txt`, la carpeta homebrew `SNOT00001/` con icono y `param.json`, y el
  zip determinista `SnootGame-PS5-homebrew.zip` (mismo árbol → mismo hash; pruebas en `tests/test_ps5_package.py`).
  Ejecutado al seguir esta guía (T-966): exit 0, zip de 1.333.691.472 bytes con 1346 entradas incluyendo
  `SNOT00001/{eboot.bin,eboot.elf,sce_sys/icon0.png (512×512 RGBA),sce_sys/param.json}`.
  Sin hardware no hay `.pkg` instalable que generar ni validar (docs/platforms/research/ps5-pkg.md).

## Audio (T-907)

- **Nativo OGG/PCM del perfil:** `-DVN_NATIVE_AUDIO` y `-lvorbisfile -lvorbis -logg` en
  `platforms/ps5/Makefile:29-30,47-48` (igual que PS3, T-808); libogg 1.3.5 y libvorbis 1.3.7 estáticas en el
  `Dockerfile` con commits fijados (`platforms/ps5/Dockerfile:10-11,52-76`).
- `platforms/sdl/audio_native.c` cubre el perfil vía `SDL_TARGET_PCM_STEREO` (el bloque `__PROSPERO__` lo fija
  a 1, `sdl_target.h:427`) en las 4 ramas PCM estéreo (`audio_native.c:23,175,246,565`),
  hereda el PCM estéreo de PS4; verificado en el ELF: `ov_open`/`ov_read` y `NATIVE.AUD` presentes
  (reports/T-907.md).
- **48 kHz del driver:** el audio de PS5 sale fijo a 48000 Hz (`sceAudioOutOpen`) y SDL remuestrea con
  `SDL_NewAudioStream` los 44100 Hz del mezclador; sin cambio en el port (docs/platforms/research/ps5-sdl.md,
  reports/T-882.md, T-907.md).
- En PC, `--profile ps5` ya fuerza `VN_NATIVE_AUDIO` + vorbis (`platforms/sdl/build.py:110-116`, T-883).

## Memoria medida (T-912) y por qué PS5 no tesela

- Ruta-1 completa medida en PC con las flags reales del ELF (`RES_CACHE=40`, `RES_BYTES=256 MiB`): 355 escenas,
  `traces match`, 0 `DRAW_MISS`, caché 40/40; pico real de texturas 225 MiB (cota contable 256,0 MiB) y RSS pico
  del proceso 247,5 MiB — ps4 da 245,6 MiB, ps5 apenas +2 MiB por el audio nativo (reports/T-912.md). Los valores
  `SDL_TARGET_RES_CACHE 40` / `RES_BYTES 256 MiB` del bloque `__PROSPERO__` (`sdl_target.h:457-462`, T-896) valen
  sin cambio.
- **PS5 no tesela las panorámicas:** su renderer es software y `SDL_GetRendererInfo` da `max_texture=0`
  (sin límite, docs/platforms/research/ps5-sdl.md:40, reports/T-882.md), así que `I0004` (7968×2296) va como
  textura única de 73 MB en RAM, igual que en el PC medido; el framebuffer ABGR8888 suma 8,3 MB y el búfer de
  tileado 8,9 MB (T-882). El mosaico de T-893 solo aplica a renderers con límite real de textura (en PS4, Piglet
  puede tener 4096).

## Cómo se carga en una consola real

1. Activar el exploit del firmware objetivo y arrancar el cargador residente `ps5-payload-dev/elfldr`
   (puerto TCP `9021`) y, para logs, `klogsrv` (TCP `3232`, lee `/dev/klog` y rota `/data/klog/klog.log`)
   (docs/platforms/research/ps5-rutas.md:2,4).
2. Enviar y ejecutar el ELF por red desde el PC: `nc -q0 <IP_PS5> 9021 < snoot_ps5.elf`
   (docs/platforms/research/ps5.md:4, ps5-rutas.md:4).
3. Alternativa local: la carpeta homebrew con icono que genera `platforms/ps5/package.py` (T-946) —
   `dist/ps5/SNOT00001/` con `eboot.bin` + `eboot.elf` (mismo ELF), `sce_sys/icon0.png` (512×512 desde
   `gui/window_icon.png` del original) y `sce_sys/param.json` (`titleId` `SNOT00001`, `contentId`
   `IV9999-SNOT00001_00-SNOOTGAME000000`, `contentVersion` `01.000.000`) — se copia a `/data/homebrew/SNOT00001/`
   por FTP y la listan con icono `ps5-payload-dev/websrv` (puerto `8080`), Nativehbl, ProsperoStore e Itemzflow;
   ShadowMountPlus la registra (todo el formato en `docs/platforms/research/ps5-pkg.md`). Tambien sale en el zip
   determinista `dist/ps5/SnootGame-PS5-homebrew.zip`. **No hay `.pkg` instalable generable ni verificable sin
   hardware**: los constructores libres (ps5-ultrapack, fpkg-cli + LibProsperoPkg) empaquetan esa carpeta y solo
   se instala en consola con jailbreak (ps5-pkg.md:4).
4. Datos del juego en `/data/snoot/` (o ruta equivalente del almacenamiento interno); partidas con
   lectura/escritura estándar ahí — `sceSaveData` nativo sin `.sprx` dedicados: **sin confirmar**
   (ps5-rutas.md:2).
5. Logs `T|`: por `nc <IP_PS5> 3232 > tty.log` (klogsrv) o archivo `TRACE.TXT` en `/data/snoot/` recogido por
   FTP (ps5-rutas.md:2,4).
6. Capturas si hay consola: capturadora HDMI USB/PCIe, o BMP con `save_shot()` a `/data/snoot/` descargados
   por FTP (captura remota del framebuffer por red sin intervención manual: sin confirmar) (ps5-rutas.md:4).

## Laboratorio con `tools/ctl` (T-885) y pruebas sin consola

- `tools/ctl/ps5.py` existe y el target `ps5` está registrado en `tools/ctl/__main__.py:71-72,89-93`
  (reports/T-885.md; pruebas en `tests/test_ctl_ps5.py`, 14 tests).
- **Sin consola (`BUILD-ONLY`):** sin `PS5_HOST`, compila el ELF con `platforms/ps5/build.py --trace`,
  exige los datos del perfil (`build/ps5-source/DATA`) y devuelve `verdict: BUILD-ONLY` — nunca un PASS inventado
  (`tools/ctl/ps5.py:124-135`). Es la compuerta mientras no haya hardware (ps5-rutas.md:3).
- **BUILD-ONLY real verificado (T-900 y re-verificado en T-966):** `ctl run --target ps5 --scenario
  tests/scenarios/snoot-route-chapter_x2.yaml` (cualquier escenario vale: sin consola no se compara nada)
  genera los datos si faltan (D29), compila `snoot_ps5.elf` en Docker y devuelve `verdict: BUILD-ONLY` con
  exit 0 — salida real: `snoot_ps5.elf compilado; sin PS5_HOST no hay traza que comparar` (reports/T-900.md).
- **Con consola (`PS5_HOST=<ip>`):** envía el ELF a `elfldr` (TCP 9021), lee el log de `klogsrv` (TCP 3232) hasta
  el plazo del escenario, guarda `log.txt`, extrae las líneas `T|` a `trace.txt` y compara con
  `compare_scenario(..., "ps5")` (tools/ctl/ps5.py:136-141; `ps5` ya está en `snoot_map.py:20`, T-894). Sin probar
  aún: no hay PS5 ni emulador.
- **Host:** `pytest` completo; y trazas de referencia en el target PC con el perfil `ps5` (arriba, T-883):
  ruta-1 `traces match` 7039/7039.
- No existe emulador PS5 validado para homebrew SDL2 en headless/CI (Kyty/KytyPS5 y RPCSX sin confirmar;
  shadPS4 es solo PS4) (docs/platforms/research/ps5.md:3, ps5-rutas.md:3).

```sh
E:/Dev/renpy-console-project/.venv/Scripts/python.exe -m tools.ctl run --target ps5 --scenario tests/scenarios/snoot-route-ruta-1.yaml
```

## Mando

- DualSense vía el SDL2 del fork: 17 botones, 6 ejes, 1 hat; SELECT va al clic del panel táctil (botón 4)
  (docs/platforms/research/ps5-sdl.md, reports/T-882.md). El bloque `__PROSPERO__` de `sdl_target.h` (`:426`) y su
  mapeo en `platforms/sdl/input.c:282-316` (botones + hat 0 + hotplug como PS4; SELECT en el touchpad, botón 4)
  (reports/T-896.md).

## Pendientes

- **Hardware real (sin tarea asignada aún):** probar en una PS5 con firmware vulnerable (hasta 12.70 hoy) —
  carga por `elfldr` o la carpeta homebrew `SNOT00001/` (T-946) en `/data/homebrew/`, datos y partidas en
  `/data/snoot/`, logs por `klogsrv`/FTP, capturas por HDMI o BMP; sin confirmar `.pkg` instalable (necesita
  consola con jailbreak, ps5-pkg.md:4), `sceSaveData` directo, cobertura SDL2 en firmwares > 10.01 y parches
  hacia 13.60 (ps5-rutas.md:2,4). El modo consola de `tools/ctl` (T-885) aún no se ejecuta contra una PS5 real.
