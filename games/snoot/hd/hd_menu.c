#include "hd_menu.h"

#if SNOOT_HD_MENUS

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "img.h"
#include "text.h"
#include "ui_text.h"
#include "video.h"
#include "vn_platform.h"

/* API por enlace del backend SDL, como en games/snoot/psp_menu.c:50. */
extern void img_release(Image *image);

/* save.c resuelve el mismo directorio de guardado para leer thumbNN.bin. */
extern void save_thumb_path(int slot, char *out, size_t n);

/* T-1102: el estilo real lo sirve engine/app/main.c (puerta oro + preferencia);
 * sin main.c enlazado (bancos que solo dibujan) no hay desbloqueo ni estilo.
 * main.c y los bancos con modo estilo traen la definicion fuerte. */
__attribute__((weak)) void hd_menu_style(int *unlocked, int *style)
{
	if (unlocked)
		*unlocked = 0;
	if (style)
		*style = 0;
}

/* Miniaturas (T-1017): definidas abajo; se declaran para hd_menu_release (D25). */
void hd_thumbs_drop(void);

typedef struct {
	const char *file;
	Image img;
} HdArt;

enum {
	HD_TITLE_BG,
	HD_TITLE_VEIL,
	HD_TITLE_BTN,
	HD_TITLE_BTN_E,
	HD_EPILOGUE_BG,
	HD_LOGO,
	HD_GAME_VEIL,
	HD_CHECK,
	HD_CHECK_SEL,
	HD_SLIDER_BAR,
	HD_SLIDER_THUMB,
	HD_SLIDER_BAR_HOVER,
	HD_SLIDER_THUMB_HOVER,
	HD_SLOT_IDLE,
	HD_SLOT_HOVER,
	HD_CONFIRM_VEIL,
	HD_SYS_BG,
	HD_SKIP,
	HD_ART_COUNT
};

static HdArt hd_art[HD_ART_COUNT] = {
    {"HD_TITLE_BG.IMG", {0}},           {"HD_TITLE_VEIL.IMG", {0}},   {"HD_TITLE_BTN.IMG", {0}},
    {"HD_TITLE_BTN_E.IMG", {0}},        {"HD_EPILOGUE_BG.IMG", {0}},  {"HD_LOGO.IMG", {0}},
    {"HD_GAME_VEIL.IMG", {0}},          {"HD_CHECK.IMG", {0}},        {"HD_CHECK_SEL.IMG", {0}},
    {"HD_SLIDER_BAR.IMG", {0}},         {"HD_SLIDER_THUMB.IMG", {0}}, {"HD_SLIDER_BAR_HOVER.IMG", {0}},
    {"HD_SLIDER_THUMB_HOVER.IMG", {0}}, {"HD_SLOT_IDLE.IMG", {0}},    {"HD_SLOT_HOVER.IMG", {0}},
    {"HD_CONFIRM_VEIL.IMG", {0}},       {"SYSTEM_MENU.IMG", {0}},     {"HD_SKIP.IMG", {0}},
};

static int hd_load(int id)
{
	int size;
	uint8_t *data;
	int result;

	if (hd_art[id].img.loaded)
		return 1;
	size = vn_ops->file_size(hd_art[id].file);
	if (size <= 32 || size > SCREEN_W * SCREEN_H * 4 + 64)
		return 0;
	data = malloc((size_t)size);
	if (!data)
		return 0;
	result = vn_ops->file_read(hd_art[id].file, data, size);
	result = result == size ? img_load(&hd_art[id].img, data, size, 0, 0, 0) : -1;
	free(data);
	return result == 0;
}

/* D25: al salir del menú al juego (o si un listo queda a medias) no queda nada HD
 * residente; todo se recarga bajo demanda con hd_load. */
void hd_menu_release(void)
{
	int id;

	for (id = 0; id < HD_ART_COUNT; id++)
		if (hd_art[id].img.loaded) {
			img_release(&hd_art[id].img);
			memset(&hd_art[id].img, 0, sizeof(hd_art[id].img));
		}
	hd_thumbs_drop();
}

/* Miniaturas de ranuras (T-1017): un fichero thumbNN.bin por ranura junto a las copias A/B (el formato de 23296 no
 * cambia). Caché de la página visible: se carga al dibujar la rejilla y se libera al cambiar de página o salir
 * (D25). Sin fichero la tarjeta queda como hoy. */
#define HD_THUMB_SLOTS 6

static Image hd_thumb_img[HD_THUMB_SLOTS];
static int hd_thumb_first = -1;

void hd_thumb_size(int *w, int *h)
{
	/* Como el original (gui.rpy:273-274): miniatura 16:9 del ancho de la tarjeta. */
	*w = SCREEN_W * 384 / 1920;
	*h = *w * 9 / 16;
}

void hd_thumbs_drop(void)
{
	int i;

	for (i = 0; i < HD_THUMB_SLOTS; i++)
		if (hd_thumb_img[i].loaded) {
			img_release(&hd_thumb_img[i]);
			memset(&hd_thumb_img[i], 0, sizeof(hd_thumb_img[i]));
		}
#ifdef VN_TRACE
	if (hd_thumb_first >= 0) {
		printf("thumbs: dropped first=%d\n", hd_thumb_first);
		fflush(stdout);
	}
#endif
	hd_thumb_first = -1;
}

/* Carga thumbNN.bin como textura; 0 si no hay (la tarjeta queda como hoy). */
static int hd_thumb_load(int slot, Image *img)
{
	char tp[600];
	FILE *f;
	long z;
	uint8_t *data;
	int ok = 0;

	memset(img, 0, sizeof(*img));
	if (slot < 0 || slot > 99)
		return 0;
	save_thumb_path(slot, tp, sizeof(tp));
	f = fopen(tp, "rb");
	if (!f)
		return 0;
	fseek(f, 0, SEEK_END);
	z = ftell(f);
	if (z > 40 && z < 512 * 1024) {
		rewind(f);
		data = malloc((size_t)z);
		if (data) {
			if (fread(data, 1, (size_t)z, f) == (size_t)z && img_load(img, data, (int)z, 0, 0, 0) == 0 &&
			    img->loaded && img->full_w >= 16 && img->full_h >= 16)
				ok = 1;
			else {
				img_release(img);
				memset(img, 0, sizeof(*img));
			}
			free(data);
		}
	}
	fclose(f);
	return ok;
}

/* Dibuja la miniatura encajada en el hueco (bx, by, bw, bh) sin deformar, centrada. */
static void hd_draw_thumb(int bx, int by, int bw, int bh, int i)
{
	int tw = hd_thumb_img[i].full_w;
	int th = hd_thumb_img[i].full_h;
	int zoom = bw * 64 / tw;
	int dw, dh, z2;

	z2 = bh * 64 / th;
	if (z2 < zoom)
		zoom = z2;
	if (zoom < 1)
		zoom = 1;
	dw = tw * zoom / 64;
	dh = th * zoom / 64;
	img_draw_ex(&hd_thumb_img[i], LAYER_BOX, bx + (bw - dw) / 2, by + (bh - dh) / 2, 0, zoom, 128, 128, 128);
}

