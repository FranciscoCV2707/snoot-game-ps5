#include "hd_gallery.h"

#if SNOOT_HD_MENUS

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "hd_menu.h"
#include "img.h"
#include "text.h"
#include "ui_text.h"
#include "video.h"
#include "vn_platform.h"

/* API por enlace del backend SDL, como en games/snoot/hd/hd_menu.c:16. */
extern void img_release(Image *image);

typedef struct {
	const char *file;
	Image img;
} HdGalleryArt;

enum { GAL_TITLE_BG, GAL_TITLE_VEIL, GAL_SYS_BG, GAL_LOGO, GAL_EXTRA_BTN, GAL_EXTRA_BTN_E, GAL_LOCK, GAL_ART_COUNT };

static HdGalleryArt gal_art[GAL_ART_COUNT] = {
    {"HD_TITLE_BG.IMG", {0}},  {"HD_TITLE_VEIL.IMG", {0}},  {"SYSTEM_MENU.IMG", {0}}, {"HD_LOGO.IMG", {0}},
    {"HD_EXTRA_BTN.IMG", {0}}, {"HD_EXTRA_BTN_E.IMG", {0}}, {"GLOCK.IMG", {0}},
};

/* Miniaturas horneadas GT###.IMG (432x243, tools/snoot_source/gallery.py):
 * caché acotada de lo visible; D25 la vacía al salir. */
#define GAL_THUMB_CACHE 24
static struct {
	int index;
	uint64_t used;
	Image img;
} gal_thumb[GAL_THUMB_CACHE];
static int gal_thumb_inited;
static uint64_t gal_thumb_clock;

static int gal_load(HdGalleryArt *art)
{
	int size;
	uint8_t *data;
	int result;

	if (art->img.loaded)
		return 1;
	size = vn_ops->file_size(art->file);
	if (size <= 32 || size > SCREEN_W * SCREEN_H * 4 + 64)
		return 0;
	data = malloc((size_t)size);
	if (!data)
		return 0;
	result = vn_ops->file_read(art->file, data, size);
	result = result == size ? img_load(&art->img, data, size, 0, 0, 0) : -1;
	free(data);
	return result == 0;
}

void hd_gallery_release(void)
{
	int i, thumbs = 0;

	for (i = 0; i < GAL_ART_COUNT; i++)
		if (gal_art[i].img.loaded) {
			img_release(&gal_art[i].img);
			memset(&gal_art[i].img, 0, sizeof(gal_art[i].img));
		}
	for (i = 0; i < GAL_THUMB_CACHE; i++)
		if (gal_thumb[i].img.loaded) {
			img_release(&gal_thumb[i].img);
			memset(&gal_thumb[i].img, 0, sizeof(gal_thumb[i].img));
			gal_thumb[i].index = -1;
			gal_thumb[i].used = 0;
			thumbs++;
		}
#ifdef VN_TRACE
	/* La T-1057 comprueba por traza que salir de la galería suelta las miniaturas. */
	if (thumbs)
		printf("hd_gallery: %d miniaturas liberadas\n", thumbs);
#else
	(void)thumbs;
#endif
}

void hd_gallery_thumb(int *w, int *h)
{
	int tw = SCREEN_W * 432 / 1920;
	int th = SCREEN_H * 243 / 1080;

	/* Zoom 0.95 del transform ya aplicado (410x230 medidos a 1080p). */
	*w = tw * 95 / 100;
	*h = th * 95 / 100;
}

void hd_gallery_tab_row(int *y, int *spacing)
{
	/* Pestañas medidas en tests/reference: texto en y 18-43 a 1080p (12-28 a
	 * 720p); hbox spacing 80 (cg_gallery.rpy:123). */
	*y = SCREEN_H * 18 / 1080;
	*spacing = SCREEN_W * 80 / 1920;
}

void hd_gallery_grid(int *x0, int *y0, int *pitch_x, int *pitch_y)
{
	int tw, th, sp_x, sp_y;

	/* Medido en tests/reference: x0 47/31, y0 79/53, paso 429/285 y 249/165. */
	hd_gallery_thumb(&tw, &th);
	sp_x = SCREEN_W * 20 / 1920 * 95 / 100;
	sp_y = SCREEN_H * 20 / 1080 * 95 / 100;
	*pitch_x = tw + sp_x;
	*pitch_y = th + sp_y;
	*x0 = SCREEN_W * 47 / 1920;
	*y0 = SCREEN_H * 53 / 720;
}

