# PS5 — Qué ofrece el SDL2 de `ps5-payload-dev` a `platforms/sdl` (investigación)

> Tarea T-882. Solo lectura de código: no se compiló ni se ejecutó nada de PS5 (no hay emulador).
> Fecha de lectura: 2026-11-21.

## Qué se leyó

- Fork: `https://github.com/ps5-payload-dev/SDL`, rama **`release-2.30.x-ps5`**, commit
  **`ee4c47dc0d617b3bc8f35108f9956baf228a1322`** («ps5: do not create a joystick for CEC remote»).
- Versión de SDL: **2.30.12** (`include/SDL_version.h:60-62`).
- Copia local de trabajo: `build/ps5-sdl-src` (gitignored), obtenida con
  `git clone --depth 1 https://github.com/ps5-payload-dev/SDL.git build/ps5-sdl-src`.
  Todas las citas `src/...` de este documento son relativas a esa copia. No se descargó el SDK
  (`ps5-payload-sdk`) ni ningún emulador.
- Drivers propios del fork: `src/video/ps5` (video, OSMesa, tilemap, teclado, remoto CEC),
  `src/audio/ps5`, `src/joystick/ps5`, `src/filesystem/ps5`, `src/main/ps5`, `src/misc/ps5`.
  **No existen** `src/render/ps5`, `src/thread/ps5`, `src/timer/ps5`, `src/haptic/ps5`,
  `src/sensor/ps5` ni `src/power/ps5`.

## Resumen

El fork es un SDL2 completo con un driver de video **por framebuffer y CPU**: la ventana es una
superficie `ABGR8888` que se convierte a los búferes tileados de `sceVideoOut` y se presenta con un
flip bloqueante. El único `SDL_Renderer` disponible es el **software** de SDL; OpenGL existe pero
es OSMesa (rasterizado por CPU vía `dlopen("libOSMesa.so.8")`), y no se registra ningún driver de
render GPU. Audio, mando (DualSense), teclado/IME, filesystem, hilos pthread y timers unix están
implementados. Para nuestro backend eso significa: **todo lo que usa `platforms/sdl` existe salvo
el renderer acelerado y el táctil**, y hay cuatro decisiones que tomar (renderer software, 48 kHz,
SELECT ausente y salida del proceso).

## Tabla subsistema → estado → archivo:línea → qué haría falta

