#pragma once

/* Galería HD y capítulos extra con el diseño del juego original (T-969):
 * pestañas y rejilla continua de la pantalla `cg_gallery` (§6 de
 * docs/pantallas-originales.md) y lista de la pantalla `ex_ch_menu` (§7), para
 * PS3 (1280x720) y PS4/PS5 (1920x1080), todo en fracciones de SCREEN_W/SCREEN_H
 * medidas del original (cg_gallery.rpy, extra_chapters_menu.rpy).
 *
 * Puerta: igual que hd_menu.h (menú nativo 16:9 a resolución HD). Sin ella este
 * header no declara nada y hd_gallery.c compila vacío, así que los puertos
 * terminados no cambian (tools/profile/compare_shared_preproc.py, T-963).
 * Reusa el arte y la geometría de hd_menu por su API pública (fondo, marco,
 * columna de navegación); lo que el renderer no puede escalar (miniaturas
 * 432x243, botones 460x116 con zoom 0.9) se hornea en tools/snoot_source.
 *
 * Orden de pintado: igual que hd_menu.h (fondo y marco en LAYER_FX, arte en
 * LAYER_BOX, texto en LAYER_TEXT; la barra de scroll en LAYER_TEXT como el
 * marco de confirmación).
 */
#ifndef SNOOT_HD_MENUS
#if defined(VN_VITA_NATIVE_MENU) && defined(SCREEN_W) && SCREEN_W >= 1280
#define SNOOT_HD_MENUS 1
#else
#define SNOOT_HD_MENUS 0
#endif
#endif

#if SNOOT_HD_MENUS

/* Geometría pura (fracciones de la vista) para las pruebas. */

/* Miniatura de la rejilla: vbox de 432x243 (cg_gallery.rpy:8-9) vista con el
 * zoom 0.95 del transform (410x231 a 1080p, 273x153 a 720p: medido en
 * tests/reference, rachas de tapa de 408-410 px con paso 429-431). El renderer
 * no escala: GT###.IMG ya viene horneado a este tamaño. */
void hd_gallery_thumb(int *w, int *h);

/* Fila de pestañas (hbox xalign 0.5, spacing 80; cg_gallery.rpy:117-123). */
void hd_gallery_tab_row(int *y, int *spacing);

/* Rejilla de 4 columnas (vpgrid, spacing 20; cg_gallery.rpy:143-156): origen de
 * la primera celda y paso, con el zoom 0.95 ya aplicado a posiciones y tamaño
 * (medido: x0 47 a 1080p / 31 a 720p, paso 429 / 285, y0 79 / 53). */
void hd_gallery_grid(int *x0, int *y0, int *pitch_x, int *pitch_y);

/* Ventana visible bajo las pestañas y filas que caben en ella. */
void hd_gallery_viewport(int *top, int *height, int *rows_visible);

/* Primera fila visible: el scroll sigue al cursor, sin estado nuevo (al
 * cambiar de pestaña el cursor vuelve a 0 y el scroll se resetea solo,
 * cg_gallery.rpy:130-132). */
int hd_gallery_first_row(int count, int cursor);

/* Barra vertical (18 de ancho, solo con 4 o más filas; cg_gallery.rpy:143-144):
 * rectángulo del pulgar violeta; la pista es transparente como en el original
 * (medido: pulgar 112,137,255 al borde derecho, a toda la altura). */
void hd_gallery_scrollbar(int rows, int first, int visible, int *x, int *y, int *w, int *h);

/* Columna derecha de capítulos extra (viewport xpos 1400, ypos 200, xmaximum
 * 540, ymaximum 0.8; vbox spacing 12; extra_chapters_menu.rpy:79-94). Botones de
 * la plantilla del título con zoom 0.9 (460x116). */
void hd_extras_rects(int *x, int *y, int *w, int *max_h, int *spacing, int *btn_w, int *btn_h);

/* Primera fila visible de la lista de extras (sigue al cursor). */
int hd_extras_first_row(int n, int cursor, int rows_visible);

/* Arte HD en DATA (tools/snoot_source/__main__.py + gallery.py); 1 si está todo
 * cargado. La galería trae fondo sin velo + marco + tapa; los extras, fondo +
 * velo + logo + botón (como el título). Sin arte devuelven 0 (caer al nativo). */
int hd_gallery_ready(void);
int hd_extras_ready(void);

/* D25: libera todo lo HD de galería/extras (miniaturas incluidas) al salir. */
void hd_gallery_release(void);

/* Pestañas con la última ("Return"); active es la pestaña de datos (-1 si
 * ninguna). Los nombres se muestran en el español del original (gal_tab_text:
 * tl/es/screens.rpy). Colores de textbutton (gui.rpy:201-207): reposo #D5D507,
 * activa blanca. Devuelve 1, o 0 sin arte. */
int hd_gallery_draw_tabs(const char *const *names, int n, int active);

/* Celda thumb (índice de GT###.IMG) o tapa GLOCK si locked. Con cursor y sin
 * bloqueo, borde verde; la tapa nunca lleva borde (cg_gallery.rpy:181-185).
 * Devuelve 1, o 0 sin arte. */
int hd_gallery_draw_cell(int x, int y, int thumb, int locked, int cursor);

/* Lista de extras: items[0] es "Return" (literal del original, sin traducir),
 * luego capítulos y "???" bloqueados sin acción. Texto 34 blanco centrado
 * sobre el botón; epilogue elige la plantilla de epílogo. Devuelve 1, o 0 sin
 * arte. */
int hd_extras_draw(const char *const *items, int n, int cursor, int epilogue);

#else
typedef unsigned hd_gallery_guard_t;
#endif
