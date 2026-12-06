#include "hd_history.h"

#if SNOOT_HD_MENUS

#include <stdlib.h>
#include <string.h>

#include "img.h"
#include "text.h"
#include "ui_text.h"
#include "video.h"
#include "vn_platform.h"

/* API por enlace del backend SDL, como en games/snoot/psp_menu.c:50. */
extern void img_release(Image *image);

typedef struct {
	const char *file;
	Image img;
} HistArt;

enum { HIST_VEIL, HIST_BG, HIST_ART_COUNT };

static HistArt hist_art[HIST_ART_COUNT] = {
    {"HD_GAME_VEIL.IMG", {0}},
    {"SYSTEM_MENU.IMG", {0}},
};

static int hist_load(int id)
{
	int size;
	uint8_t *data;
	int result;

	if (hist_art[id].img.loaded)
		return 1;
	size = vn_ops->file_size(hist_art[id].file);
	if (size <= 32 || size > SCREEN_W * SCREEN_H * 4 + 64)
		return 0;
	data = malloc((size_t)size);
	if (!data)
		return 0;
	result = vn_ops->file_read(hist_art[id].file, data, size);
	result = result == size ? img_load(&hist_art[id].img, data, size, 0, 0, 0) : -1;
	free(data);
	return result == 0;
}

/* D25: el arte del historial no queda residente fuera de la pantalla. */
void hd_history_release(void)
{
	int id;

	for (id = 0; id < HIST_ART_COUNT; id++)
		if (hist_art[id].img.loaded) {
			img_release(&hist_art[id].img);
			memset(&hist_art[id].img, 0, sizeof(hist_art[id].img));
		}
}

/* Anillo de líneas ya dichas (backlog): nombre + texto + color del nombre.
 * N como config.history_length (gui.rpy:379): 250. Tabla fija acotada
 * (250 x 579 = 144750 bytes); al llenarse se recicla la más antigua como
 * _history_list. main.c lo alimenta en start_say y lo vacía al empezar,
 * cargar o volver al título, como en Ren'Py. */
#define HIST_MAX  250
#define HIST_NAME 64
#define HIST_TEXT 512

typedef struct {
	char name[HIST_NAME];
	char text[HIST_TEXT];
	uint8_t r, g, b;
} HistEntry;

static HistEntry hist_ring[HIST_MAX];
static int hist_count, hist_first; /* first = índice de la más antigua */

/* Códigos de control del texto (engine/core/text.h): viajan con las palabras
 * pero no ocupan ancho ni se dibujan. */
static int hist_code_arg(unsigned char c)
{
	return c == 1 || c == 2 || c == 3 || c == 6;
}

static int hist_code_skip(unsigned char c)
{
	return c < 0x10 && c != 0x0A && c != 0x0B;
}

/* Copia truncando a cap-1 bytes sin partir un carácter UTF-8. */
static void hist_copy(char *dst, const char *src, int cap)
{
	int n, len;

	if (!src)
		src = "";
	len = (int)strlen(src);
	n = len < cap - 1 ? len : cap - 1;
	memcpy(dst, src, (size_t)n);
	/* Retrocede bytes de continuación (10xxxxxx) y el arranque que los abría. */
	while (n > 0 && (dst[n - 1] & 0xC0) == 0x80)
		n--;
	if (n > 0 && (dst[n - 1] & 0xC0) == 0xC0)
		n--;
	dst[n] = 0;
}

/* Guarda el texto limpio de códigos, como lo muestra el history del original
 * (que filtra etiquetas): recorre con la gramática de códigos para no
 * confundir un argumento con un corte (p. ej. cps 10 es el byte 0x0A) y solo
 * copia UTF-8 bien formado (los datos traen restos sueltos como el 0x82 de
 * "Instituto Volcano", que sin esto se come las letras siguientes).
 * Trunca a cap-1 sin partir UTF-8. */
