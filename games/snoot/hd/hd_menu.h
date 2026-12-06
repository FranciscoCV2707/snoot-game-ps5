#pragma once

/* Menús HD con el diseño del juego original (T-890): título, opciones y
 * guardar/cargar para PS3 (1280x720) y PS4 (1920x1080), todo en fracciones de
 * SCREEN_W/SCREEN_H medidas de screens.rpy/gui.rpy (docs/pantallas-originales.md).
 *
 * Puerta: menú nativo 16:9 a resolución HD. Sin ella (PSP, Vita, PS2, PC sin perfil)
 * este header no declara nada y hd_menu.c compila vacío, así que los puertos
 * terminados no cambian (tools/profile/compare_shared_preproc.py). Es más estricta
 * que VN_HD_PORT de engine/app/main.c:41 a propósito —allí cubre motor; aquí solo los
 * menús que ya usan VN_VITA_NATIVE_MENU— y PS4 la activa al definir ese menú como PS3.
 *
 * Orden de pintado: el motor pinta la última capa (número bajo) encima y, dentro de
 * una capa, lo agregado primero queda arriba. El fondo de escena (draw_scene, capa
 * BG) taparía cualquier fondo de menú en su misma capa, así que fondo y velo van en
 * LAYER_FX (siempre entre escena e interfaz), arte en LAYER_BOX y texto en LAYER_TEXT.
 * Dentro de una capa los dibujos no se solapan (el pomo se añade antes que su barra,
 * único caso).
 */
#ifndef SNOOT_HD_MENUS
#if defined(VN_VITA_NATIVE_MENU) && defined(SCREEN_W) && SCREEN_W >= 1280
#define SNOOT_HD_MENUS 1
#else
#define SNOOT_HD_MENUS 0
#endif
#endif

#if SNOOT_HD_MENUS

/* "MENU%d[E]" de draw_title (engine/app/main.c) a cursor y epílogo; 0 si no es menú. */
int hd_menu_page(const char *page, int *cursor, int *epilogue);

/* Arte HD en DATA (tools/snoot_source/__main__.py); 1 si está todo cargado. */
int hd_title_ready(void);
int hd_options_ready(void);
int hd_slots_ready(void);

/* D25: libera todo lo HD al salir del menú al juego; recarga bajo demanda. */
void hd_menu_release(void);

/* Título en vivo con game_text[T_TITLE_START + i] (i < count): fondo, velo, logo y
 * botones con el cursor resaltado. Devuelve 1, o 0 sin arte (usar página horneada). */
int hd_draw_title(const char *const *items, int count, int cursor, int epilogue);

/* Hub Extras del original (screens.rpy:1172-1212): misma columna, logo y foco
 * que el título, sin panel ni destello ni aviso. n = 3 + capítulos (Ayuda,
 * Galería, [capítulos] y Volver). Devuelve 1, o 0 sin arte (como el título). */
int hd_draw_hub(const char *const *items, int n, int cursor, int epilogue);

/* Aviso de desbloqueo del original (screens.rpy main_menu 464-481): 0 = nada que
 * avisar; 1 = último capítulo extra, 2 = todos los finales, 3 = nuevos bonus.
 * Actualiza lo visto (como persistent.old_*); la primera llamada solo fija la base. */
int hd_notice_kind(unsigned endings, unsigned bonus, unsigned *seen_endings, unsigned *seen_bonus);
void hd_draw_notice(int kind);
/* Olvida el aviso/destello en curso al salir del título (como persistent.old_*:
 * a la vuelta ya no se repiten). */
void hd_notice_clear(void);

/* Opciones con el mismo modelo de 11 filas que update_options (engine/app/main.c):
 * dibuja musica/sfx con barras, el resto con etiqueta y valor. Devuelve 1. */
void hd_draw_options(int music_level, int sfx_level, int text_cps, int auto_forward, int transitions, int skip_unseen,
                     int skip_after_choices, int chapter_select, int cursor);

