#pragma once

#include "hd_menu.h"

/* Historial de diálogos HD (T-1119, screens.rpy history:1087-1168): contenido
 * + rótulo; la columna de navegación la dibuja main.c con hd_draw_nav como en
 * las demás pantallas. Sin arte nuevo: velo y fondo del sistema (D25: los
 * libera hd_menu_release con el resto).
 *
 * Geometría medida del original: área de contenido 480-1890 como las demás
 * (hd_content_rects), ventana 195-1035 (top_padding 180 + margin 15,
 * bottom_padding 45), nombres a la derecha hasta 707 y texto en 731 con ancho
 * 1112, paso 50 entre entradas (gui.history_spacing).
 */
#if SNOOT_HD_MENUS

/* Ventana (arriba/abajo), alto de línea y paso entre entradas. */
void hd_history_rects(int *top, int *bottom, int *line_h, int *spacing);
/* Líneas que ocupa text refluido al ancho de la columna. */
int hd_history_entry_lines(const char *text);
/* Contenido desde la entrada first (0 = más antigua): fondo, velo, rótulo y
 * filas que quepan; con 0 entradas, el aviso de vacío. Devuelve 1. */
int hd_history_draw(int count, int first);
/* Registro (main.c lo alimenta en start_say): total, texto de la entrada i
 * (NULL fuera de rango), alta y vaciado. */
int hd_history_count(void);
const char *hd_history_text(int index);
void hd_history_push(const char *name, const char *text, int r, int g, int b);
void hd_history_clear(void);

#else
typedef unsigned hd_history_guard_t;
#endif