| Subsistema | Estado en el fork | Archivo:línea del fork | Qué haría falta en nuestro backend |
|---|---|---|---|
| Ventana / framebuffer | Sí, por CPU: superficie `ABGR8888` y blit a búferes tileados | `src/video/ps5/SDL_ps5video.c:41-64`, `67-115`; `PS5_CreateWindow` es un no-op `286-288` | Nada: `video.c:397-401` ya crea ventana y renderer |
| Renderer | **Solo `software`**; no hay driver GPU | `src/render/SDL_render.c:93-129`; `src/SDL_internal.h:117-118`; `CMakeLists.txt:1487-1496` | `SDL_TARGET_RENDERER_FLAGS = SDL_RENDERER_SOFTWARE`: con `ACCELERATED` ningún driver casa (`SDL_render.c:1005-1017`). El fallback de `video.c:400-401` ya lo cubre |
| OpenGL | OSMesa por CPU, `dlopen` de `libOSMesa.so.8`, solo si `SDL_OPENGL` | `src/video/ps5/SDL_ps5osmesa.c:33`, `47-58`, `231-243` | Nada: no usamos `SDL_GL_*`. Compilar el fork con `-DSDL_OPENGL=OFF` evita esa dependencia en runtime |
| `SDL_RenderGeometry` | Sí (renderer software) | `src/render/software/SDL_render_sw.c:533`, `1033`; `src/render/software/SDL_triangle.c` | `SDL_TARGET_HAS_RENDER_GEOMETRY 1` (como PS4; PS3 lo lleva en 0 por SDL 2.0.13) |
| Formatos de textura | 8: ARGB/ABGR/RGBA/BGRA8888, RGB888, BGR888, RGB565, RGB555 | `SDL_render_sw.c:1079-1093` | Usar `SDL_PIXELFORMAT_RGBA32` (= ABGR8888 en little-endian), como PS4/PS3 `true_color`. Los `ABGR4444`/`ABGR1555` de PS2/PSP **no** están |
| Tamaño máx. de textura | `max_texture_width = max_texture_height = 0` | `SDL_render_sw.c:1092-1093` | `max_texture_dim()` devuelve 0 (`img.c:180-181`) → `img.c:574-576` no tesela nada. Si molesta, `VN_MAX_TEX` lo fuerza |
| `LockTexture` / `UpdateTexture` / STREAMING | Sí | `SDL_render_sw.c:101-171` | Nada |
| Alfa, `ColorMod`, `AlphaMod`, `BlendMode` | Sí (superficies SDL) | `SDL_render_sw.c:101-128` | Nada |
| `SetTextureScaleMode` (linear/nearest) | Sí: `texture->scaleMode` se fija antes del hook, que en software está vacío | `src/render/SDL_render.c:1299`, `1636`; `SDL_render_sw.c:173-175`, `305` | Nada: las llamadas de `video.c` sí tienen efecto |
| `RenderReadPixels` (snapshot de transiciones) | Sí, convierte con `SDL_ConvertPixels` | `SDL_render_sw.c:934-962` | Nada: a diferencia de Vita, aquí no devuelve negro |
| Render target, `CopyExF`, `RenderFlush`, `LogicalSize` | Sí | `SDL_render_sw.c:177`, `1025`, `1032`; resto genérico en `SDL_render.c` | Nada |
| Presentación / vsync | Flip bloqueante (`SubmitFlip` + `WaitEqueue`), flip rate 0, modo 60 Hz | `SDL_ps5video.c:101-108`, `232-234`; `SDL_render_sw.c:964-972` → `src/video/SDL_video.c:2790-2801` | Nada nuevo; saber que cada present re-tilea la pantalla completa (`SDL_ps5tilemap.c:206-218`) |
| Resolución de salida | **1920×1080 fijo**; el modo 3840×2160 se construye pero no se registra | `SDL_ps5video.c:119-124` (el `SDL_AddDisplayMode` de 4K está comentado), `198-200` | Ventana y vista 1920×1080, como PS4. 4K solo por `SetDisplayMode` (`127-186`): cabe justo, 33 554 432 B == `memsize/2` (`210`, `223`) |
| Audio | Sí: `AUDIO_S16LSB` o `AUDIO_F32LSB`, mono/estéreo, **48000 Hz fijo**, buffer 256…2048 | `src/audio/ps5/SDL_ps5audio.c:29-37`, `52-71`, `76-79`, `91-96` | Nada en el código: `audio_native.c:623-627` pide 44100/2/S16/2048 y SDL remuestrea solo (`src/audio/SDL_audio.c:1447-1490`). Enlazar `SceAudioOut` y `samplerate` (`CMakeLists.txt:1483-1484`, `1504`) |
| Joystick / DualSense | Sí: 17 botones, 6 ejes, 1 hat, hasta 4 usuarios; GUID de DualSense | `src/joystick/ps5/SDL_ps5joystick.c:34-43`, `88-105`, `355-370` | Un mapa de índices nuevo en `input.c`: el del `#else` genérico (`input.c:282-295`) no casa con este driver |
| `SDL_GameController` | Sí: mapping del driver; la DB no trae mapping para `0x054c:0x0ce6` | `SDL_ps5joystick.c:157-208`; `src/joystick/SDL_gamecontroller.c:1468-1491`, `2063-2076`; `src/joystick/controller_list.h:153` | Alternativa al mapa raw: `HAS_GAME_CONTROLLER 1`. Ojo: esa rama de `input.c` no reabre el mando tarde (ver abajo) |
| SELECT / BACK | **No existe**: `btn_map[5] = -1` y el enum del mando no tiene CREATE/SHARE | `SDL_ps5joystick.c:94`; `src/joystick/ps5/SDL_ps5joystick.h:12-27` | Remapar `BTN_SELECT` al clic del panel táctil (índice 4) o dejarlo al teclado (`input.c:215`, F2). Lo usan `main.c:1903,1910,2788,2843` |
| Conexión tardía | Sí: `Detect` por usuarios con sesión, y se llama en cada `SDL_JoystickUpdate` | `SDL_ps5joystick.c:301-330`, `512-515`; `src/joystick/SDL_joystick.c:2167`, `2223-2226` | Con `HAS_JOYSTICK 1`, nada: `input.c:227-236` ya reabre (T-844). Con la rama GameController hay que añadir ese reabrir |
| Gatillos L2/R2 | Ejes 4/5 pasados por `analog_map`: suelto −32767, a fondo +32767 | `SDL_ps5joystick.c:59-86`, `249-256` | El umbral `> 16000` de `input.c:340-342` funciona; no esperar 0 en reposo |
| Cruceta | Hat 0, además de los botones 11-14 | `SDL_ps5joystick.c:272-287` | Leer el hat como en `__ORBIS__` (`input.c:298-311`) |
| Rumble / LED | Sí; sensores, gatillos hápticos y efectos: `SDL_Unsupported` | `SDL_ps5joystick.c:426-466`, `475-491` | Nada: no los usamos |
| Táctil / ratón | No hay driver de touch ni de ratón: el panel del DualSense llega solo como botón 4 | `SDL_ps5joystick.c:93`, `173-174`; `SDL_ps5video.c:301-305` (solo teclado y remoto) | Los `SDL_FINGER*` y `SDL_MOUSEBUTTONDOWN` de `input.c:180-191` nunca llegan; el táctil de Vita/3DS no aplica |
| Teclado e IME | Sí: `sceKeyboard` + `sceImeDialog` → `SDL_SendKeyboardKey`/`Text`; teclado en pantalla | `src/video/ps5/SDL_ps5keyboard.c:134-148`, `219-221`, `236-325`, `334-357` | Nada: `input.c:193-215` ya mapea scancodes |
| Remoto CEC | Sí, como **teclado** (no como joystick): cruceta, RETURN, ESCAPE, MENU, F1-F9… | `src/video/ps5/SDL_ps5remote.c:35-90`, `111-141`, `143-160` | Nada; da START/SELECT vía F1/F2 (`input.c:214-215`) |
| Filesystem | `GetBasePath` = dir de `argv[0]` (o `/data/`); `GetPrefPath` = `/user/home/<id>/org/app`, creado con `mkdir 0777` | `src/filesystem/ps5/SDL_sysfilesystem.c:46-74`, `77-129` | No usamos esas APIs: `cd.c`/`save.c` hacen `fopen` sobre `SDL_TARGET_DATA_DIR`/`SAVE_DIR`. Proponer `/data/snoot` y `/data/snoot/save` |
| Hilos y mutex | pthread (`CheckPTHREAD`); prioridades con `SCHED_OTHER` | `CMakeLists.txt:1505`; `src/thread/pthread/SDL_systhread.c:112`, `189-261` | Nada: `audio_native.c` ya usa `SDL_CreateThread` y mutex. La prioridad HIGH puede fallar por permisos y su retorno se ignora (`audio_native.c:644`) |
| Timers | `SDL_TIMER_UNIX` | `CMakeLists.txt:1458-1462` | Nada (`SDL_GetTicks`, `SDL_Delay`) |
| `exit` limpio | El `main()` del fork hace `HideSplashScreen` + `SDL_main` + `sceSystemServiceLoadExec("exit", 0)` | `src/main/ps5/SDL_ps5_main.c:14-19` | **No lo enlazamos**: `include/SDL_main.h:33-121` no tiene rama PS5, así que `main` no se renombra a `SDL_main` y nuestro `main()` chocaría con el suyo. Nuestro `exit(0)` (`input.c:383`) no pasa por `LoadExec`: hay que llamarlo nosotros o devolver desde `main` |
| Haptic / sensor / power | Sin driver PS5 | ausencia de `src/haptic/ps5`, `src/sensor/ps5`, `src/power/ps5` | Nada: no se usan |
| `loadso` / librería compartida | Desactivados por defecto en consola; OSMesa usa `dlopen` directo | `CMakeLists.txt:358-361`; `SDL_ps5osmesa.c:58` | Nada si se compila con `-DSDL_OPENGL=OFF` |

