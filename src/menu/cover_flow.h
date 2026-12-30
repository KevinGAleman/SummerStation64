#ifndef COVER_FLOW_H__
#define COVER_FLOW_H__

#include <stdbool.h>
#include "menu_state.h"

typedef enum {
    COVER_FLOW_TV_NORMAL,
    COVER_FLOW_TV_WIDE,
    COVER_FLOW_TV_COUNT
} cover_flow_tv_t;

const char *cover_flow_tv_name (int value);

bool cover_flow_on (void);

bool cover_flow_screen (void);

void cover_flow_pace (menu_t *menu);

void cover_flow_draw (menu_t *menu);

void cover_flow_tab (const char *name);

void cover_flow_note (const char *words);

int cover_flow_load_list (menu_t *menu, int *wanted, int max, int *in_view);

void cover_flow_selected_place (int *center_x, int *center_y, int *w, int *h);

#endif
