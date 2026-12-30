#ifndef COVER_FLOW_SHOTS_H__
#define COVER_FLOW_SHOTS_H__

#include <stdbool.h>
#include <libdragon.h>
#include "menu_state.h"

bool cover_flow_shots_holding (void);
void cover_flow_shots_input (menu_t *menu);
void cover_flow_shots_after_frame (menu_t *menu, surface_t *display);

#endif
