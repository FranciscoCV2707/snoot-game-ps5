<div align="center">

# Snoot Game para PS5

**Port no oficial en español para PlayStation 5**

Hecho por **Pako Tako** · Adaptado directamente desde el código fuente original de Snoot Game

![Plataforma](https://img.shields.io/badge/plataforma-PlayStation%205-1f3b8f)
![Idioma](https://img.shields.io/badge/idioma-espa%C3%B1ol-2ea44f)
![Estado](https://img.shields.io/badge/estado-sin%20probar%20en%20consola-orange)

</div>

---

## El proyecto

Una adaptación nativa de **Snoot Game** para PlayStation 5. El juego se compila desde el código fuente original de Ren'Py y genera sus propios recursos a 1920×1080; no depende de ningún otro port ni reutiliza gráficos reducidos.

Motor: C + SDL2 + ps5-payload-sdk.

> Este port es un proyecto de fans. No hay emulador de PS5: el port se compila y se prueba en PC con el perfil `ps5`; todavía falta validarlo en una PS5 física.

## Qué incluye

- Historia completa en español, con las cuatro rutas y los capítulos extra; las imágenes opcionales están activadas.
- Arte del juego original a 1920×1080, con las pantallas del original (menú, opciones, galería, extras).
- La caja de diálogo, el nombre y el texto se desvanecen juntos en los cambios de escena, como en el original.
- Guardado de partidas, galería y opciones.

## Instalación

1. Necesitas una PS5 con firmware vulnerable y el cargador `elfldr` (puerto 9021).
2. Copia la carpeta `data/snoot` del paquete a `/data/snoot/` por FTP.
3. Envía el juego por red: `nc -q0 <IP_PS5> 9021 < snoot_ps5.elf`, o copia la carpeta `SNOT00001` a `/data/homebrew/` para abrirlo con icono desde un lanzador homebrew.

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

# Arma el paquete instalable
python platforms\ps5\package.py
```

El ejecutable queda en `build/ps5/snoot_ps5.elf`; el paquete instalable en `dist/ps5/SnootGame-PS5-homebrew.zip`. La guía de [compilación para PS5](docs/platforms/ps5.md) documenta el toolchain, los controles, el guardado y las pruebas.

## Créditos y licencias

Snoot Game pertenece a Cavemanon y sus colaboradores. Este port no es oficial ni está afiliado con Cavemanon ni con Sony. Consulta [CREDITS.md](CREDITS.md) y [docs/licencias.md](docs/licencias.md).