## Detalles que cambian el diseño

1. **Renderer por software, y es el único.** `render_drivers[]` solo incluye `SW_RenderDriver`
   (`SDL_render.c:127-128`), porque `SDL_VIDEO_RENDER_SW` vale `!SDL_LEAN_AND_MEAN`
   (`SDL_internal.h:117-118`) y el bloque PS5 de CMake no activa `SDL_VIDEO_RENDER_OGL` ni
   `OGL_ES2` (`CMakeLists.txt:1487-1496`; compárese con Vita, que sí activa su renderer GPU
   `SDL_VIDEO_RENDER_VITA_GXM` en `CMakeLists.txt:2643`). `SDL_CreateRenderer`
   exige `(driver->info.flags & flags) == flags` (`SDL_render.c:1005-1017`), así que pedir
   `SDL_RENDERER_ACCELERATED` devuelve NULL con «Couldn't find matching render driver».
   Consecuencias medidas en el código: todo el dibujo es CPU (blits y rotación por software),
   `SDL_RenderReadPixels` sí funciona, y cada `SDL_RenderPresent` rehace el tileado de los
   1920×1080 completos (`SDL_ps5tilemap.c:206-218`, tiles de 512×128, `30-33`).
2. **Audio a 48 kHz siempre.** El driver fija `spec.freq = 48000` (`SDL_ps5audio.c:70`) y cuantiza
   el buffer a 256/512/768/1024/1280/1536/1792/2048 (`29-37`). Nuestro `spec` de 44100 Hz estéreo
   S16 con 2048 (`audio_native.c:623-627`, `allowed_changes = 0`) entra por el puente de conversión
   de SDL (`SDL_audio.c:1447-1490`): el callback sigue viendo 44100 Hz, no hay que tocar el mezclador.
   `PlayDevice` es `sceAudioOutOutput` bloqueante y `WaitDevice` no hace nada (`91-96`).