void hd_gallery_viewport(int *top, int *height, int *rows_visible)
{
	int x0, y0, pitch_x, pitch_y, tw, th, sp_y;

	hd_gallery_grid(&x0, &y0, &pitch_x, &pitch_y);
	hd_gallery_thumb(&tw, &th);
	sp_y = SCREEN_H * 20 / 1080 * 95 / 100;
	*top = y0;
	*height = SCREEN_H - y0;
	*rows_visible = (*height + sp_y) / pitch_y;
	if (*rows_visible < 1)
		*rows_visible = 1;
}

int hd_gallery_first_row(int count, int cursor)
{
	int rows = (count + 3) / 4;
	int top, height, visible, max_first, want;

	if (rows < 1 || count < 1)
		return 0;
	hd_gallery_viewport(&top, &height, &visible);
	max_first = rows - visible;
	if (max_first < 0)
		max_first = 0;
	if (cursor < 0)
		cursor = 0;
	if (cursor >= count)
		cursor = count - 1;
	want = cursor / 4;
	if (want > max_first)
		want = max_first;
	return want;
}

void hd_gallery_scrollbar(int rows, int first, int visible, int *x, int *y, int *w, int *h)
{
	int top, height, unused, track, thumb, max_first;

	/* Solo con 4 o más filas (cg_gallery.rpy:143-144). */
	if (rows < 4) {
		*x = *y = *w = *h = 0;
		return;
	}
	hd_gallery_viewport(&top, &height, &unused);
	(void)unused;
	*w = SCREEN_W * 18 / 1920;
	*x = SCREEN_W - *w;
	track = height;
	thumb = track * visible / rows;
	if (thumb < SCREEN_H * 20 / 1080)
		thumb = SCREEN_H * 20 / 1080;
	if (thumb > track)
		thumb = track;
	max_first = rows - visible;
	if (max_first < 1)
		max_first = 1;
	*y = top + (track - thumb) * first / max_first;
	*h = thumb;
}

void hd_extras_rects(int *x, int *y, int *w, int *max_h, int *spacing, int *btn_w, int *btn_h)
{
	/* extra_chapters_menu.rpy:79-94: viewport derecha + vbox; botones de la
	 * plantilla del título con zoom 0.9 (511x129 -> 460x116). */
	*x = SCREEN_W * 1400 / 1920;
	*y = SCREEN_H * 200 / 1080;
	*w = SCREEN_W * 540 / 1920;
	*max_h = SCREEN_H * 8 / 10;
	*spacing = SCREEN_H * 12 / 1080;
	/* 460x116 a 1080p (307x77 a 720p): redondeo para clavar el zoom 0.9. */
	*btn_w = (SCREEN_W * 460 + 960) / 1920;
	*btn_h = (SCREEN_H * 116 + 540) / 1080;
}

int hd_extras_first_row(int n, int cursor, int rows_visible)
{
	int max_first, want;

	if (n <= rows_visible)
		return 0;
	max_first = n - rows_visible;
	if (cursor < 0)
		cursor = 0;
	if (cursor >= n)
		cursor = n - 1;
	want = cursor - rows_visible + 1;
	if (want < 0)
		want = 0;
	if (want > max_first)
		want = max_first;
	return want;
}

int hd_gallery_ready(void)
{
	int ok;

	ok = gal_load(&gal_art[GAL_TITLE_BG]);
	ok = gal_load(&gal_art[GAL_SYS_BG]) && ok;
	ok = gal_load(&gal_art[GAL_LOCK]) && ok;
	if (!ok)
		hd_gallery_release();
	return ok;
}

int hd_extras_ready(void)
{
	int ok;

	/* Fondo y logo idénticos al título: main_menu_background con velo
	 * (screens.rpy:441, sin marco de galería). Mismo orden que hd_draw_title. */
	ok = gal_load(&gal_art[GAL_TITLE_BG]);
	ok = gal_load(&gal_art[GAL_TITLE_VEIL]) && ok;
	ok = gal_load(&gal_art[GAL_LOGO]) && ok;
	ok = gal_load(&gal_art[GAL_EXTRA_BTN]) && ok;
	gal_load(&gal_art[GAL_EXTRA_BTN_E]);
	if (!ok)
		hd_gallery_release();
	return ok;
}