/* Etiqueta (variante 2, nombre) y cuerpo; sin variantes cae a la fuente base. */
static void hd_label(int layer, int x, int y, const char *text, int r, int g, int b)
{
#ifdef VN_FONT_VARIANTS
	font_draw_variant(layer, x, y, text, 2, r, g, b);
#else
	font_draw(layer, x, y, text, r, g, b);
#endif
}

static int hd_label_width(const char *text)
{
#ifdef VN_FONT_VARIANTS
	return font_width_variant(text, 2);
#else
	return font_width(text);
#endif
}

int hd_menu_page(const char *page, int *cursor, int *epilogue)
{
	if (!page || page[0] != 'M' || page[1] != 'E' || page[2] != 'N' || page[3] != 'U')
		return 0;
	if (page[4] < '0' || page[4] > '9')
		return 0;
	*cursor = page[4] - '0';
	*epilogue = 0;
	if (page[5] == 'E' && page[6] == '\0')
		*epilogue = 1;
	else if (page[5] != '\0')
		return 0;
	return 1;
}

void hd_title_rects(int *btn_x, int *btn_y, int *btn_pitch, int *logo_x, int *logo_y)
{
	int btn_h = hd_art[HD_TITLE_BTN].img.loaded ? hd_art[HD_TITLE_BTN].img.full_h : SCREEN_H * 129 / 1080;

	/* Columna del original (T-1087, medida en tests/reference): x 1350 (900),
	 * no 1247 (ese es el borde del velo). */
	*btn_x = SCREEN_W * 1350 / 1920;
	*btn_y = SCREEN_H * 245 / 1080;
	*btn_pitch = btn_h + SCREEN_H * 10 / 1080;
	/* Glifos del logo alineados con el original (medido en tests/reference): el arte
	 * trae 94 px transparentes arriba y 50 a la izquierda (637x273 a 1080p). */
	*logo_x = SCREEN_W * 1274 / 1920;
	*logo_y = -SCREEN_H * 34 / 1080;
}

int hd_title_ready(void)
{
	int ok;

	/* Todo o nada (T-919/2): si falta un asset intermedio no queda nada residente. */
	ok = hd_load(HD_TITLE_BG);
	ok = hd_load(HD_TITLE_VEIL) && ok;
	ok = hd_load(HD_TITLE_BTN) && ok;
	ok = hd_load(HD_LOGO) && ok;
	hd_load(HD_TITLE_BTN_E);
	if (!ok)
		hd_menu_release();
	return ok;
}

/* bonus_flash + aviso (T-1083, screens.rpy:402-419,464-481): al estrenar
 * desbloqueo, el botón Bonus parpadea ×4 (rampa 0.30 s easeout + pausa 0.133 s)
 * y el aviso se queda 6.00 s + 0.65 s de salida. La rampa 5x→1x se aproxima con
 * velo blanco en dos pasos (los rects solo tienen alfa 0/128/255) y la salida
 * del aviso cae entera al final (sin alfa en los textos). A 60 fps: rampa 18
 * cuadros, pausa 8, aviso 360+39. */
#define HD_FLASH_RAMP  18
#define HD_FLASH_HOLD  8
#define HD_FLASH_TIMES 4
#define HD_NOTICE_SHOW 360
#define HD_NOTICE_TAIL 39
static int bonus_kind, bonus_start;
static unsigned bonus_tick;

static void hd_flash_overlay(int x, int y, int w, int h)
{
	int t, alpha, left, ease_num, tint_num;

	if (!bonus_kind ||
	    bonus_tick - (unsigned)bonus_start >= (unsigned)((HD_FLASH_RAMP + HD_FLASH_HOLD) * HD_FLASH_TIMES))
		return;
	t = (int)((bonus_tick - (unsigned)bonus_start) % (unsigned)(HD_FLASH_RAMP + HD_FLASH_HOLD));
	if (t >= HD_FLASH_RAMP)
		return;
	/* easeout_cubic con enteros: ease = 1-(1-u)^3, tinte = 5-4*ease. */
	left = HD_FLASH_RAMP - t;
	ease_num = HD_FLASH_RAMP * HD_FLASH_RAMP * HD_FLASH_RAMP - left * left * left;
	tint_num = 5 * HD_FLASH_RAMP * HD_FLASH_RAMP * HD_FLASH_RAMP - 4 * ease_num;
	alpha = (tint_num - HD_FLASH_RAMP * HD_FLASH_RAMP * HD_FLASH_RAMP) * 255 /
	        (4 * HD_FLASH_RAMP * HD_FLASH_RAMP * HD_FLASH_RAMP);
	if (alpha >= 192)
		video_rect(LAYER_BOX, x, y, w, h, 255, 255, 255, 0);
	else if (alpha >= 64)
		video_rect(LAYER_BOX, x, y, w, h, 255, 255, 255, 1);
}

/* Foco del original (T-1087, medido en tests/reference): botón claro con borde
 * blanco; el reposo es la plantilla sola sobre el velo. El degradado no se
 * puede reproducir (rects planos): relleno claro intermedio; la plantilla
 * aporta su brillo superior y el borde azul. */
#define HD_TITLE_FOCUS_EDGE (SCREEN_W * 6 / 1920)

static void hd_title_focus(int x, int y, int w, int h)
{
	int edge = HD_TITLE_FOCUS_EDGE;

	video_rect(LAYER_BOX, x - edge, y - edge, w + 2 * edge, edge, 255, 255, 255, 0);
	video_rect(LAYER_BOX, x - edge, y + h, w + 2 * edge, edge, 255, 255, 255, 0);
	video_rect(LAYER_BOX, x - edge, y, edge, h, 255, 255, 255, 0);
	video_rect(LAYER_BOX, x + w, y, edge, h, 255, 255, 255, 0);
	video_rect(LAYER_BOX, x, y, w, h, 168, 180, 240, 0);
}

/* Rótulo de pantalla (game_menu_label, gui.rpy:646-653): magenta con contorno
 * negro de 2 (gui.label_text_outlines, gui.rpy:111), como el original. Variante 5
 * (titulo 75 a 1080p, gui.rpy:651). El color va en escala PS1 (128 = neutro,
 * draw_glyph lo dobla): 81,1,80 rinde #A2029F (gui.accent_color, gui.rpy:44). En
 * una capa lo agregado primero queda arriba: el centro va primero y el contorno
 * después (debajo), igual que hd_focus_label (T-1100). */
