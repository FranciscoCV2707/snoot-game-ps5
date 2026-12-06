# PS5 — Toolchain en Docker y SDL2 de ps5-payload-dev (investigación)

Ruta NATIVA (nota del orquestador T-881): `ps5-payload-sdk` + SDL2 de `ps5-payload-dev`, sin FPKG
de PS4. Sin consola ni emulador: la verificación es compilar el ELF, pruebas en host y trazas
del target PC con perfil ps5 (el perfil es tarea aparte: `tools/snoot_source` está fuera de T-881).

## Imagen Docker

No hay imagen comunitaria confiable usable: la única en Docker Hub
(`bizkut666/ps5-payload-sdk:libcxx`, 473 MB) es solo `arm64` (API de Hub, digest
`sha256:cc33e7df274a...`) y de un tercero sin commits fijados; en un host amd64 caería en
emulación QEMU. Por eso se usa `Dockerfile` propio: `platforms/ps5/Dockerfile`
(base `ubuntu:24.04`, imagen local `snoot-ps5-toolchain`, 1,36 GB; el límite de 1 GB de la
tarea aplica a descargas, no a una imagen construida en local).

## Toolchain (fijada por commit)

- SDK: `https://github.com/ps5-payload-dev/sdk.git` @
  `4122b714c7e7a9449d403812b9d640bf7a55af3f` (`HEAD` verificado con `git ls-remote`;
  mensaje: "kernel: add some convenience functions for enabling debug mode").
- Compilador host: Clang 18.1.3 de Ubuntu (`/usr/lib/llvm-18/bin/clang --version` en la imagen).
  El wrapper `host/bin/prospero-clang` compila con `-target x86_64-sie-ps5` contra el sysroot
  del SDK (`host/bin/prospero-clang`, verificado en el repo fijado).
- Wrappers: `prospero-clang/clang++/cmake/lld/pkg-config` en `$PS5_PAYLOAD_SDK/bin`;
  flags en `host/toolchain/prospero.{sh,cmake,mk,ini}` (mismo commit).
- Instalación: `make DESTDIR=/opt/ps5-payload-sdk install` (sin `sudo` dentro de Docker).
- `libcxx.sh` (libc++ para C++) NO hace falta: SDL y el test son C puro; el check de CXX de
  CMake se salta con `-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY` (veredicto documentado abajo).

## SDL2 (fijado por commit)

- Repo: `https://github.com/ps5-payload-dev/SDL.git` @
  `ee4c47dc0d617b3bc8f35108f9956baf228a1322` (rama `release-2.30.x-ps5`,
  `git ls-remote HEAD`; mensaje: "ps5: do not create a joystick for CEC remote").
- Versión: `2.30.12` (`sdl2-config --version` y `SDL_revision.h`:
  `SDL-2.30.12-gee4c47d`, ambos medidos en la imagen).
- Compilación: `prospero-cmake -DCMAKE_BUILD_TYPE=Release
  -DCMAKE_INSTALL_PREFIX=/opt/ps5-payload-sdk` + build + install. Ojo: `prospero.sh`
  exporta `DESTDIR=$PS5_SYSROOT` para empaquetar, así que el install se hace con
  `env -u DESTDIR` o SDL acaba en `target/opt/ps5-payload-sdk/...` (medido en el primer intento).
- Drivers PS5 (`CMakeLists.txt:1466,1473,1480,1488` del commit fijado): filesystem, joystick,
  audio y video. Video = framebuffer `ABGR8888` por software + OSMesa
  (`src/video/ps5/SDL_ps5video.c`, `SDL_ps5osmesa.c`): NO hay renderer GPU acelerado.
  La práctica del ecosistema es pedir `SDL_RENDERER_SOFTWARE` (p. ej. `lbreakouthd` parchea
  `SDL_RENDERER_ACCELERATED` → `SOFTWARE` en `pacbrew-repo`).