/* Guardar/cargar: parrilla 3x2 del original (gui.rpy:277-278, screens.rpy:726-816) con
 * textos ya formateados. Hasta 6 celdas (i: col=i%3, fila=i/3); textos en cian de slot
 * (gui.rpy:268-270: reposo #00E1FF, foco #00FF03) sobre fondo idle/hover.
 * Cableada desde draw_slots (engine/app/main.c) bajo SNOOT_HD_MENUS con las 6 ranuras
 * de la página visible (3 páginas de 18 en total): misma anchura (414) y paso
 * horizontal (429) del original; la tarjeta crece en vertical para que la miniatura
 * a ancho completo y los 3 textos quepan dentro con la fuente del port, y el paso
 * vertical crece igual, sin estirar y centrada en el área de contenido. Bajo la
 * parrilla dibuja la fila de páginas del original (`< 1 .. N >`, screens.rpy:781-806;
 * sin A/Q: el port no tiene auto/quick) con la actual en blanco, y el pie de botones
 * centrado con ella a la altura del sync, en vez del `1/3` de T-993. Sin miniaturas
 * (el guardado no trae thumbnail) y sin columna nav: piden formato y quedan fuera. */
void hd_draw_slots(const char *title, int cursor, int n, const char *const *num, const char *const *line1,
                   const char *const *line2, const char *footer, int page, int pages);

/* Indicador de salto del original (screens.rpy:1500-1514): caja arriba a la
 * izquierda con "Saltando" y tres flechas que parpadean en secuencia (transform
 * delayed_blink: ciclo de 1 s con desfases de 0, 0,2 y 0,4 s). `frame` es el
 * cuadro actual (video_frames): con 60 cuadros por ciclo reproduce sus tiempos.
 * Sin HD_SKIP.IMG en DATA pinta solo texto y flechas. D25: hd_skip_release libera
 * el arte al salir del salto; hd_menu_release también lo cubre. */
void hd_draw_skip(int frame);
void hd_skip_release(void);

/* Estilo del menú Epílogo (T-1102): lo sirve engine/app/main.c, donde viven
 * endings_mask y la preferencia persistida (el módulo HD no los ve). Escribe
 * 1/0 en unlocked (final de oro e4of4 visto) y en style (preferencia). */
void hd_menu_style(int *unlocked, int *style);

/* Columna de navegación izquierda del original (screens.rpy `navigation`, gui.rpy
 * notMM_navigation_xpos=60, spacing 6): solo entradas que existen en el port (sin
 * Historial/Borrar/Mods; sin Salir: la consola no sale al sistema). Colores de
 * texto de botón (gui.rpy:203-207): reposo #D5D507, foco #00FF03, actual blanco.
 * Ids de entrada; los usa engine/app/main.c para armar la lista y activar. */
enum { HD_NAV_HISTORY, HD_NAV_SAVE, HD_NAV_LOAD, HD_NAV_OPTIONS, HD_NAV_CHAPTER, HD_NAV_BACK, HD_NAV_TITLE, HD_NAV_HELP, HD_NAV_COUNT };
const char *hd_nav_label(int id);
void hd_draw_nav(const char *const *items, int n, int cur, int focus);

/* Ayuda del mando (gamepad_help, screens.rpy:1341-1367): dos columnas como las
 * opciones (hd_options_rows): botón del port a la izquierda y descripción en el
 * español de tl/es a la derecha. Solo botones reales (X avanzar/elegir, Cruz
 * navegar, Start pausa, R1 saltar, O volver, Triángulo borrar, L1/R1 páginas);
 * sin Calibrate, rollback ni ocultar interfaz. */
int hd_help_ready(void);
void hd_draw_help(void);

/* Confirmación modal del original (screens.rpy:1404-1434, style confirm_frame 1444):
 * velo, marco centrado con bordes/padding de 60, mensaje centrado y botones Sí/No
 * de 450x49 separados 150 con texto centrado. cursor 0 = Sí, 1 = No. */
int hd_confirm_ready(void);
void hd_draw_confirm(const char *message, int cursor);

/* Geometría pura (fracciones de la vista) para las pruebas. */
void hd_title_rects(int *btn_x, int *btn_y, int *btn_pitch, int *logo_x, int *logo_y);
void hd_options_rows(int *x, int *value_x, int *top, int *pitch, int *head);
void hd_content_rects(int *left, int *right);
int hd_opt_group(int i);
int hd_opt_row_y(int i, int top, int pitch, int head);
void hd_nav_rects(int n, int *x, int *top, int *pitch);
void hd_confirm_rects(int msg_w, int msg_h, int *x0, int *y0, int *w, int *h);
void hd_slots_rects(int card_w, int card_h, int n, int *x0, int *y0, int *pitch_x, int *pitch_y);
void hd_slots_pages_rects(int pages, int *x, int *y, int *w);

#else
typedef unsigned hd_menu_guard_t;
#endif