void hd_title_label(int x, int y, const char *text)
{
#ifdef VN_FONT_VARIANTS
	int o = SCREEN_W * 2 / 1920;

	font_draw_variant(LAYER_TEXT, x, y, text, 5, 81, 1, 80);
	font_draw_variant(LAYER_TEXT, x - o, y, text, 5, 0, 0, 0);
	font_draw_variant(LAYER_TEXT, x + o, y, text, 5, 0, 0, 0);
	font_draw_variant(LAYER_TEXT, x, y - o, text, 5, 0, 0, 0);
	font_draw_variant(LAYER_TEXT, x, y + o, text, 5, 0, 0, 0);
#else
	hd_label(LAYER_TEXT, x, y, text, 81, 1, 80);
#endif
}

/* Texto en foco con contorno oscuro (T-1100, medido): sin él, el blanco sobre
 * el botón claro no se lee; el original lo trae (1 px a 720p). En una capa lo
 * agregado primero queda arriba: el blanco va primero y el contorno después
 * (debajo), asomando por los bordes. */
static void hd_focus_label(int layer, int x, int y, const char *text)
{
	int o = SCREEN_W * 2 / 1920;

	hd_label(layer, x, y, text, 255, 255, 255);
	hd_label(layer, x - o, y, text, 40, 44, 72);
	hd_label(layer, x + o, y, text, 40, 44, 72);
	hd_label(layer, x, y - o, text, 40, 44, 72);
	hd_label(layer, x, y + o, text, 40, 44, 72);
}

int hd_draw_title(const char *const *items, int count, int cursor, int epilogue)
{
	int btn_x, btn_y, pitch, logo_x, logo_y, i;
	int bg, btn, style = 0;

	if (!hd_title_ready() || count > 5)
		return 0;
	/* T-1102: el estilo Epílogo usa el mismo arte que el menú bonus (fondo
	 * "big ending" y botones template_idle_epilogue), pero sin el velo que
	 * oscurece el título normal, como el original (screens.rpy:441-448). */
	hd_menu_style(0, &style);
	/* T-919/3: sin arte de epílogo cae al título normal, no a la página horneada. */
	bg = (epilogue || style) && hd_load(HD_EPILOGUE_BG) ? HD_EPILOGUE_BG : HD_TITLE_BG;
	btn = (epilogue || style) && hd_art[HD_TITLE_BTN_E].img.loaded ? HD_TITLE_BTN_E : HD_TITLE_BTN;
	if (!style)
		img_draw(&hd_art[HD_TITLE_VEIL].img, LAYER_FX, 0, 0);
	img_draw(&hd_art[bg].img, LAYER_FX, 0, 0);
	hd_title_rects(&btn_x, &btn_y, &pitch, &logo_x, &logo_y);
	img_draw(&hd_art[HD_LOGO].img, LAYER_TEXT, logo_x, logo_y);
	for (i = 0; i < count; i++) {
		int selected = i == cursor;
		int y = btn_y + i * pitch;
		int w = hd_art[btn].img.full_w;
		int h = hd_art[btn].img.full_h;
		int tx = btn_x + (w - hd_label_width(items[i])) / 2;
		int ty = y + (h - font_line_height()) / 2;

		if (selected)
			hd_title_focus(btn_x, y, w, h);
		img_draw(&hd_art[btn].img, LAYER_BOX, btn_x, y);
		if (i == 1 && bonus_kind)
			hd_flash_overlay(btn_x, y, w, h);
		/* Texto siempre blanco como el original (medido: ni el foco es verde);
		 * en foco con contorno para que se lea sobre el botón claro. */
		if (selected)
			hd_focus_label(LAYER_TEXT, tx, ty, items[i]);
		else
			hd_label(LAYER_TEXT, tx, ty, items[i], 255, 255, 255);
	}
	return 1;
}

/* Hub Extras del original (screens.rpy:1172-1212, extras + extrasnavigation):
 * misma columna de botones, logo y foco que el título; sin panel (el panel
 * extras_submenu_panel.png solo sale en los submenús help/about, screens.rpy:
 * 675-677 y 1229-1231) y sin destello ni aviso (son del main_menu, 402-481).
 * La parte alta es la del título: el original la clava con el Null(0,129)
 * final y el ypos 991 + 139*multi (medido en capturas del original: misma
 * parte alta con y sin selector de capítulos). n = 3 + capítulos (Ayuda,
 * Galería, [capítulos] y Volver; Acerca de y Mods no aplican en consola). */
int hd_draw_hub(const char *const *items, int n, int cursor, int epilogue)
{
	int btn_x, btn_y, pitch, logo_x, logo_y, i;
	int bg, btn, style = 0;

	if (n != 3 && n != 4)
		return 0;
	if (!hd_title_ready())
		return 0;
	/* Como el título (T-1102): en estilo Epílogo, fondo "big ending" sin velo
	 * y botones template_idle_epilogue; sin arte de epílogo cae al normal. */
	hd_menu_style(0, &style);
	bg = (epilogue || style) && hd_load(HD_EPILOGUE_BG) ? HD_EPILOGUE_BG : HD_TITLE_BG;
	btn = (epilogue || style) && hd_art[HD_TITLE_BTN_E].img.loaded ? HD_TITLE_BTN_E : HD_TITLE_BTN;
	if (!style)
		img_draw(&hd_art[HD_TITLE_VEIL].img, LAYER_FX, 0, 0);
	img_draw(&hd_art[bg].img, LAYER_FX, 0, 0);
	hd_title_rects(&btn_x, &btn_y, &pitch, &logo_x, &logo_y);
	img_draw(&hd_art[HD_LOGO].img, LAYER_TEXT, logo_x, logo_y);
	for (i = 0; i < n; i++) {
		int selected = i == cursor;
		int y = btn_y + i * pitch;
		int w = hd_art[btn].img.full_w;
		int h = hd_art[btn].img.full_h;
		int tx = btn_x + (w - hd_label_width(items[i])) / 2;
		int ty = y + (h - font_line_height()) / 2;

		if (selected)
			hd_title_focus(btn_x, y, w, h);
		img_draw(&hd_art[btn].img, LAYER_BOX, btn_x, y);
		/* Texto siempre blanco como el original; en foco con contorno para
		 * que se lea sobre el botón claro (T-1100). */
		if (selected)
			hd_focus_label(LAYER_TEXT, tx, ty, items[i]);
		else
			hd_label(LAYER_TEXT, tx, ty, items[i], 255, 255, 255);
	}
	return 1;
}

void hd_options_rows(int *x, int *value_x, int *top, int *pitch, int *head)
{
	/* Contenido a la derecha del separador del velo (x=416-419 a 1080p): primera
	 * columna del original (docs/pantallas-originales.md §2, medido). */
	*x = SCREEN_W * 485 / 1920;
	*value_x = *x + SCREEN_W * 450 / 1920;
	*top = SCREEN_H * 240 / 1080;
	*pitch = SCREEN_H * 52 / 1080;
	*head = SCREEN_H * 48 / 1080;
}

