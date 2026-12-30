#ifndef COVER_FLOW_MATH_H__
#define COVER_FLOW_MATH_H__

#include <stdbool.h>

#define COVER_FLOW_SIDES_MIN    (3)
#define COVER_FLOW_SIDES_MAX    (5)
#define COVER_FLOW_BASE_Y       (318)
#define COVER_FLOW_HEIGHT       (196)
#define COVER_FLOW_TALL         (1.16f)
#define COVER_FLOW_MIRROR       (0.42f)

typedef struct {
    float left, right;
    float left_near, right_near;
    float height;
    float bright;
} cover_flow_place_t;

bool cover_flow_place (float pos, float aspect, int sides, bool wide, cover_flow_place_t *out);

float cover_flow_bottom (float near);

float cover_flow_chase (float pos, int target, int ms);

int cover_flow_repeat_ms (int held_ms);

int cover_flow_wanted (int selected, int entries, int sides, int ahead, int max, int *wanted, int *in_view);

#endif