- Dependencia extra: el audio PS5 enlaza `samplerate` siempre (`CMakeLists.txt:1485`,
  marcado `# FIXME`); por eso se compila libsamplerate 0.2.2 estática
  (`libsndfile/libsamplerate` @ `b9c20b93660c3683fda12e3c2a01f0021bf96c56`, tag `0.2.2`)
  con el mismo toolchain e install en el prefijo del SDK.

## ELF de prueba

`platforms/ps5/hello_sdl.c` (C99): `SDL_Init(VIDEO|JOYSTICK)`, ventana 1920x1080,
renderer por software, rectángulo rojo con `RenderFillRect`/`RenderPresent`, recorre
`SDL_NumJoysticks` con `Open/Close`, `SDL_Quit`. Se compila con
`prospero-clang ... $(sdl2-config --cflags --libs)` y cae en `build/ps5/hello_ps5.elf`
(vía `platforms/ps5/build.py`; `build/` está ignorado por git, el ELF se regenera).

Medido en la imagen:

- `file`: `ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked`,
  1 630 376 bytes, sha256 `73899967...595b51`.
- `llvm-readelf -h -d`: `Class ELF64`, `Type DYN`, `Machine X86-64`; `NEEDED`:
  `libSceSystemService/VideoOut/AudioOut/UserService/Pad/Keyboard/ImeDialog/Net`,
  `libkernel_web`, `libSceLibcInternal` (todos `.sprx`): el modelo es enlace dinámico
  contra el sistema, no hay `.pkg` que empaquetar; en hardware se carga con `elfldr`/`websrv`.

## Hueco encontrado: 4 símbolos wchar ausentes

El enlazado fallaba con `undefined symbol: wcslcpy/wcslcat/wcscasecmp/wcsncasecmp`
(referenciados por `SDL_string.c` de libSDL2.a); los stubs de `libSceLibcInternal.so`
no los exportan. Se implementan en `platforms/ps5/compat.c` (mismo patrón que
`platforms/ps4/compat/` de T-860): el port completo necesitará ese shim.

## Operaciones de `platforms/sdl/video.c` soportadas (lectura estática)

El link sin símbolos sin definir prueba que existen: `CreateWindow/Renderer/Destroy`,
`SetRenderDrawColor`, `RenderClear/FillRect/Present`, `NumJoysticks/JoystickOpen/Close`,
`Delay`, `Quit`. `RenderCopyEx` con ángulo/flip y `SetTextureColorMod/AlphaMod`
(rotación, tinte, alfa) compilan contra los mismos headers y el renderer por software
los implementa en CPU; `RenderGeometry` existe en el núcleo 2.30. Queda pendiente
medirlo en hardware: sin emulador no hay captura que lo confirme.

## Satellite libs y audio (para el port completo)

`pacbrew-repo` ya empaqueta `ps5-payload-sdl2_{image,mixer,ttf}` y `libvorbis`-vía-deps
con el mismo `prospero.sh`;encajan con D18 (música OGG, efectos PCM) cuando se cree el
perfil ps5. No se compilan en T-881 (fuera del objetivo: solo SDL2 base).

## Recomendación para 1920×1080

- Toolchain propia por digest de git (arriba), no imagen de terceros.
- Renderer por software a 1920x1080 (`SDL_RENDERER_SOFTWARE`); sin hard-float GPU en este SDL.
- Enlace estático de SDL2/samplerate + dinámico contra `.sprx` del sistema; entrega como
  ELF suelto para `elfldr`/`websrv` (firmwares 3.00–4.51 con WebKit/BD-JB según
  `docs/platforms/research/ps5.md`; el usuario no tiene PS5: sin ejecución posible).
- Shim `compat.c` (u homologar con `platforms/ps4/compat/`) desde el día uno.
- Siguiente paso (otra tarea): perfil `ps5` en `tools/snoot_source`, pruebas en host y
  trazas del target PC con ese perfil; ni `tools/ctl` ni emulador aplican (no existe).