/* Área de contenido del original: navegación (0-480) + contenido (480-1890) a 1080p
 * (screens.rpy:726-816, docs/pantallas-originales.md §3). El velo trae el separador
 * en x=416-419; sin columna de navegación en consola, el contenido va centrado en la
 * zona derecha igual que el original. */
void hd_content_rects(int *left, int *right)
{
	*left = SCREEN_W * 480 / 1920;
	*right = SCREEN_W * 1890 / 1920;
}

/* Grupos de opciones (docs/pantallas-originales.md §2): cabeceras magenta no navegables. */
static const int hd_opt_group_first[] = {0, 2, 4, 7};
static const char *hd_opt_group_name[] = {"Audio", "Texto", "Saltar", "Juego"};

int hd_opt_group(int i)
{
	int g;

	for (g = 0; g < 4; g++)
		if (i == hd_opt_group_first[g])
			return g;
	return -1;
}

int hd_opt_row_y(int i, int top, int pitch, int head)
{
	int g, n = 0;

	for (g = 0; g < 4; g++)
		if (i >= hd_opt_group_first[g])
			n++;
	return top + n * head + i * pitch;
}

int hd_options_ready(void)
{
	int ok;

	ok = hd_load(HD_SYS_BG);
	ok = hd_load(HD_GAME_VEIL) && ok;
	ok = hd_load(HD_CHECK) && ok;
	ok = hd_load(HD_CHECK_SEL) && ok;
	ok = hd_load(HD_SLIDER_BAR) && ok;
	ok = hd_load(HD_SLIDER_THUMB) && ok;
	ok = hd_load(HD_SLIDER_BAR_HOVER) && ok;
	ok = hd_load(HD_SLIDER_THUMB_HOVER) && ok;
	if (!ok)
		hd_menu_release();
	return ok;
}

static void hd_option_mark(int on, int x, int y, int h)
{
	int id = on ? HD_CHECK_SEL : HD_CHECK;
	int my = y + (h - hd_art[id].img.full_h) / 2;

	if (hd_art[id].img.loaded)
		img_draw(&hd_art[id].img, LAYER_BOX, x, my);
}

static void hd_option_slider(int level, int selected, int x, int y, int h)
{
	int bar = selected ? HD_SLIDER_BAR_HOVER : HD_SLIDER_BAR;
	int thumb = selected ? HD_SLIDER_THUMB_HOVER : HD_SLIDER_THUMB;
	int by = y + (h - hd_art[bar].img.full_h) / 2;
	int tx = x + (hd_art[bar].img.full_w - hd_art[thumb].img.full_w) * level / 10;

	/* El pomo tapa la barra: en su capa va primero (hd_menu.h). */
	img_draw(&hd_art[thumb].img, LAYER_BOX, tx, by);
	img_draw(&hd_art[bar].img, LAYER_BOX, x, by);
}

static void hd_option_value(const char *value, int selected, int x, int y)
{
	/* Texto de opción (gui.rpy:204-205): reposo amarillo #D5D507, foco verde #00FF03. */
	font_draw(LAYER_TEXT, x, y, value, selected ? 0 : 213, selected ? 255 : 213, selected ? 3 : 7);
}

void hd_draw_options(int music_level, int sfx_level, int text_cps, int auto_forward, int transitions, int skip_unseen,
                     int skip_after_choices, int chapter_select, int cursor)
{
	int x, value_x, top, pitch, head, i, line = font_line_height();
	int n = 11, unlocked = 0, style = 0;
	static const char *labels[] = {
	    "M\u00fasica",    "Efectos",     "Velocidad texto",         "Avance autom\u00e1tico", "Transiciones",
	    "Texto no visto", "Tras elegir", "Selector cap\u00edtulos", "Im\u00e1genes lascivas", "Abrir selector",
	    0, "Volver"};
	static const char *transition_values[] = {"Ninguna", "Reducidas", "Completas"};
	int levels[] = {music_level, sfx_level};
	char values[8][24];
	const char *valued[] = {NULL,      NULL,      values[0], values[1], values[2], values[3],
	                        values[4], values[5], values[6], NULL,      values[7], NULL};
	int marks[] = {0, 0, 0, 0, transitions > 0, skip_unseen, skip_after_choices, chapter_select, 1, 0,
	               0, 0};

	/* T-1102: fila "Estilo del menú" (tl/es/screens.rpy:929-933) tras "Abrir
	 * selector", visible con el final de oro; tapada, "Volver" sube a la 10. */
	labels[10] = TX(T_STYLE_MENU);
	hd_menu_style(&unlocked, &style);
	if (unlocked)
		n = 12;
	snprintf(values[0], sizeof(values[0]), text_cps ? "%d cps" : "Instant\u00e1neo", text_cps);
	snprintf(values[1], sizeof(values[1]), auto_forward ? "%d s" : "No", auto_forward);
	snprintf(values[2], sizeof(values[2]), "%s",
	         transition_values[transitions >= 0 && transitions <= 2 ? transitions : 2]);
	snprintf(values[3], sizeof(values[3]), "%s", skip_unseen ? "S\u00ed" : "No");
	snprintf(values[4], sizeof(values[4]), "%s", skip_after_choices ? "S\u00ed" : "No");
	snprintf(values[5], sizeof(values[5]), "%s", chapter_select ? "Activado" : "Desactivado");
	snprintf(values[6], sizeof(values[6]), "Activadas");
	snprintf(values[7], sizeof(values[7]), "%s", style ? TX(T_STYLE_EPILOGUE) : TX(T_STYLE_ORIGINAL));
	if (!hd_options_ready())
		return;
	img_draw(&hd_art[HD_GAME_VEIL].img, LAYER_FX, 0, 0);
	img_draw(&hd_art[HD_SYS_BG].img, LAYER_FX, 0, 0);
	hd_options_rows(&x, &value_x, &top, &pitch, &head);
	/* Rótulo arriba-izquierda (game_menu_label, gui.rpy:646-653: x 75, texto 75). */
	hd_title_label(SCREEN_W * 75 / 1920, SCREEN_H * 75 / 1080, game_text[T_OPTIONS]);
	for (i = 0; i < n; i++) {
		int r = !unlocked && i >= 10 ? i + 1 : i;
		int selected = i == cursor;
		int y = hd_opt_row_y(i, top, pitch, head);
		int g = hd_opt_group(i);

		if (g >= 0)
			hd_label(LAYER_TEXT, x, y - head, hd_opt_group_name[g], 81, 1, 80);

		if (i >= 4 && i <= 8)
			hd_option_mark(marks[i], x, y, line);
		hd_label(LAYER_TEXT, x + (i >= 4 && i <= 8 ? hd_art[HD_CHECK].img.full_w + 12 : 0), y, labels[r],
		         selected ? 0 : 213, selected ? 255 : 213, selected ? 3 : 7);
		if (i < 2)
			hd_option_slider(levels[i], selected, value_x, y, line);
		else if (valued[r])
			hd_option_value(valued[r], selected, value_x, y);
	}
}

