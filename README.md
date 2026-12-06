<div align="center">

# Snoot Game para PS5

**Port no oficial en español para PlayStation 5**

Hecho por **Pako Tako** · Adaptado directamente desde el código fuente original de Snoot Game

![Plataforma](https://img.shields.io/badge/plataforma-PlayStation%205-1f3b8f)
![Idioma](https://img.shields.io/badge/idioma-espa%C3%B1ol-2ea44f)
![Motor](https://img.shields.io/badge/motor-C%20%2B%20SDL2%20%2B%20ps5--payload--sdk-6f42c1)
![Estado](https://img.shields.io/badge/estado-sin%20probar%20en%20consola-orange)

[Capturas](#capturas) · [Instalación](#instalación) · [Controles](#controles) · [Compilar](#compilar-desde-el-código)

[Descargar el paquete homebrew](https://github.com/FranciscoCV2707/snoot-game-ps5/releases/latest)

</div>

---

## El proyecto

Una adaptación nativa de **Snoot Game** para PlayStation 5. El juego se compila desde el código fuente original de Ren'Py y genera sus propios recursos a 1920×1080; no depende de ningún otro port ni reutiliza gráficos reducidos.

> **Versión preliminar.** No hay un emulador de PS5 que ejecute homebrew, así que este port todavía no se ha probado en una consola. La historia completa se verifica en PC con el mismo perfil de datos y la misma resolución que usa la PS5; de ahí salen las capturas. Si lo pruebas en una PS5, los reportes son bienvenidos.

## Capturas

<p align="center">
  <img src="docs/img/ps5-menu.jpg" width="420" alt="Menú principal">
  <img src="docs/img/ps5-escena-1.jpg" width="420" alt="Llegada a la escuela, con diálogo">
  <br><sub>Menú principal y la llegada a la escuela.</sub>
</p>

<p align="center">
  <img src="docs/img/ps5-escena-2.jpg" width="420" alt="Estudiantes en la entrada de la escuela">
  <img src="docs/img/ps5-escena-3.jpg" width="420" alt="Primer encuentro con Fang y Trish">
  <br><sub>Escenas con diálogo a 1920×1080.</sub>
</p>

<p align="center">
  <img src="docs/img/ps5-opciones.jpg" width="420" alt="Pantalla de opciones">
  <img src="docs/img/ps5-guardado.jpg" width="420" alt="Pantalla para guardar partida">
  <br><sub>Opciones y guardado de partidas.</sub>
</p>

<sub>Capturas del port ejecutado en PC con el perfil de datos de PS5.</sub>

## Qué incluye

- Historia completa en español, con las cuatro rutas y los capítulos extra; las imágenes opcionales están activadas.
- Arte del juego original a 1920×1080, con las pantallas del original (menú, opciones, galería, extras).
- La caja de diálogo, el nombre y el texto se desvanecen juntos en los cambios de escena, como en el original.
- El teléfono y el teclado en pantalla del capítulo 13D, adaptados al mando.
- Guardado de partidas, galería y opciones en `/data/snoot/save`.

## Instalación

Descarga `SnootGame-PS5-homebrew.zip` de la sección **[Releases](https://github.com/FranciscoCV2707/snoot-game-ps5/releases/latest)** y extráelo. Necesitas una PS5 con firmware vulnerable y el cargador `elfldr` (puerto 9021).

1. Copia la carpeta `data/snoot` del paquete a `/data/snoot/` de la PS5 por FTP.
2. Abre el juego de una de estas formas:
   - Por red: `nc -q0 <IP_PS5> 9021 < snoot_ps5.elf`.
   - Con icono: copia la carpeta `SNOT00001` a `/data/homebrew/` y ábrelo desde un lanzador homebrew (websrv, Nativehbl, ProsperoStore, Itemzflow).

El paquete no trae un `.pkg` instalable; `LEEME.txt` explica las opciones.

## Controles

| DualSense | Acción |
|:---:|---|
| ✕ | Aceptar y avanzar el texto |
| ◯ | Volver o cancelar |
| Cruceta / stick izquierdo | Navegar y elegir |
| OPTIONS | Abrir la pausa, guardar y cargar |
| R1 | Saltar texto ya leído |
| □ | Ocultar o mostrar la caja de diálogo |

**Teclado del capítulo 13D:** ✕ escribe la tecla, ◯ borra, L1 cambia a mayúsculas y OPTIONS termina.
**Teléfono:** la cruceta desplaza los mensajes y R1 acelera el desplazamiento.
**Selector de capítulos (desarrollo):** en la pantalla del título, mantén L1 + R1 y pulsa el panel táctil.

## Compilar desde el código

### Requisitos

- Windows 10/11 y Python 3.12.
- Docker Desktop: el toolchain es la imagen local `snoot-ps5-toolchain`, que `build.py` crea desde `platforms/ps5/Dockerfile`.
- FFmpeg, con `ffmpeg` y `ffprobe` en `PATH`.
- Una copia legal del juego original. El repositorio busca `E:\snoot\snootgame\game` por defecto.

El repositorio no contiene los guiones, imágenes, música ni demás archivos originales. Debes tenerlos localmente para generar los datos.

### Pasos (PowerShell)

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r requirements.txt

# Genera los datos desde el juego original y compila
python platforms\ps5\build.py

# Arma el paquete homebrew
python platforms\ps5\package.py
```

El ejecutable queda en `build/ps5/snoot_ps5.elf`; el paquete en `dist/ps5/SnootGame-PS5-homebrew.zip`. La guía de [compilación para PS5](docs/platforms/ps5.md) documenta el toolchain, los controles, el guardado y las pruebas.

## Créditos y licencias

**Port para PS5:** Pako Tako.

**Juego original, historia, arte, música y traducción:** Cavemanon y colaboradores. Snoot Game pertenece a sus autores originales. Este port no es oficial ni está afiliado con Cavemanon ni con Sony.

Consulta [`CREDITS.md`](CREDITS.md) y [`docs/licencias.md`](docs/licencias.md) para los créditos y requisitos de distribución.

---

<div align="center"><sub>Proyecto de fans · El juego original pertenece a sus respectivos autores.</sub></div>