static int hist_utf8_len(unsigned char c)
{
	if ((c & 0x80) == 0)
		return 1;
	if ((c & 0xE0) == 0xC0)
		return 2;
	if ((c & 0xF0) == 0xE0)
		return 3;
	if ((c & 0xF8) == 0xF0)
		return 4;
	return 0;
}

static void hist_strip(char *dst, int cap, const char *src)
{
	int d = 0;

	if (!src)
		src = "";
	while (*src && d < cap - 1) {
		unsigned char c = (unsigned char)*src;
		int n, k;

		if (c < 0x20 && hist_code_skip(c)) {
			src++;
			if (hist_code_arg(c) && *src)
				src++;
			continue;
		}
		n = hist_utf8_len(c);
		if (!n) {
			src++;
			continue;
		}
		for (k = 1; k < n; k++)
			if (((unsigned char)src[k] & 0xC0) != 0x80)
				break;
		if (k < n) {
			src++;
			continue;
		}
		for (k = 0; k < n && d < cap - 1; k++)
			dst[d++] = *src++;
	}
	dst[d] = 0;
	while (d > 0 && (dst[d - 1] & 0xC0) == 0x80)
		d--;
	if (d > 0 && (dst[d - 1] & 0xC0) == 0xC0)
		d--;
	dst[d] = 0;
}

int hd_history_count(void)
{
	return hist_count;
}

const char *hd_history_text(int index)
{
	if (index < 0 || index >= hist_count)
		return 0;
	return hist_ring[(hist_first + index) % HIST_MAX].text;
}

void hd_history_push(const char *name, const char *text, int r, int g, int b)
{
	HistEntry *e;

	if (hist_count < HIST_MAX) {
		e = &hist_ring[(hist_first + hist_count) % HIST_MAX];
		hist_count++;
	} else {
		e = &hist_ring[hist_first];
		hist_first = (hist_first + 1) % HIST_MAX;
	}
	hist_copy(e->name, name, HIST_NAME);
	hist_strip(e->text, HIST_TEXT, text);
	e->r = (uint8_t)r;
	e->g = (uint8_t)g;
	e->b = (uint8_t)b;
}

void hd_history_clear(void)
{
	memset(hist_ring, 0, sizeof(hist_ring));
	hist_count = 0;
	hist_first = 0;
}

void hd_history_rects(int *top, int *bottom, int *line_h, int *spacing)
{
	/* Ventana del original (game_menu: top_padding 180 + margin 15,
	 * bottom_padding 45) y paso entre entradas (gui.history_spacing 50). */
	*top = SCREEN_H * 195 / 1080;
	*bottom = SCREEN_H * 1035 / 1080;
	*line_h = font_line_height();
	*spacing = SCREEN_H * 50 / 1080;
}

/* Columna y bordes medidos del original (nombres a la derecha hasta 707,
 * texto en 731 con ancho 1112; el texto largo baja en 731). Barra de
 * desplazamiento (gui_vscrollbar): x 1878-1890 con la ventana 195-1034,
 * fondo (61,20,102) y pomo (153,51,255). */
#define HIST_TEXT_X     (SCREEN_W * 731 / 1920)
#define HIST_TEXT_W     (SCREEN_W * 1112 / 1920)
#define HIST_NAME_RIGHT (SCREEN_W * 707 / 1920)
#define HIST_BAR_X      (SCREEN_W * 1878 / 1920)
#define HIST_BAR_W      (SCREEN_W * 12 / 1920)

/* Nombres del historial (etiqueta 36 a 1080p, gui.rpy:110): variante 3. */
static void hist_text_draw_variant(int layer, int x, int y, const char *text, int r, int g, int b)
{
#ifdef VN_FONT_VARIANTS
	font_draw_variant(layer, x, y, text, 3, r, g, b);
#else
	font_draw(layer, x, y, text, r, g, b);
#endif
}

/* Texto del historial con la fuente del cuerpo (variante 0, 42 px como el
 * texto del original y de la caja) en vez de la variante 2 de etiquetas: cabe
 * más por línea. Los nombres van con hist_text_draw_variant (variante 3). */
static void hist_text_draw(int layer, int x, int y, const char *text, int r, int g, int b)
{
	font_draw(layer, x, y, text, r, g, b);
}