/* Ayuda del mando (gamepad_help, screens.rpy:1341-1367): dos columnas como las
 * opciones (hd_options_rows): botón del port a la izquierda y descripción en el
 * español de tl/es a la derecha. Solo botones reales (X avanzar/elegir, Cruz
 * navegar, Start pausa, R1 saltar, O volver, Triángulo borrar, L1/R1 páginas);
 * sin Calibrate, rollback ni ocultar interfaz. */
int hd_help_ready(void)
{
	int ok;

	ok = hd_load(HD_SYS_BG);
	ok = hd_load(HD_GAME_VEIL) && ok;
	if (!ok)
		hd_menu_release();
	return ok;
}

void hd_draw_help(void)
{
	int x, value_x, top, pitch, head, i;
	static const char *buttons[] = {"X", "Cruceta", "Start", "R1", "O", "Triángulo", "L1 / R1"};
	static const int descs[] = {T_HELP_ADVANCE, T_HELP_NAVIGATE, T_HELP_PAUSE, T_HELP_SKIP,
	                            T_HELP_BACK,    T_HELP_DELETE,   T_HELP_PAGE};

	if (!hd_help_ready())
		return;
	img_draw(&hd_art[HD_GAME_VEIL].img, LAYER_FX, 0, 0);
	img_draw(&hd_art[HD_SYS_BG].img, LAYER_FX, 0, 0);
	hd_options_rows(&x, &value_x, &top, &pitch, &head);
	/* Rótulo arriba-izquierda (game_menu_label, gui.rpy:646-653: x 75, texto 75). */
	hd_title_label(SCREEN_W * 75 / 1920, SCREEN_H * 75 / 1080, game_text[T_HELP_TITLE]);
	for (i = 0; i < 7; i++) {
		hd_label(LAYER_TEXT, x, top + i * pitch, buttons[i], 213, 213, 7);
		hd_label(LAYER_TEXT, value_x, top + i * pitch, game_text[descs[i]], 213, 213, 7);
	}
}

/* Columna de navegación del original: texto en x=60 a 1080p (gui.rpy:290), centrado
 * vertical. Variante 4 (boton 33 a 1080p, gui.rpy:201); el paso es 63 a 1080p
 * (medido: 57 a 977): incluye el relleno vertical del boton del original, que el
 * port no dibuja pero respeta para clavar filas y alto total. */
void hd_nav_rects(int n, int *x, int *top, int *pitch)
{
	int lh = (SCREEN_W * 33 / 1920 * 14 + 6) / 13;
	int p = SCREEN_H * 63 / 1080;

	if (n < 1)
		n = 1;
	*x = SCREEN_W * 60 / 1920;
	*pitch = p;
	*top = (SCREEN_H - (n * p - (p - lh))) / 2;
}

const char *hd_nav_label(int id)
{
	switch (id) {
	case HD_NAV_HISTORY:
		return TX(T_HISTORY_TITLE);
	case HD_NAV_SAVE:
		return TX(T_PAUSE_SAVE);
	case HD_NAV_LOAD:
		return TX(T_PAUSE_LOAD);
	case HD_NAV_OPTIONS:
		return TX(T_PAUSE_OPTIONS);
	case HD_NAV_CHAPTER:
		return "Seleccionar Capítulo";
	case HD_NAV_BACK:
		return TX(T_BACK);
	case HD_NAV_TITLE:
		return "Menú principal";
	case HD_NAV_HELP:
		return TX(T_HELP_TITLE);
	default:
		return "";
	}
}

void hd_draw_nav(const char *const *items, int n, int cur, int focus)
{
	int x, top, pitch, i;

	if (n < 1)
		return;
	hd_nav_rects(n, &x, &top, &pitch);
	for (i = 0; i < n; i++) {
		int r = 213;
		int g = 213;
		int b = 7;

		if (i == focus) {
			r = 0;
			g = 255;
			b = 3;
		} else if (i == cur) {
			r = 255;
			g = 255;
			b = 255;
		}
		/* Texto de botón (gui_button_text, 33 px a 1080p, gui.rpy:201): variante 4.
		 * Con ella "Seleccionar Capítulo" (T-1108) ya no toca el separador. */
#ifdef VN_FONT_VARIANTS
		font_draw_variant(LAYER_TEXT, x, top + i * pitch, items[i], 4, r, g, b);
#else
		font_draw(LAYER_TEXT, x, top + i * pitch, items[i], r, g, b);
#endif
	}
}

/* Aviso de desbloqueo del original (screens.rpy:464-481): caja fija de 960x270 a
 * 1080p (xalign 0.125, yalign 0.5), negro fuera y acento #A2029F dentro de
 * 20/12 centrado (medido), texto blanco centrado en 3 líneas (variante nombre
 * del port, la mayor disponible; sin contorno: el motor no tiene esa API).
 * kind: 1 = último capítulo extra, 2 = todos los finales, 3 = nuevos bonus. */
int hd_notice_kind(unsigned endings, unsigned bonus, unsigned *seen_endings, unsigned *seen_bonus)
{
	int full_bonus = (bonus & 0x1FFu) == 0x1FFu;
	int all_endings = (endings & 0xFu) == 0xFu;
	int changed = endings != *seen_endings || (bonus != *seen_bonus && full_bonus);
	int kind = 0;

	if (changed) {
		if (all_endings && full_bonus)
			kind = 1;
		else if (all_endings)
			kind = 2;
		else
			kind = 3;
	}
	*seen_endings = endings;
	*seen_bonus = bonus;
	return kind;
}

void hd_notice_clear(void)
{
	bonus_kind = 0;
}

