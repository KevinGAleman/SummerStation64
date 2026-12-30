#include <ctype.h>
#include <libdragon.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "baked_art.h"
#include "carousel_art.h"
#include "cover_flow.h"
#include "cover_flow_math.h"
#include "cover_grid.h"
#include "cover_list.h"
#include "display_name.h"
#include "fonts.h"
#include "games_ui.h"
#include "menu_options.h"
#include "title_font.h"
#ifdef COVER_FLOW_SHOTS
#include "cover_flow_shots.h"
#endif

#define SIDES           (4)
#define USUAL_ASPECT    (158.0f / 112.0f)
#define TEXTURE_MEMORY  (4096)
#define MIRROR_BRIGHT   (0.34f)
#define PLAIN_TOP       (0.20f)
#define PLAIN_BOTTOM    (0.12f)
#define ARRIVE_FROM     (0.30f)

#define TITLE_X         (40)
#define TITLE_MIDDLE    (424)
#define TITLE_W         (560)
#define TITLE_H         (96)
#define TITLE_LENGTH    (128)

#define HOLD_FIRST_MS   (320)
#define LETTER_AFTER_MS (1000)
#define NOTE_MS         (1100)
#define LONG_FRAME_MS   (100)

static const entry_t *seen_list = NULL;
static int seen_entries = -1;
static int seen_selected = -1;
static float pos = 0.0f;
static int ahead = 1;
static uint64_t drawn_at = 0;

static uint64_t held_since = 0;
static uint64_t stepped_at = 0;
static bool letter = false;

static char note[TITLE_LENGTH];
static uint64_t note_until = 0;
static char tab_name[TITLE_LENGTH];

const char *cover_flow_tv_name (int value) {
    static const char *const names[COVER_FLOW_TV_COUNT] = { "4:3", "Widescreen" };
    return (value >= 0 && value < COVER_FLOW_TV_COUNT) ? names[value] : "";
}

bool cover_flow_on (void) {
    return cover_layout_now() == COVER_LAYOUT_FLOW;
}

bool cover_flow_screen (void) {
    return cover_flow_on() && games_ui_grid_here();
}

static bool direction_held (void) {
#ifdef COVER_FLOW_SHOTS
    if (cover_flow_shots_holding()) {
        return true;
    }
#endif
    JOYPAD_PORT_FOREACH (port) {
        if (joypad_get_direction(port, JOYPAD_2D_ANY) != JOYPAD_8WAY_NONE) {
            return true;
        }
    }
    return false;
}

void cover_flow_pace (menu_t *menu) {
    uint64_t now = get_ticks_ms();
    if (!direction_held()) {
        held_since = 0;
        letter = false;
        return;
    }
    bool step = menu->actions.go_up || menu->actions.go_down;
    if (held_since == 0) {
        if (step) {
            held_since = now;
            stepped_at = now;
        }
        return;
    }
    int held = (int) (now - held_since);
    int wait = (stepped_at == held_since) ? HOLD_FIRST_MS : cover_flow_repeat_ms(held);
    if (step && (int) (now - stepped_at) < wait) {
        menu->actions.go_up = false;
        menu->actions.go_down = false;
    } else if (step) {
        stepped_at = now;
        letter = held >= LETTER_AFTER_MS;
    }
}

void cover_flow_note (const char *words) {
    snprintf(note, sizeof(note), "%s", words ? words : "");
    note_until = get_ticks_ms() + NOTE_MS;
}

void cover_flow_tab (const char *name) {
    if (!name || !strcmp(name, tab_name)) {
        return;
    }
    if (tab_name[0]) {
        cover_flow_note(name);
    }
    snprintf(tab_name, sizeof(tab_name), "%s", name);
}