static int hist_text_width(const char *text)
{
	return font_width(text);
}

/* Ancho visible de una palabra (sin códigos). */
static int hist_word_width(const char *word, int len)
{
	int w = 0, i = 0;

	while (i < len) {
		unsigned char c = (unsigned char)word[i];

		if (c < 0x20 && hist_code_skip(c)) {
			i += hist_code_arg(c) ? 2 : 1;
			continue;
		}
		{
			char glyph[5];
			int n = 1;

			if ((c & 0x80) == 0)
				n = 1;
			else if ((c & 0xE0) == 0xC0)
				n = 2;
			else if ((c & 0xF0) == 0xE0)
				n = 3;
			else
				n = 4;
			if (i + n > len)
				break;
			memcpy(glyph, word + i, (size_t)n);
			glyph[n] = 0;
			w += hist_text_width(glyph);
			i += n;
		}
	}
	return w;
}

/* Copia una palabra quitando códigos de control para dibujarla. */
static void hist_clean_word(char *dst, int cap, const char *src, int len)
{
	int d = 0, i = 0;

	while (i < len && d < cap - 1) {
		unsigned char c = (unsigned char)src[i];

		if (c < 0x20 && hist_code_skip(c)) {
			i += hist_code_arg(c) ? 2 : 1;
			continue;
		}
		dst[d++] = src[i++];
	}
	dst[d] = 0;
}

/* Refluye text al ancho de la columna (como la caja: por palabras y con los
 * saltos explícitos); si draw, pinta. Devuelve las líneas que ocupa. */
static int hist_flow(const char *text, int max_w, int draw_x, int draw_y, int line_h, int draw)
{
	int lines = 0, y = draw_y;
	const char *p = text;

	if (!p)
		return 1;
	for (;;) {
		const char *w = p;
		int x = draw_x;

		while (*w && *w != 0x0A && *w != 0x0B) {
			const char *end = w;
			int ww;

			while (*end && *end != ' ' && *end != 0x0A && *end != 0x0B)
				end++;
			ww = hist_word_width(w, (int)(end - w));
			if (x > draw_x && x + hist_text_width(" ") + ww > draw_x + max_w)
				break;
			if (x > draw_x)
				x += hist_text_width(" ");
			if (draw) {
				char clean[HIST_TEXT];

				hist_clean_word(clean, sizeof(clean), w, (int)(end - w));
				hist_text_draw(LAYER_TEXT, x, y, clean, 255, 255, 255);
			}
			x += ww;
			w = end;
			if (*w == ' ')
				w++;
		}
		lines++;
		if (draw)
			y += line_h;
		if (!*w)
			break;
		/* Solo se salta el byte si es un corte explícito; al bajar por
		 * ajuste la palabra queda para la línea siguiente. */
		p = (*w == 0x0A || *w == 0x0B) ? w + 1 : w;
	}
	return lines;
}

int hd_history_entry_lines(const char *text)
{
	return hist_flow(text, HIST_TEXT_W, 0, 0, 0, 0);
}

/* Rótulo del historial (game_menu_label, gui.rpy:650-653): magenta con contorno
 * negro de 2 (gui.label_text_outlines, gui.rpy:111), como el original. `variant`:
 * 5 para el titulo (75 a 1080p, gui.rpy:651) y 3 para nombres y aviso vacio
 * (etiqueta 36 a 1080p, gui.rpy:110). En una capa lo agregado primero queda
 * arriba: el centro va primero y el contorno después (debajo), igual que
 * hd_focus_label en hd_menu.c (T-1100). */