void hd_draw_notice(int kind)
{
	static const char *msgs[] = {
	    "\u00a1Has desbloqueado el \u00faltimo cap\u00edtulo extra!",
	    "\u00a1Haz conseguido todos los finales! \u00a1Completa el resto de cap\u00edtulos extra para desbloquear "
	    "el \u00faltimo!",
	    "Has desbloqueado nuevos\ncap\u00edtulos extra, \u00a1Completa los\nfinales no vistos para ver m\u00e1s!",
	};
	char text[256];
	char rows[8][160];
	int widths[8];
	int nlines, i, lh;
	int x0, y0, w, h, ix0, iy0, iw, ih, ty;

	/* El aviso dura lo que el bonus_notif (6.00 s + 0.65 s de salida): se
	 * engancha al estrenar desbloqueo y se muestra cada cuadro hasta agotar.
	 * El reloj son los propios cuadros de título (sin video_frames: así ningún
	 * otro arnés necesita símbolos nuevos). */
	bonus_tick++;
	if (kind >= 1 && kind <= 3) {
		bonus_kind = kind;
		bonus_start = (int)bonus_tick;
	}
	if (!bonus_kind || bonus_tick - (unsigned)bonus_start >= HD_NOTICE_SHOW + HD_NOTICE_TAIL) {
		bonus_kind = 0;
		return;
	}
	snprintf(text, sizeof(text), "%s", msgs[bonus_kind - 1]);
	x0 = (SCREEN_W - SCREEN_W * 960 / 1920) / 8;
	y0 = (SCREEN_H - SCREEN_H * 270 / 1080) / 2;
	w = SCREEN_W * 960 / 1920;
	h = SCREEN_H * 270 / 1080;
	/* Interior de acento del original (screens.rpy:468-471, medido): 20/12 más
	 * estrecho y centrado, no doble margen. */
	ix0 = x0 + (w - (w - SCREEN_W * 20 / 1920) + 1) / 2;
	iy0 = y0 + (h - (h - SCREEN_H * 12 / 1080) + 1) / 2;
	iw = w - SCREEN_W * 20 / 1920;
	ih = h - SCREEN_H * 12 / 1080;
	lh = font_line_height();
	nlines = 0;
	{
		const char *p = text;
		char cur[160];
		int len = 0;

		cur[0] = '\0';
		for (;;) {
			const char *word;
			int wlen, fit;

			while (*p == ' ')
				p++;
			if (!*p || nlines >= 8)
				break;
			/* Salto medido del original (kind 3 en 3 líneas). */
			if (*p == '\n') {
				if (len > 0) {
					memcpy(rows[nlines], cur, (size_t)(len + 1));
					widths[nlines] = hd_label_width(cur);
					nlines++;
					len = 0;
					cur[0] = '\0';
				}
				p++;
				continue;
			}
			word = p;
			while (*p && *p != ' ' && *p != '\n')
				p++;
			wlen = (int)(p - word);
			fit = len == 0;
			if (!fit) {
				char probe[160];

				memcpy(probe, cur, (size_t)len);
				probe[len] = ' ';
				memcpy(probe + len + 1, word, (size_t)wlen);
				probe[len + 1 + wlen] = '\0';
				fit = hd_label_width(probe) <= iw;
			}
			if (!fit) {
				memcpy(rows[nlines], cur, (size_t)(len + 1));
				widths[nlines] = hd_label_width(cur);
				nlines++;
				len = 0;
				cur[0] = '\0';
			}
			if (len > 0)
				cur[len++] = ' ';
			memcpy(cur + len, word, (size_t)wlen);
			len += wlen;
			cur[len] = '\0';
		}
		if (len > 0 && nlines < 8) {
			memcpy(rows[nlines], cur, (size_t)(len + 1));
			widths[nlines] = hd_label_width(cur);
			nlines++;
		}
	}
	ty = iy0 + (ih - nlines * lh) / 2;
	for (i = 0; i < nlines; i++)
		hd_label(LAYER_DEBUG, ix0 + (iw - widths[i]) / 2, ty + i * lh, rows[i], 255, 255, 255);
	/* Todo el modal en LAYER_DEBUG (la capa más al frente: tapa hasta los textos de
	 * detrás). En una capa lo agregado primero queda arriba: textos, relleno
	 * morado y fondo negro. Sin filete claro: el original es marco negro con
	 * relleno de acento (medido). */
	video_rect(LAYER_DEBUG, ix0, iy0, iw, ih, 162, 2, 159, 0);
	video_rect(LAYER_DEBUG, x0, y0, w, h, 0, 0, 0, 0);
}

/* Parrilla 3x2 del original: paso 429x324 a 1080p (gui.rpy:277-278, screens.rpy:726-816);
 * hueco 414x309, huecos de 15. Siempre 3 columnas centradas en el área de contenido
 * (hd_content_rects); las filas usadas ((n+2)/3) centradas en vertical. */
void hd_slots_rects(int card_w, int card_h, int n, int *x0, int *y0, int *pitch_x, int *pitch_y)
{
	int gap_x = SCREEN_W * 15 / 1920;
	int gap_y = SCREEN_H * 15 / 1080;
	int rows = (n + 2) / 3;
	int left, right;
	int content_w;

	if (rows < 1)
		rows = 1;
	if (rows > 2)
		rows = 2;
	hd_content_rects(&left, &right);
	content_w = right - left;
	*pitch_x = card_w + gap_x;
	*pitch_y = card_h + gap_y;
	*x0 = left + (content_w - (3 * card_w + 2 * gap_x)) / 2;
	*y0 = (SCREEN_H - (rows * card_h + (rows - 1) * gap_y)) / 2;
}

/* Fila de páginas de file_slots (screens.rpy:781-806): `< 1 .. N >` centrada en el
 * área de contenido a la altura de la paginación del original (medido en
 * tests/reference: fila en y 627-643 y sync en 663-682 a 720p; 940-966 y 995-1023 a
 * 1080p). Hueco 30 como los bordes laterales de page_button (gui.rpy:226); sin A/Q:
 * el port no tiene auto/quick. La actual va en blanco (selected) y el resto en
 * amarillo reposo (page_button_text = gui_button_text, gui.rpy:201-206). */
void hd_slots_pages_rects(int pages, int *x, int *y, int *w)
{
	int i, total = 0;
	int left, right;
	char label[16];

	if (pages < 1)
		pages = 1;
	if (pages > 9)
		pages = 9;
	total = font_width("<") + font_width(">");
	for (i = 1; i <= pages; i++) {
		snprintf(label, sizeof(label), "%d", i);
		total += font_width(label);
	}
	total += SCREEN_W * 30 / 1920 * (pages + 1);
	hd_content_rects(&left, &right);
	*w = total;
	*x = (left + right) / 2 - total / 2;
	*y = SCREEN_H * 209 / 240;
}

int hd_slots_ready(void)
{
	int ok;

	ok = hd_load(HD_SYS_BG);
	ok = hd_load(HD_GAME_VEIL) && ok;
	ok = hd_load(HD_SLOT_IDLE) && ok;
	ok = hd_load(HD_SLOT_HOVER) && ok;
	if (!ok)
		hd_menu_release();
	return ok;
}

/* Fondo de la tarjeta entera (T-1076): el arte deja transparente la zona de los
 * textos y la tarjeta alta la extiende, así que sin esto las ocupadas pierden el
 * fondo y las vacías quedan más cortas. Púrpuras del interior del arte
 * (HD_SLOT_IDLE/HOVER.IMG modales): 61,20,102 en reposo y 91,30,153 con foco.
 * Se agrega después del arte y la miniatura para quedar debajo en LAYER_BOX. */