/* GT###.IMG de la celda, o NULL sin arte (el llamador dibuja fondo). */
static const Image *gal_thumb_get(int thumb)
{
	char name[16];
	uint8_t *data;
	int size, result, i, free_slot = -1, evict_slot = -1;
	uint64_t oldest = UINT64_MAX;

	/* El índice 0 es válido: la caché estática arranca en -1. */
	if (!gal_thumb_inited) {
		for (i = 0; i < GAL_THUMB_CACHE; i++)
			gal_thumb[i].index = -1;
		gal_thumb_inited = 1;
	}
	for (i = 0; i < GAL_THUMB_CACHE; i++) {
		if (gal_thumb[i].index == thumb) {
			gal_thumb[i].used = ++gal_thumb_clock;
			return gal_thumb[i].img.loaded ? &gal_thumb[i].img : NULL;
		}
		if (free_slot < 0 && !gal_thumb[i].img.loaded)
			free_slot = i;
		if (gal_thumb[i].img.loaded && gal_thumb[i].used < oldest) {
			oldest = gal_thumb[i].used;
			evict_slot = i;
		}
	}
	if (free_slot < 0) {
		free_slot = evict_slot;
		img_release(&gal_thumb[free_slot].img);
		memset(&gal_thumb[free_slot].img, 0, sizeof(gal_thumb[free_slot].img));
		gal_thumb[free_slot].index = -1;
		gal_thumb[free_slot].used = 0;
	}
	snprintf(name, sizeof(name), "GT%03d.IMG", thumb);
	size = vn_ops->file_size(name);
	if (size <= 32 || size > SCREEN_W * SCREEN_H * 4 + 64)
		return NULL;
	data = malloc((size_t)size);
	if (!data)
		return NULL;
	result = vn_ops->file_read(name, data, size);
	memset(&gal_thumb[free_slot].img, 0, sizeof(gal_thumb[free_slot].img));
	result = result == size ? img_load(&gal_thumb[free_slot].img, data, size, 0, 0, 0) : -1;
	free(data);
	if (result != 0) {
		memset(&gal_thumb[free_slot].img, 0, sizeof(gal_thumb[free_slot].img));
		return NULL;
	}
	gal_thumb[free_slot].index = thumb;
	gal_thumb[free_slot].used = ++gal_thumb_clock;
	return &gal_thumb[free_slot].img;
}

/* Nombre de pestaña en el español del original: GALLERY.BIN trae las etiquetas
 * del dataset (tools/snoot_source/gallery.py:17) y la pantalla las traduce con
 * _() (src/cg_gallery.rpy:53 para las pestañas, :136 para Return). Traducciones
 * en tl/es/screens.rpy:47-56 y :170-171. Sin esto, el port muestra el inglés
 * del dataset (T-1064). */
static const char *gal_tab_text(const char *bin)
{
	if (!strcmp(bin, "CG"))
		return TX(T_GALLERY_TAB_CG);
	if (!strcmp(bin, "Animaciones"))
		return TX(T_GALLERY_TAB_ANIM);
	if (!strcmp(bin, "Adicionales"))
		return TX(T_GALLERY_TAB_LEWD);
	if (!strcmp(bin, "Personajes"))
		return TX(T_GALLERY_TAB_FULL);
	if (!strcmp(bin, "Fondos"))
		return TX(T_GALLERY_TAB_BG);
	if (!strcmp(bin, "Return"))
		return TX(T_GALLERY_TAB_RETURN);
	return bin;
}

int hd_gallery_draw_tabs(const char *const *names, int n, int active)
{
	int y, spacing, total = 0, x, i;

	if (n < 1 || !hd_gallery_ready())
		return 0;
	hd_gallery_tab_row(&y, &spacing);
	for (i = 0; i < n; i++)
		total += font_width(gal_tab_text(names[i]));
	total += spacing * (n - 1);
	x = (SCREEN_W - total) / 2;
	/* En LAYER_FX lo agregado primero queda arriba (hd_menu.h): el marco va
	 * primero para que se vea sobre el fondo opaco (T-1057: si no, el fondo
	 * lo tapa entero y las pestañas flotan sobre main_menu). */
	img_draw(&gal_art[GAL_SYS_BG].img, LAYER_FX, 0, 0);
	img_draw(&gal_art[GAL_TITLE_BG].img, LAYER_FX, 0, 0);
	for (i = 0; i < n; i++) {
		int selected = i == active;
		const char *label = gal_tab_text(names[i]);

		font_draw(LAYER_TEXT, x, y, label, selected ? 255 : 213, selected ? 255 : 213, selected ? 255 : 7);
		x += font_width(label) + spacing;
	}
	return 1;
}