static void hd_history_label(int x, int y, const char *text, int r, int g, int b, int variant)
{
	int o = SCREEN_W * 2 / 1920;

#ifdef VN_FONT_VARIANTS
	font_draw_variant(LAYER_TEXT, x, y, text, variant, r, g, b);
	font_draw_variant(LAYER_TEXT, x - o, y, text, variant, 0, 0, 0);
	font_draw_variant(LAYER_TEXT, x + o, y, text, variant, 0, 0, 0);
	font_draw_variant(LAYER_TEXT, x, y - o, text, variant, 0, 0, 0);
	font_draw_variant(LAYER_TEXT, x, y + o, text, variant, 0, 0, 0);
#else
	font_draw(LAYER_TEXT, x, y, text, r, g, b);
	font_draw(LAYER_TEXT, x - o, y, text, 0, 0, 0);
	font_draw(LAYER_TEXT, x + o, y, text, 0, 0, 0);
	font_draw(LAYER_TEXT, x, y - o, text, 0, 0, 0);
	font_draw(LAYER_TEXT, x, y + o, text, 0, 0, 0);
#endif
}

static int hist_text_width_variant(const char *text, int variant)
{
#ifdef VN_FONT_VARIANTS
	return font_width_variant(text, variant);
#else
	(void)variant;
	return font_width(text);
#endif
}

/* Barra como la del original: fondo en la ventana y pomo proporcional al
 * contenido visible desde first. */
static void hd_history_bar(int top, int bottom, int line_h, int spacing, int count, int first)
{
	int total = 0, before = 0, view = bottom - top, th, ty, i;

	video_rect(LAYER_BOX, HIST_BAR_X, top, HIST_BAR_W, bottom - top, 61, 20, 102, 0);
	for (i = 0; i < count && i < hist_count; i++) {
		int h = hd_history_entry_lines(hist_ring[(hist_first + i) % HIST_MAX].text) * line_h + spacing;

		if (i < first)
			before += h;
		total += h;
	}
	if (total <= view) {
		th = view;
		ty = top;
	} else {
		th = view * view / total;
		if (th < 8)
			th = 8;
		ty = top + (view - th) * before / (total - view);
	}
	video_rect(LAYER_BOX, HIST_BAR_X, ty, HIST_BAR_W, th, 153, 51, 255, 0);
}

int hd_history_draw(int count, int first)
{
	int top, bottom, line_h, spacing, y, i;

	if (!hist_load(HIST_VEIL) || !hist_load(HIST_BG))
		return 0;
	img_draw(&hist_art[HIST_VEIL].img, LAYER_FX, 0, 0);
	img_draw(&hist_art[HIST_BG].img, LAYER_FX, 0, 0);
	hd_history_rects(&top, &bottom, &line_h, &spacing);
	/* Rótulo arriba-izquierda (game_menu_label, gui.rpy:646-653). Acento en escala PS1 (81,1,80 = #A2029F). */
	hd_history_label(SCREEN_W * 75 / 1920, SCREEN_H * 75 / 1080, TX(T_HISTORY_TITLE), 81, 1, 80, 5);
	if (count < 1) {
		int w = hist_text_width_variant(TX(T_HISTORY_EMPTY), 3);

		hd_history_label((SCREEN_W - w) / 2, top + line_h, TX(T_HISTORY_EMPTY), 81, 1, 80, 3);
		hd_history_bar(top, bottom, line_h, spacing, 0, 0);
		return 1;
	}
	y = top;
	for (i = first; i < count && i < hist_count; i++) {
		const HistEntry *e = &hist_ring[(hist_first + i) % HIST_MAX];
		int text_lines, h;

		text_lines = hd_history_entry_lines(e->text);
		h = text_lines * line_h + spacing;
		if (y + h - spacing > bottom)
			break;
		if (e->name[0]) {
			char clean[HIST_NAME];
			int w;

			hist_clean_word(clean, sizeof(clean), e->name, (int)strlen(e->name));
			w = hist_text_width_variant(clean, 3);
			hist_text_draw_variant(LAYER_TEXT, HIST_NAME_RIGHT - w, y, clean, e->r, e->g, e->b);
		}
		hist_flow(e->text, HIST_TEXT_W, HIST_TEXT_X, y, line_h, 1);
		y += h;
	}
	hd_history_bar(top, bottom, line_h, spacing, count, first);
	return 1;
}

#else
typedef unsigned hd_history_guard_t;
#endif