3. **El DualSense no tiene SELECT.** El fork deja `back` sin mapear (`SDL_ps5joystick.c:94`) y su
   enum de botones no incluye CREATE/SHARE (`SDL_ps5joystick.h:12-27`). El panel táctil sí llega
   como botón 4 (`PS5_PAD_BUTTON_TOUCH_PAD 0x100000`, `SDL_ps5joystick.c:93`). `BTN_SELECT` en
   nuestro motor es debug (overlay `main.c:2843`, desactivar tarjeta `2788`, acorde del menú de
   desarrollo `1903,1910`).
4. **La salida del proceso no está resuelta por SDL.** El `main()` de `src/main/ps5` es el que
   devuelve el control al sistema con `sceSystemServiceLoadExec("exit", 0)`, pero vive en
   `SDLMAIN_SOURCES` (`CMakeLists.txt:1455-1456`) y `SDL_main.h` no define `SDL_MAIN_AVAILABLE`
   para PS5, así que no hay renombrado `main → SDL_main`. Si se enlaza ese objeto hay símbolo
   `main` duplicado; si no se enlaza, nuestro `exit(0)` de `input.c:383` se va por la libc del SDK
   y no por `LoadExec`. Hay que elegir y probarlo en hardware.
5. **4K no está expuesto.** El modo 3840×2160 se construye en `PS5_GetDisplayModes` pero su
   `SDL_AddDisplayMode` está comentado (`SDL_ps5video.c:119-124`); solo se registra el modo actual
   (1080p, `198-200`). `PS5_SetDisplayMode` sí sabe cambiar de resolución y el búfer de 4K cabe
   exactamente en la mitad de los 64 MiB de memoria directa (`135`, `210`, `223`;
   `PS5_Tilemap_BufferSize` en `SDL_ps5tilemap.c:154-159` da 33 554 432 B para 4K y 8 912 896 B
   para 1080p).

## Comparación con los bloques actuales de `sdl_target.h`

