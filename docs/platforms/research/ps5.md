# Investigación de Plataforma: PlayStation 5 (PS5)

> **Estado:** Fase de Investigación (`PLAN.md` sección 5, Nivel R)
> **Fecha de verificación:** 2026-11-21 (actualiza la ficha del 2026-10-27)
> **Ruta elegida:** **Ruta A — Nativa (`ps5-payload-sdk` + `SDL2` de `ps5-payload-dev`)** (la Ruta B por retrocompatibilidad FPKG de PS4 queda descartada por decisión del proyecto/usuario).
> **Detalle de la ruta nativa y pruebas:** ver [ps5-rutas.md](ps5-rutas.md).
> **Factibilidad general:** Viable en compilación y validación cruzada (ELF + host + trazas PC con perfil `ps5`), sin emulador PS5 validado para ejecución directa en `tools/ctl`.

---

## 1. Resumen de la Ruta Elegida (Ruta A Nativa)

El port de PS5 se construirá de forma **nativa** con **`ps5-payload-sdk`** y la bifurcación **`SDL2`** de `ps5-payload-dev`, usando datos generados exclusivamente desde el juego original (`E:\snoot\snootgame\game`) mediante `tools/snoot_source` con un perfil propio `ps5` (regla D29, nunca desde el port de PS1).

La Ruta B (FPKG de PS4 por retrocompatibilidad) queda descartada.

---

## 2. SDK, SDL2 y Toolchain en Docker

* **SDK Homebrew:** `ps5-payload-sdk` — [github.com/ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk) (verificado: 2026-11-21).
  * Objetivo: `x86_64` (AMD Zen 2) sobre Prospero OS (FreeBSD), enlace dinámico contra `.sprx` del sistema, compilador `clang-18` / `lld-18` con wrappers `prospero-clang`, `prospero-cmake` y `prospero-meson`.
  * Distribuciones binarias en Releases (`ps5-payload-sdk.zip`).
* **SDL2 para PS5:** [github.com/ps5-payload-dev/SDL](https://github.com/ps5-payload-dev/SDL) (rama `release-2.30.x-ps5`, verificado: 2026-11-21). Soporta video, audio y mando DualSense sobre Prospero OS.
* **Docker:** No existe imagen oficial publicada en Docker Hub bajo `ps5-payload-dev` (**sin confirmar** imagen oficial única); se construye con un `Dockerfile` propio sobre Ubuntu 24.04 + `clang-18` + `lld-18` instalando `ps5-payload-dev/sdk` en `/opt/ps5-payload-sdk`.
* **SDK Oficial de Sony:** Prohibido (NDA / derechos de autor).

---

## 3. Emulación y Estrategia de Verificación sin Consola

* **Emuladores PS5:** No existe emulador PS5 validado para ejecutar homebrew `ps5-payload-sdk` en modo headless/CI (`Kyty`/`KytyPS5` y `RPCSX` siguen experimentales/**sin confirmar** para homebrew SDL2 headless; `shadPS4` es solo PS4).
* **Verificación adoptada sin consola ni emulador:**
  1. Compilación limpia del ELF nativo de PS5 dentro de Docker (`clang-18` / `lld-18` + `ps5-payload-sdk`).
  2. Pruebas unitarias y de núcleo en host (`pytest`).
  3. Validación de datos y lógica ejecutando el target PC (`tools/ctl`) con el perfil y datos propios de `ps5` generados por `tools/snoot_source` desde `E:\snoot\snootgame\game` (regla D29).

---

## 4. Firmwares Más Recientes y Cargadores (2026-11-21)

* **Firmwares explotables para Ruta A:**
  * `3.00–4.51` (WebKit / BD-JB).
  * `7.61–10.01` (cadenas browser/kernel como *Relapse*).
  * `10.20–12.70` (vectores userland como *LuaCore* / *SWRR* + cargadores/HEN recientes; parches experimentales en curso hacia `13.60`).
* **Cargadores:**
  * **`ps5-payload-dev/elfldr`** (puerto TCP `9021`): cargador residente de ELF por red (`nc -q0 <PS5_IP> 9021 < snoot-ps5.elf`).
  * **`ps5-payload-dev/websrv`** (puerto `8080`) o **`Itemzflow` / `etaHEN`**: lanzadores locales desde `/data/homebrew/` si se desea entrada gráfica en lugar de enviar el ELF en cada sesión.

---

## 5. Fuentes Citadas (verificadas 2026-11-21)

1. `ps5-payload-dev/sdk`: `https://github.com/ps5-payload-dev/sdk` (2026-11-21).
2. `ps5-payload-dev/SDL`: `https://github.com/ps5-payload-dev/SDL` (2026-11-21).
3. `ps5-payload-dev/elfldr`, `klogsrv`, `websrv`: `https://github.com/ps5-payload-dev` (2026-11-21).
4. Estado de firmwares PS5 (`7.61–10.01`, `10.20–12.70`, `etaHEN`/`LuaCore`) y emuladores (`KytyPS5`, `RPCSX`, `shadPS4`): verificación web al 2026-11-21.
