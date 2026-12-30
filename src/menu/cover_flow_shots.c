#include "cover_flow_shots.h"

#ifdef COVER_FLOW_SHOTS

#include <stdio.h>

#define CHUNK   (3 * 1024)

typedef enum { REST, TAP_RIGHT, TAP_LEFT, HOLD_RIGHT, HOLD_LEFT, PRESS_A, START, BACK } act_t;

typedef struct {
    act_t act;
    int ms;
    const char *shot;
} step_t;

static const step_t steps[] = {
    { REST, 4000, "start" },
    { TAP_RIGHT, 100, "gliding" },
    { REST, 1500, "second" },
    { HOLD_RIGHT, 700, NULL },
    { REST, 1500, "middle" },
    { HOLD_RIGHT, 1700, "letter" },
    { REST, 1500, "stopped" },
    { HOLD_LEFT, 2800, NULL },
    { REST, 1500, "back-at-start" },
    { START, 100, NULL },
    { REST, 1200, "settings" },
    { BACK, 100, NULL },
    { REST, 1200, "back" },
    { PRESS_A, 400, "play" },
    { REST, 2500, "after-play" },
};

static int at = 0;
static uint64_t since = 0;
static bool pressed = false;
static int frames = 0;

static act_t act (void) {
    return (at < (int) (sizeof(steps) / sizeof(steps[0]))) ? steps[at].act : REST;
}

bool cover_flow_shots_holding (void) {
    act_t a = act();
    return a == TAP_RIGHT || a == TAP_LEFT || a == HOLD_RIGHT || a == HOLD_LEFT;
}

void cover_flow_shots_input (menu_t *menu) {
    if (menu->mode == MENU_MODE_STARTUP && at == 0) {
        menu->next_mode = MENU_MODE_BROWSER;
    }
    switch (act()) {
        case HOLD_RIGHT: menu->actions.go_right = true; break;
        case HOLD_LEFT: menu->actions.go_left = true; break;
        case TAP_RIGHT: menu->actions.go_right = !pressed; break;
        case TAP_LEFT: menu->actions.go_left = !pressed; break;
        case START: menu->actions.settings = !pressed; break;
        case BACK: menu->actions.back = !pressed; break;
        case PRESS_A: menu->actions.enter = !pressed; break;
        default: break;
    }
    pressed = true;
}

static void put_base64 (const uint8_t *data, int size) {
    static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    static char line[(CHUNK / 3) * 4 + 2];
    for (int start = 0; start < size; start += CHUNK) {
        int n = (size - start < CHUNK) ? (size - start) : CHUNK;
        int out = 0;
        for (int i = 0; i < n; i += 3) {
            uint32_t v = (uint32_t) data[start + i] << 16;
            if (i + 1 < n) v |= (uint32_t) data[start + i + 1] << 8;
            if (i + 2 < n) v |= data[start + i + 2];
            line[out++] = digits[(v >> 18) & 63];
            line[out++] = digits[(v >> 12) & 63];
            line[out++] = (i + 1 < n) ? digits[(v >> 6) & 63] : '=';
            line[out++] = (i + 2 < n) ? digits[v & 63] : '=';
        }
        line[out++] = '\n';
        fwrite(line, 1, out, stderr);
    }
}

static void send (surface_t *display, const char *name) {
    int w = display->width, h = display->height;
    const uint8_t *pixels = VirtualUncachedAddr(display->buffer);
    fprintf(stderr, "\n@@SHOT 0 %d %d %s\n", w, h, name);
    for (int y = 0; y < h; y++) {
        put_base64(pixels + y * display->stride, w * 2);
    }
    fprintf(stderr, "@@END 0\n");
}

void cover_flow_shots_after_frame (menu_t *menu, surface_t *display) {
    int count = sizeof(steps) / sizeof(steps[0]);
    uint64_t now = get_ticks_ms();
    if (menu->mode != MENU_MODE_BROWSER && at == 0) {
        since = now;
        return;
    }
    frames++;
    if (at >= count || (int) (now - since) < steps[at].ms) {
        return;
    }
    fprintf(stderr, "\n@@STEP %d mode %d selected %d of %d, %d frames in %d ms\n", at, (int) menu->mode,
        (int) menu->browser.selected, (int) menu->browser.entries, frames, (int) (now - since));
    if (steps[at].shot) {
        rspq_wait();
        send(display, steps[at].shot);
    }
    at++;
    pressed = false;
    frames = 0;
    since = get_ticks_ms();
    if (at >= count) {
        fprintf(stderr, "\n@@DONE\n");
    }
}

#endif