int hd_gallery_draw_cell(int x, int y, int thumb, int locked, int cursor)
{
	int tw, th;

	if (!hd_gallery_ready())
		return 0;
	hd_gallery_thumb(&tw, &th);
	if (locked) {
		img_draw(&gal_art[GAL_LOCK].img, LAYER_BOX, x, y);
		return 1;
	}
	{
		const Image *image = gal_thumb_get(thumb);

		if (image)
			img_draw(image, LAYER_BOX, x, y);
		else
			video_rect(LAYER_BOX, x, y, tw, th, 20, 20, 20, 0);
	}
	if (cursor) {
		int th2 = (SCREEN_W * 4 + 960) / 1920;

		video_rect(LAYER_TEXT, x, y, tw, th2, 0, 255, 3, 0);
		video_rect(LAYER_TEXT, x, y + th - th2, tw, th2, 0, 255, 3, 0);
		video_rect(LAYER_TEXT, x, y, th2, th, 0, 255, 3, 0);
		video_rect(LAYER_TEXT, x + tw - th2, y, th2, th, 0, 255, 3, 0);
	}
	return 1;
}

int hd_extras_draw(const char *const *items, int n, int cursor, int epilogue)
{
	int x, y, w, max_h, spacing, btn_w, btn_h, vis, first, shown, i;
	int btn_x0, logo_x, logo_y, btn_pitch, btn_y;

	if (n < 1 || !hd_extras_ready())
		return 0;
	hd_extras_rects(&x, &y, &w, &max_h, &spacing, &btn_w, &btn_h);
	vis = (max_h + spacing) / (btn_h + spacing);
	if (vis < 1)
		vis = 1;
	if (vis > n)
		vis = n;
	first = hd_extras_first_row(n, cursor, vis);
	shown = n - first;
	if (shown > vis)
		shown = vis;
	img_draw(&gal_art[GAL_TITLE_VEIL].img, LAYER_FX, 0, 0);
	img_draw(&gal_art[GAL_TITLE_BG].img, LAYER_FX, 0, 0);
	/* Logo idéntico al título (hd_menu.h: geometría pública). */
	hd_title_rects(&btn_x0, &btn_y, &btn_pitch, &logo_x, &logo_y);
	(void)btn_x0;
	(void)btn_y;
	(void)btn_pitch;
	img_draw(&gal_art[GAL_LOGO].img, LAYER_TEXT, logo_x, logo_y);
	for (i = 0; i < shown; i++) {
		int row = first + i;
		int by = y + i * (btn_h + spacing);
		int id = epilogue && gal_art[GAL_EXTRA_BTN_E].img.loaded ? GAL_EXTRA_BTN_E : GAL_EXTRA_BTN;
		int bx = x + (w - btn_w) / 2;
		int selected = row == cursor;
		int tx = bx + (btn_w - font_width(items[row])) / 2;
		int ty = by + (btn_h - font_line_height()) / 2;

		img_draw(&gal_art[id].img, LAYER_BOX, bx, by);
		font_draw(LAYER_TEXT, tx, ty, items[row], selected ? 0 : 255, selected ? 255 : 255, selected ? 3 : 255);
	}
	if (n > vis) {
		int track = vis * (btn_h + spacing) - spacing;
		int thumb = track * vis / n;
		int max_first = n - vis;
		int ty = y + (track - thumb) * first / (max_first ? max_first : 1);
		int sw = SCREEN_W * 18 / 1920;

		if (thumb < SCREEN_H * 20 / 1080)
			thumb = SCREEN_H * 20 / 1080;
		video_rect(LAYER_TEXT, x + w, y, sw, track, 24, 24, 40, 0);
		video_rect(LAYER_TEXT, x + w, ty, sw, thumb, 112, 137, 255, 0);
	}
	return 1;
}

#endif