static void follow (const cover_list_t *covers) {
    uint64_t now = get_ticks_ms();
    int ms = (int) (now - drawn_at);
    if (covers->list != seen_list || covers->entries != seen_entries || !drawn_at) {
        pos = covers->selected;
    } else {
        if (covers->selected != seen_selected) {
            ahead = (covers->selected > seen_selected) ? 1 : -1;
        }
        pos = cover_flow_chase(pos, covers->selected, (ms > LONG_FRAME_MS) ? LONG_FRAME_MS : ms);
    }
    seen_list = covers->list;
    seen_entries = covers->entries;
    seen_selected = covers->selected;
    drawn_at = now;
}

static void corner (float *v, float x, float y, float bright, float s, float t, float near) {
    v[0] = x;
    v[1] = y;
    v[2] = bright;
    v[3] = bright;
    v[4] = bright;
    v[5] = 1.0f;
    v[6] = s;
    v[7] = t;
    v[8] = near;
}

static void slab (const rdpq_trifmt_t *format, const cover_flow_place_t *p, float from, float to,
                  float bright_from, float bright_to, float s, float t_from, float t_to) {
    float left = cover_flow_bottom(p->left_near), right = cover_flow_bottom(p->right_near);
    float left_h = p->height * p->left_near, right_h = p->height * p->right_near;
    float tl[9], tr[9], br[9], bl[9];
    corner(tl, p->left, left + left_h * from, bright_from, 0, t_from, p->left_near);
    corner(tr, p->right, right + right_h * from, bright_from, s, t_from, p->right_near);
    corner(br, p->right, right + right_h * to, bright_to, s, t_to, p->right_near);
    corner(bl, p->left, left + left_h * to, bright_to, 0, t_to, p->left_near);
    rdpq_triangle(format, tl, tr, br);
    rdpq_triangle(format, tl, br, bl);
}

static void plain_draw (const cover_flow_place_t *p) {
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_SHADE);
        rdpq_mode_dithering(DITHER_BAYER_BAYER);
        slab(&TRIFMT_SHADE, p, -1.0f, 0.0f, PLAIN_TOP * p->bright, PLAIN_BOTTOM * p->bright, 0, 0, 0);
        slab(&TRIFMT_SHADE, p, 0.0f, COVER_FLOW_MIRROR, PLAIN_BOTTOM * MIRROR_BRIGHT * p->bright, 0, 0, 0, 0);
    rdpq_mode_pop();
}

static bool art_draw (surface_t *image, const cover_flow_place_t *p, float arrived, bool cutout) {
    tex_format_t format = surface_get_format(image);
    if (format != FMT_RGBA16 && format != FMT_RGBA32 && format != FMT_CI8) {
        return false;
    }
    int w = image->width, h = image->height;
    int line = (format == FMT_CI8) ? ((w + 7) & ~7) : ((w * 2 + 7) & ~7);
    int band = ((format == FMT_RGBA16) ? TEXTURE_MEMORY : TEXTURE_MEMORY / 2) / line - 1;
    if (band < 1) {
        return false;
    }
    float bright = p->bright * (ARRIVE_FROM + (1.0f - ARRIVE_FROM) * arrived);
    float mirror_from = h * (1.0f - COVER_FLOW_MIRROR);

    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        rdpq_mode_persp(true);
        rdpq_mode_dithering(DITHER_BAYER_BAYER);
        rdpq_mode_combiner(RDPQ_COMBINER_TEX_SHADE);
        if (cutout) {
            rdpq_mode_alphacompare(128);
        }
        baked_art_tlut(image);
        for (int top = 0; top < h; top += band) {
            int bottom = (top + band < h) ? top + band : h;
            rdpq_tex_upload_sub(TILE0, image, NULL, 0, top, w, (bottom < h) ? bottom + 1 : h);
            slab(&TRIFMT_SHADE_TEX, p, (float) top / h - 1.0f, (float) bottom / h - 1.0f, bright, bright, w, top, bottom);
            if (bottom > mirror_from) {
                float t = (top > mirror_from) ? top : mirror_from;
                float near = (float) (h - bottom) / h, far = (h - t) / h;
                float light = MIRROR_BRIGHT * bright;
                slab(&TRIFMT_SHADE_TEX, p, near, far, light * (1.0f - near / COVER_FLOW_MIRROR), light * (1.0f - far / COVER_FLOW_MIRROR), w, bottom, t);
            }
        }
    rdpq_mode_pop();
    return true;
}