- `__ORBIS__` (PS4, `platforms/sdl/sdl_target.h:310-345`): vista 1920×1080, `MANUAL_SCALE 1`,
  `USE_LOGICAL_SIZE 0`, `RENDERER_FLAGS SDL_RENDERER_ACCELERATED`, `HAS_GAME_CONTROLLER 0`,
  `HAS_JOYSTICK 1`, `HAS_RENDER_GEOMETRY 1`, datos en `/data/snoot`. PS5 hereda casi todo: cambia
  el renderer (software), la marca de consola y el mapa de botones.
- `__PSL1GHT__` (PS3, `348-377`): `HAS_GAME_CONTROLLER 1` + `INIT_GAMECONTROLLER`,
  `HAS_RENDER_GEOMETRY 0` (SDL 2.0.13), `RENDERER_FLAGS (ACCELERATED | PRESENTVSYNC)`. PS5 sí tiene
  geometry (SDL 2.30.12) y no tiene renderer acelerado: es una mezcla de los dos.
- La lista de consolas admitidas del `#error` (`sdl_target.h:381`) habría que ampliarla con la
  marca de PS5 cuando se escriba el bloque.

## Bloque de PS5 propuesto (NO escrito en el código)

Marca: el fork usa `__PROSPERO__` como marca del SDK (`src/main/ps5/SDL_ps5_main.c:3`). No se
descargó el SDK, así que no está verificado que el toolchain la defina siempre: el build debe
garantizarla (`-D__PROSPERO__`, como PS4 pasa `-D__ORBIS__` en `platforms/ps4/Makefile:36`).

```c
/* PS5 (ps5-payload-sdk / Prospero) */
#elif defined(__PROSPERO__)
#define SDL_TARGET_DATA_DIR             "/data/snoot"
#define SDL_TARGET_SAVE_DIR             "/data/snoot/save"
#define SDL_TARGET_WINDOW_W             1920
#define SDL_TARGET_WINDOW_H             1080
#define SDL_TARGET_MANUAL_SCALE         1
#define SDL_TARGET_USE_LOGICAL_SIZE     0
#define SDL_TARGET_INIT_FLAGS           (SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_AUDIO)
#define SDL_TARGET_SET_MAIN_READY       1
/* Unico renderer del fork: software (SDL_render.c:93-129). ACCELERATED no casa con ninguno. */
#define SDL_TARGET_RENDERER_FLAGS       SDL_RENDERER_SOFTWARE
#define SDL_TARGET_HAS_GAME_CONTROLLER  0
#define SDL_TARGET_HAS_JOYSTICK         1
#define SDL_TARGET_FLUSH_STDOUT_ENABLED 1
#define SDL_TARGET_PSP_MODULE_INFO      0
#define SDL_TARGET_NEEDS_FAT_INIT       0
#define SDL_TARGET_HAS_RENDER_GEOMETRY  1
#define SDL_TARGET_MKDIR_WITH_MODE      1
#ifndef SDL_TARGET_VIEW_X
#define SDL_TARGET_VIEW_X               0
#endif
#ifndef SDL_TARGET_VIEW_Y
#define SDL_TARGET_VIEW_Y               0
#endif
#ifndef SDL_TARGET_VIEW_W
#define SDL_TARGET_VIEW_W               1920
#endif
#ifndef SDL_TARGET_VIEW_H
#define SDL_TARGET_VIEW_H               1080
#endif
#ifndef SDL_TARGET_RES_CACHE
#define SDL_TARGET_RES_CACHE            40
#endif
#ifndef SDL_TARGET_RES_BYTES
#define SDL_TARGET_RES_BYTES            (256u * 1024u * 1024u) /* punto de partida = PS4; sin medir en hardware */
#endif
```

Cambios que ese bloque **no** cubre y que harían falta en otros archivos (todos fuera de T-882):

- `platforms/sdl/input.c`: un `#elif defined(__PROSPERO__)` con los índices del driver
  (`SDL_ps5joystick.c:88-105`): 0 Cruz, 1 Círculo, 2 Cuadrado, 3 Triángulo, 4 panel táctil
  (propuesto como SELECT), 6 Options (START), 7 L3, 8 R3, 9 L1, 10 R1, 15 L2, 16 R2, más el hat 0
  para la cruceta (`272-287`). Con `HAS_JOYSTICK 1` se hereda el reabrir tardío de `input.c:227-236`.