static void hd_draw_card(int x, int y, int card_w, int card_h, int selected)
{
	if (selected)
		video_rect(LAYER_BOX, x, y, card_w, card_h, 91, 30, 153, 0);
	else
		video_rect(LAYER_BOX, x, y, card_w, card_h, 61, 20, 102, 0);
}

void hd_draw_slots(const char *title, int cursor, int n, const char *const *num, const char *const *line1,
                   const char *const *line2, const char *footer, int page, int pages)
{
	int card_w, card_h;
	int x0, y0, pitch_x, pitch_y, i;
	int left, right, center;
	int line, yt, first;
	int px, py, pw, gap;

	/* T-919/4: medir después de cargar; en el primer dibujo directo full_w aún es 0. */
	if (!hd_slots_ready() || n < 1 || n > 6)
		return;
	if (pages < 1)
		pages = 1;
	if (pages > 9)
		pages = 9;
	card_w = hd_art[HD_SLOT_IDLE].img.full_w;
	line = font_line_height();
	/* T-1065: la tarjeta crece para contener la miniatura a ancho completo y los tres
	 * textos dentro del hueco, como el original (414x309 con 384x216 arriba y texto
	 * debajo): con la fuente del port (linea 30/45) no caben en los 309 del arte.
	 * El paso vertical crece igual; la rejilla sigue centrada y la fila de páginas
	 * con el pie quedan debajo sin solaparse. */
	{
		int side = card_w * 15 / 414;
		int thumb = (card_w - 2 * side) * 9 / 16;

		card_h = side + thumb + line / 6 + 3 * line + side;
	}
	img_draw(&hd_art[HD_GAME_VEIL].img, LAYER_FX, 0, 0);
	img_draw(&hd_art[HD_SYS_BG].img, LAYER_FX, 0, 0);
	hd_slots_rects(card_w, card_h, n, &x0, &y0, &pitch_x, &pitch_y);
	hd_content_rects(&left, &right);
	center = (left + right) / 2;
	hd_title_label(SCREEN_W * 75 / 1920, SCREEN_H * 75 / 1080, title);
	/* T-935/2: bloque de 3 líneas centrado en la tarjeta; el arte deja márgenes
	 * transparentes y a card_h/2+línea el tiempo se salía por debajo. */
	yt = (card_h - 3 * line) / 2;
	/* T-1017: miniaturas de la página visible (un fichero por ranura ocupada). */
	first = page * n;
	if (hd_thumb_first != first) {
		hd_thumbs_drop();
		for (i = 0; i < n; i++)
			if (line1[i][0])
				hd_thumb_load(first + i, &hd_thumb_img[i]);
		hd_thumb_first = first;
#ifdef VN_TRACE
		printf("thumbs: loaded first=%d count=%d\n", first, n);
		fflush(stdout);
#endif
	}
	for (i = 0; i < n; i++) {
		int selected = i == cursor;
		int x = x0 + (i % 3) * pitch_x;
		int y = y0 + (i / 3) * pitch_y;
		int r = 0;
		int g = selected ? 255 : 225;
		int b = selected ? 3 : 255;

		if (hd_thumb_img[i].loaded) {
			/* T-1065: miniatura 16:9 a ancho completo arriba con los bordes del botón
			 * y los tres textos debajo dentro de la tarjeta (card_h ya los contiene);
			 * igual a 720p y 1080p por ser todo fracciones de la tarjeta. */
			int side = card_w * 15 / 414;
			int thumb_h = (card_w - 2 * side) * 9 / 16;
			int vgap = line / 6;
			int text_y = y + side + thumb_h + vgap;

			/* En su capa lo agregado primero queda arriba (hd_menu.h): la miniatura va antes para
			 * que el marco asome como borde; el texto va después en LAYER_TEXT. */
			hd_draw_thumb(x + side, y + side, card_w - 2 * side, thumb_h, i);
			img_draw(&hd_art[selected ? HD_SLOT_HOVER : HD_SLOT_IDLE].img, LAYER_BOX, x, y);
			hd_draw_card(x, y, card_w, card_h, selected);
			font_draw(LAYER_TEXT, x + card_w / 2 - font_width(num[i]) / 2, text_y, num[i], r, g, b);
			font_draw(LAYER_TEXT, x + card_w / 2 - font_width(line1[i]) / 2, text_y + line, line1[i], r, g,
			          b);
			font_draw(LAYER_TEXT, x + card_w / 2 - font_width(line2[i]) / 2, text_y + 2 * line, line2[i], r,
			          g, b);
			continue;
		}
		img_draw(&hd_art[selected ? HD_SLOT_HOVER : HD_SLOT_IDLE].img, LAYER_BOX, x, y);
		hd_draw_card(x, y, card_w, card_h, selected);
		font_draw(LAYER_TEXT, x + card_w / 2 - font_width(num[i]) / 2, y + yt, num[i], r, g, b);
		font_draw(LAYER_TEXT, x + card_w / 2 - font_width(line1[i]) / 2, y + yt + line, line1[i], r, g, b);
		font_draw(LAYER_TEXT, x + card_w / 2 - font_width(line2[i]) / 2, y + yt + 2 * line, line2[i], r, g, b);
	}
	/* T-1026: fila de páginas del original en vez del `1/3` de T-993; el pie queda
	 * centrado con ella a la altura del sync. */
	hd_slots_pages_rects(pages, &px, &py, &pw);
	gap = SCREEN_W * 30 / 1920;
	(void)pw; /* el ancho solo lo usan las pruebas; el dibujo avanza por medidas */
	font_draw(LAYER_TEXT, px, py, "<", 213, 213, 7);
	px += font_width("<") + gap;
	for (i = 1; i <= pages; i++) {
		int current = i - 1 == page;
		char label[16];

		snprintf(label, sizeof(label), "%d", i);
		font_draw(LAYER_TEXT, px, py, label, current ? 255 : 213, current ? 255 : 213, current ? 255 : 7);
		px += font_width(label) + gap;
	}
	font_draw(LAYER_TEXT, px, py, ">", 213, 213, 7);
	font_draw(LAYER_TEXT, center - font_width(footer) / 2, SCREEN_H * 221 / 240, footer, 112, 155, 176);
}

/* Indicador de salto del original (T-1081, screens.rpy:1500-1514). */
static int hd_skip_ready(void)
{
	if (hd_load(HD_SKIP))
		return 1;
	hd_skip_release();
	return 0;
}

void hd_skip_release(void)
{
	Image *image = &hd_art[HD_SKIP].img;

	if (image->loaded) {
		img_release(image);
		memset(image, 0, sizeof(*image));
	}
}