static void cover_draw (menu_t *menu, int index) {
    cover_flow_place_t place;
    float aspect;
    if (!carousel_art_aspect(menu, index, &aspect)) {
        aspect = USUAL_ASPECT;
    }
    bool wide = options_get(OPTION_FLOW_TV) == COVER_FLOW_TV_WIDE;
    if (!cover_flow_place(index - pos, aspect, SIDES, wide, &place)) {
        return;
    }
    surface_t *image;
    uint32_t key;
    if (carousel_art_picture(menu, index, false, &image, &key) != ART_TINT_KNOWN
        || !art_draw(image, &place, carousel_art_arrive(menu, index), carousel_art_cutout(menu, index))) {
        plain_draw(&place);
    }
}

static void title_draw (const char *words, uint8_t font) {
    rdpq_text_printf(&(rdpq_textparms_t) {
        .width = TITLE_W,
        .height = TITLE_H,
        .align = ALIGN_CENTER,
        .valign = VALIGN_CENTER,
        .wrap = WRAP_ELLIPSES,
        .style_id = STL_WHITE,
    }, font, TITLE_X, TITLE_MIDDLE - TITLE_H / 2, "%s", words);
}

static void name_draw (const char *name) {
    static char shown[TITLE_LENGTH];
    static uint8_t font = FNT_DEFAULT;
    if (strncmp(shown, name, sizeof(shown) - 1) != 0) {
        snprintf(shown, sizeof(shown), "%s", name);
        font = title_font_pick(name, TITLE_W);
    }
    title_draw(name, font);
}

static void letter_draw (const char *name) {
    if (!strncasecmp(name, "The ", 4)) {
        name += 4;
    }
    unsigned char first = (unsigned char) name[0];
    char words[2] = { (first < 0x80 && isalnum(first)) ? (char) toupper(first) : '#', '\0' };
    title_draw(words, title_font_letter());
}

void cover_flow_draw (menu_t *menu) {
    const cover_list_t *covers = cover_list_current(menu);
    follow(covers);

    int low = (int) floorf(pos) - SIDES, high = (int) ceilf(pos) + SIDES;
    while (low <= high) {
        int index = (pos - low >= high - pos) ? low++ : high--;
        if (index >= 0 && index < covers->entries) {
            cover_draw(menu, index);
        }
    }

    const char *name = display_name(&covers->list[covers->selected]);
    if (letter) {
        letter_draw(name);
    } else if (get_ticks_ms() < note_until) {
        name_draw(note);
    } else {
        name_draw(name);
    }
}

int cover_flow_load_list (menu_t *menu, int *wanted, int max, int *in_view) {
    const cover_list_t *covers = cover_list_current(menu);
    int most = (!is_memory_expanded() && max > COVER_GRID_KEPT_4MB) ? COVER_GRID_KEPT_4MB : max;
    return cover_flow_wanted(covers->selected, covers->entries, SIDES, ahead, most, wanted, in_view);
}

void cover_flow_selected_place (int *center_x, int *center_y, int *w, int *h) {
    cover_flow_place_t place;
    cover_flow_place(0, USUAL_ASPECT, SIDES, options_get(OPTION_FLOW_TV) == COVER_FLOW_TV_WIDE, &place);
    *center_x = (int) ((place.left + place.right) / 2);
    *center_y = COVER_FLOW_BASE_Y - COVER_FLOW_HEIGHT / 2;
    *w = (int) (place.right - place.left);
    *h = COVER_FLOW_HEIGHT;
}
