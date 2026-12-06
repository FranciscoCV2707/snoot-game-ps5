# PS5: Ruta Nativa (`ps5-payload-sdk` + `SDL2`), Firmwares Recientes y Plan de Pruebas

> **Fecha de verificación:** 2026-11-21
> **Documento padre:** [ps5.md](ps5.md)

---

## 1. Decisión de Ruta y Regla de Datos (D29)

* **Ruta elegida — Ruta A (Nativa):** ELF `x86_64` compilado con `ps5-payload-sdk` + `ps5-payload-dev/SDL`.
* **Ruta B (Retrocompatibilidad FPKG de PS4): descartada.** El usuario no tiene PS5 ni interés en depender del port/FPKG de PS4.
* **Fuente de datos (regla D29):** el perfil `ps5` genera sus propios datos exclusivamente desde el juego original (`E:\snoot\snootgame\game`) mediante `tools/snoot_source` (nunca desde el port de PS1).

---

## 2. Estado de la Ruta A (Firmwares, Cargadores, Guardado y Log)

| Aspecto | Detalle verificado al 2026-11-21 |
|---|---|
| **Toolchain y SDL2** | `ps5-payload-dev/sdk` (`clang-18` + `lld-18`, enlace dinámico a `.sprx`) + `ps5-payload-dev/SDL` (`release-2.30.x-ps5`). |
| **Firmwares más recientes que la permiten** | `3.00–4.51` (WebKit/BD-JB), `7.61–10.01` (cadenas browser/kernel como *Relapse*), y `10.20–12.70` mediante vectores userland recientes (*LuaCore* / *SWRR* + `elfldr` / `etaHEN`; parches en curso hacia `13.60`). **Sin confirmar** cobertura uniforme de `SDL2` en firmwares > `10.01`. |
| **Cargador principal** | `ps5-payload-dev/elfldr` residente en TCP `9021` (recibe y ejecuta el ELF por red sin repetir el exploit). |
| **¿Menú o carga por red?** | Carga directa por red en cada ejecución vía `elfldr`, o lanzador en consola mediante `ps5-payload-dev/websrv` (puerto `8080`, carpeta `/data/homebrew/snoot/` con `sce_sys/icon0.png`) o `Itemzflow`. **Sin confirmar** empaquetado FPKG nativo PS5 estándar. |
| **Guardado persistente** | Lectura/escritura estándar en `/data/snoot/` (o ruta equivalente en almacenamiento interno); **sin confirmar** uso directo de `sceSaveData` nativo de PS5 sin `.sprx` dedicados. |
| **Salida de log (`T\|`)** | `ps5-payload-dev/klogsrv` en TCP `3232` (lee `/dev/klog` y rota `/data/klog/klog.log`) o archivo `TRACE.TXT` en `/data/snoot/` recogido por FTP. |

---

## 3. Verificación Actual (sin Consola ni Emulador)

Dado que el usuario no tiene PS5 y no existe emulador PS5 validado para homebrew `SDL2` (`KytyPS5` y `RPCSX` siguen **sin confirmar** en modo headless/CI; `shadPS4` es solo PS4), la compuerta de verificación mientras no haya hardware es:

1. **Compilación del ELF:** construir `snoot-ps5.elf` en el contenedor Docker con `ps5-payload-sdk` (`clang-18` / `lld-18`) + `SDL2` sin errores.
2. **Pruebas en host:** `pytest` completo en host (núcleo C, compilador `tools/snoot_source` y perfil `ps5`).
3. **Trazas en target PC con perfil `ps5`:** correr `tools/ctl` sobre el target PC usando los datos generados por `tools/snoot_source` para el perfil `ps5` y compararlos contra la traza de referencia de Ren'Py.

---

## 4. Cómo se Probaría si Algún Día Hay Consola Real

Si en el futuro se dispone de una PS5 en firmware vulnerable en la misma LAN que el PC:

1. **Arrancar cargador y servidor de logs en PS5:** activar el exploit del firmware correspondiente con `elfldr` (TCP `9021`) y enviar `klogsrv-ps5.elf` (TCP `3232`).
2. **Capturar log `T|`:** abrir escucha en el PC (`nc <PS5_IP> 3232 > tty.log`) o leer `TRACE.TXT` desde `/data/snoot/` por FTP.
3. **Enviar y ejecutar el ELF:** transmitir `snoot-ps5.elf` por red (`nc -q0 <PS5_IP> 9021 < snoot-ps5.elf`).
4. **Capturar pantalla:** mediante capturadora HDMI USB/PCIe conectada a la salida de la PS5, o volcando BMP con `save_shot()` a `/data/snoot/` y descargándolos por FTP (**sin confirmar** API de captura remota del framebuffer por red sin intervención manual).

---

## 5. Fuentes (verificadas 2026-11-21)

1. `ps5-payload-dev/sdk`: `https://github.com/ps5-payload-dev/sdk` (2026-11-21).
2. `ps5-payload-dev/SDL`: `https://github.com/ps5-payload-dev/SDL` (2026-11-21).
3. `ps5-payload-dev/elfldr`, `klogsrv`, `websrv`: `https://github.com/ps5-payload-dev` (2026-11-21).
4. Firmwares PS5 (`7.61–10.01`, `10.20–12.70`, *Relapse*, *LuaCore*): verificación web al 2026-11-21.
5. `Kyty` / `KytyPS5` y `shadPS4`: `https://github.com/KytyPS5/KytyPS5`, `https://github.com/shadps4-emu/shadPS4` (2026-11-21).