/* Alfa 0-255 de una flecha en el cuadro `frame` con desfase `delay60` (en
 * cuadros): delayed_blink con ciclo de 60 cuadros (lineal .2 a 1, pausa .2,
 * lineal .2 a .5, pausa .6) como el transform del original. El backend SDL
 * duplica el color de los glifos (r*2 en draw_glyph), así que .5-1.0 de alfa
 * son 64-127 y no 128-255 (eso saturaría a blanco fijo). */
static int hd_skip_alpha(int frame, int delay60)
{
	int t = (frame + delay60) % 60;

	if (t < 12)
		return 64 + 63 * t / 12;
	if (t < 24)
		return 127;
	if (t < 36)
		return 127 - 63 * (t - 24) / 12;
	return 64;
}

void hd_draw_skip(int frame)
{
	/* Posición y rellenos del original (gui.rpy: skip_ypos=15, bordes 24/8/75/8,
	 * hueco 9): caja arriba a la izquierda, texto "Saltando" (blanco de
	 * gui.text_color, como la variante nombre) y tres flechas con 9 px entre
	 * cada pieza, a la altura de la línea de la fuente del port. */
	int x0 = 0;
	int y0 = SCREEN_H * 15 / 1080;
	int pad_l = SCREEN_W * 24 / 1920;
	int pad_t = SCREEN_H * 8 / 1080;
	int gap = SCREEN_W * 9 / 1920;
	int x = x0 + pad_l;
	int y = y0 + pad_t;
	int i;
	static const int delays[3] = {0, 12, 24};

	/* En su capa lo agregado primero queda arriba (hd_menu.h): el fondo va el
	 * último para quedar debajo del texto y las flechas. */
	font_draw(LAYER_DEBUG, x, y, TX(T_SKIP_TEXT), 255, 255, 255);
	x += font_width(TX(T_SKIP_TEXT)) + gap;
	for (i = 0; i < 3; i++) {
		int a = hd_skip_alpha(frame, delays[i]);

		font_draw(LAYER_DEBUG, x, y, "\xe2\x96\xb6", a, a, a);
		x += font_width("\xe2\x96\xb6") + gap;
	}
	if (hd_skip_ready())
		img_draw(&hd_art[HD_SKIP].img, LAYER_DEBUG, x0, y0);
}

/* Confirmación del original (screens.rpy:1404-1434, docs/pantallas-originales.md §4):
 * velo que atenúa todo, marco centrado con bordes de 60 (gui.rpy:329; frame.png es
 * negro plano con borde morado: rects exactos a cualquier tamaño), mensaje centrado
 * y botones Sí/No de 450x49 separados 150 con texto centrado. Escape/B = No es
 * lógica de engine/app/main.c; cursor 0 = Sí, 1 = No. */
int hd_confirm_ready(void)
{
	return hd_load(HD_CONFIRM_VEIL);
}

void hd_confirm_release(void)
{
	Image *image = &hd_art[HD_CONFIRM_VEIL].img;

	if (image->loaded) {
		img_release(image);
		memset(image, 0, sizeof(*image));
	}
}

void hd_confirm_rects(int msg_w, int msg_h, int *x0, int *y0, int *w, int *h)
{
	int btn_w = SCREEN_W * 450 / 1920;
	int btn_h = SCREEN_H * 49 / 1080;
	int gap = SCREEN_W * 150 / 1920;
	int pad_x = SCREEN_W * 60 / 1920;
	int pad_y = SCREEN_H * 60 / 1080;
	int row_w = 2 * btn_w + gap;

	*w = (msg_w > row_w ? msg_w : row_w) + 2 * pad_x;
	*h = msg_h + SCREEN_H * 45 / 1080 + btn_h + 2 * pad_y;
	*x0 = (SCREEN_W - *w) / 2;
	*y0 = (SCREEN_H - *h) / 2;
}

void hd_draw_confirm(const char *message, int cursor)
{
	char text[256];
	const char *lines[8];
	const char *labels[2];
	int widths[8];
	int nlines, msg_w, i;
	int x0, y0, w, h, lh, th;
	int btn_w, btn_h, gap, pad_y, sp, by, bx;

	if (!message)
		return;
	if (!hd_confirm_ready())
		return;
	snprintf(text, sizeof(text), "%s", message);
	nlines = 1;
	lines[0] = text;
	for (i = 0; text[i] && nlines < 8; i++) {
		if (text[i] == '\n') {
			text[i] = '\0';
			lines[nlines++] = text + i + 1;
		}
	}
	msg_w = 0;
	for (i = 0; i < nlines; i++) {
		widths[i] = font_width(lines[i]);
		if (widths[i] > msg_w)
			msg_w = widths[i];
	}
	lh = font_line_height();
	btn_w = SCREEN_W * 450 / 1920;
	btn_h = SCREEN_H * 49 / 1080;
	gap = SCREEN_W * 150 / 1920;
	pad_y = SCREEN_H * 60 / 1080;
	sp = SCREEN_H * 45 / 1080;
	hd_confirm_rects(msg_w, nlines * lh, &x0, &y0, &w, &h);
	by = y0 + pad_y + nlines * lh + sp;
	bx = x0 + (w - (2 * btn_w + gap)) / 2;
	labels[0] = game_text[T_YES];
	labels[1] = game_text[T_NO];
	/* Todo el modal en LAYER_DEBUG (la capa más al frente: debe tapar hasta los textos
	 * de la pantalla de detrás, que van en TEXT). En una capa lo agregado primero queda
	 * arriba: textos, bordes, relleno y velo al final. Los botones del original no traen
	 * panel (fondo generico de boton con alfa 0): solo texto centrado. */
	th = SCREEN_W * 6 / 1920;
	for (i = 0; i < nlines; i++)
		font_draw(LAYER_DEBUG, x0 + (w - widths[i]) / 2, y0 + pad_y + i * lh, lines[i], 255, 255, 255);
	for (i = 0; i < 2; i++) {
		int selected = i == cursor;
		int px = bx + i * (btn_w + gap);

		font_draw(LAYER_DEBUG, px + (btn_w - font_width(labels[i])) / 2, by + (btn_h - lh) / 2, labels[i],
		          selected ? 0 : 213, selected ? 255 : 213, selected ? 3 : 7);
	}
	video_rect(LAYER_DEBUG, x0, y0, w, th, 153, 51, 255, 0);
	video_rect(LAYER_DEBUG, x0, y0 + h - th, w, th, 153, 51, 255, 0);
	video_rect(LAYER_DEBUG, x0, y0, th, h, 153, 51, 255, 0);
	video_rect(LAYER_DEBUG, x0 + w - th, y0, th, h, 153, 51, 255, 0);
	video_rect(LAYER_DEBUG, x0, y0, w, h, 0, 0, 0, 0);
	img_draw(&hd_art[HD_CONFIRM_VEIL].img, LAYER_DEBUG, 0, 0);
}

#endif