- `platforms/sdl/video.c` o el build: decidir la salida limpia (`sceSystemServiceLoadExec("exit", 0)`
  o devolver desde `main`) y, si se quiere traza observable, el canal de stdout del SDK.
- Build (`platforms/ps5/…`, nuevo): clang del SDK, estático, sin `-lm` (`CMakeLists.txt:1112-1114`),
  enlazando `SceVideoOut SceAudioOut ScePad SceKeyboard SceImeDialog SceUserService SceSystemService`
  y `samplerate` (`1457`, `1469`, `1476`, `1483-1484`, `1491`, `1504`), más pthread (`1505`).
  `-DSDL_OPENGL=OFF` para no depender de `libOSMesa.so.8`.
- Datos: perfil `ps5` en `tools/assetpipe/profiles.py` y `tools/snoot_source/config.py` a 1920×1080
  con `true_color` (los `ABGR4444`/`ABGR1555` no están entre los formatos del renderer software).

## Cómo se verificó

Solo lectura y grep sobre la copia del fork; ninguna compilación ni ejecución de PS5. Comandos
representativos, ejecutados en la raíz de este worktree:

```text
git clone --depth 1 https://github.com/ps5-payload-dev/SDL.git build/ps5-sdl-src
git -C build/ps5-sdl-src log -1 --format="%H %s"      -> ee4c47dc0d617b3bc8f35108f9956baf228a1322
git -C build/ps5-sdl-src branch --show-current        -> release-2.30.x-ps5
git -C build/ps5-sdl-src grep -n "spec.freq = " -- src/audio/ps5/SDL_ps5audio.c
git -C build/ps5-sdl-src grep -n "mode.w = " -- src/video/ps5/SDL_ps5video.c
```

Cálculo del búfer tileado (fórmula de `SDL_ps5tilemap.c:154-159`, tiles 512×128, 4 B/píxel):
`(((h-1)//128)*(128*w) + ((w-1)//512)*65536 + 65536) * 4` → 1080p = 8 912 896 B; 4K = 33 554 432 B
= `0x4000000 / 2` exacto, y la comprobación del driver es `>` (`SDL_ps5video.c:135`).

El lado de «qué necesita nuestro backend» se inventarió con el regex `\bSDL_[A-Za-z0-9_]+` sobre
`platforms/sdl/*.c` y `*.h`: 181 identificadores únicos, de los que 30 son macros `SDL_TARGET_*`
propias y 151 son API de SDL. Reparto: video/renderer/texturas en `video.c`, `img.c` y
`backend_sdl.c`; audio e hilos en `audio.c` y `audio_native.c`; entrada en `input.c`. `cd.c` y
`save.c` no usan APIs de fichero de SDL: solo stdio sobre `SDL_TARGET_DATA_DIR`/`SAVE_DIR`.

## Pendientes y riesgos

- **Sin emulador**: nada de esto se puede probar en automático (`docs/platforms/research/ps5.md`
  sección 5). Todo lo anterior es lectura de código; el arranque real, el rendimiento del renderer
  software a 1080p y la salida del proceso necesitan consola con firmware vulnerable.
- El renderer software mueve ~8,3 MB de píxeles por frame más el tileado (~8,5 MB) en CPU; sin
  medir en hardware no se puede prometer 60 fps. El escalado linear va por `SDL_SoftStretchLinear`
  (`src/video/SDL_surface.c:991`, `1043`, `1056`), más caro que nearest.
- `SDL_GetPrefPath` usa `/user/home/<id>/` (`SDL_sysfilesystem.c:101`); si `/data` no fuera
  escribible en el sandbox del payload, las partidas tendrían que ir ahí. No verificado.
- El fork no expone el botón CREATE/SHARE ni los sensores del DualSense; si algún día se quieren,
  hay que ampliar `SDL_ps5joystick.c`, no nuestro backend.
