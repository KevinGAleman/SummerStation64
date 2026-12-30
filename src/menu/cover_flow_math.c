#include <math.h>

#include "cover_flow_math.h"

#define SCREEN_MIDDLE   (320.0f)
#define WIDE_SQUEEZE    (0.75f)
#define VIEW            (900.0f)
#define DEPTH           (150.0f)
#define TILT_SIN        (0.92718385f)
#define TILT_COS        (0.37460659f)
#define TILT            (1.18682389f)
#define FIRST           (186.0f)
#define EDGE            (10.0f)
#define USUAL_ASPECT    (158.0f / 112.0f)
#define HORIZON_Y       (228.0f)
#define OUTER_DIM       (0.38f)

#define CHASE_PER_MS    (0.011f)
#define CHASE_NEAR      (0.004f)
#define CHASE_MOST      (6)

static float clamped (float v, float low, float high) {
    return (v < low) ? low : ((v > high) ? high : v);
}

bool cover_flow_place (float pos, float aspect, int sides, bool wide, cover_flow_place_t *out) {
    float away = fabsf(pos);
    if (away >= sides + 1 || aspect <= 0.0f || sides < 2) {
        return false;
    }
    float squeeze = wide ? WIDE_SQUEEZE : 1.0f;
    float half = SCREEN_MIDDLE / squeeze;
    float side = (pos < 0.0f) ? -1.0f : 1.0f;
    float near = clamped(away, 0.0f, 1.0f);
    float turned = near * near * (3.0f - 2.0f * near);

    float usual = COVER_FLOW_HEIGHT * USUAL_ASPECT / 2.0f;
    float outermost = (half - EDGE) * (VIEW + DEPTH - usual * TILT_SIN) / VIEW - usual * TILT_COS;
    float first = FIRST * VIEW / (VIEW - DEPTH);
    float step = (outermost - first) / (sides - 1);

    float height = COVER_FLOW_HEIGHT * ((aspect < 1.0f) ? COVER_FLOW_TALL : 1.0f);
    float reach = height * aspect / 2.0f;
    float middle = side * ((away < 1.0f) ? first * turned : first + (away - 1.0f) * step);
    float depth = DEPTH * turned;
    float across = reach * ((turned < 1.0f) ? cosf(TILT * turned) : TILT_COS);
    float inward = reach * side * ((turned < 1.0f) ? sinf(TILT * turned) : TILT_SIN);

    out->left_near = VIEW / (VIEW + depth + inward);
    out->right_near = VIEW / (VIEW + depth - inward);
    out->left = SCREEN_MIDDLE + (middle - across) * out->left_near * squeeze;
    out->right = SCREEN_MIDDLE + (middle + across) * out->right_near * squeeze;
    out->height = height;
    out->bright = 1.0f - OUTER_DIM * clamped((away - 1.0f) / sides, 0.0f, 1.0f);
    if (away > sides) {
        out->bright *= 1.0f - (away - sides);
    }
    return true;
}

float cover_flow_bottom (float near) {
    return COVER_FLOW_BASE_Y - (COVER_FLOW_BASE_Y - HORIZON_Y) * (1.0f - near);
}

float cover_flow_chase (float pos, int target, int ms) {
    float left = target - pos;
    if (left > CHASE_MOST) {
        left = CHASE_MOST;
    } else if (left < -CHASE_MOST) {
        left = -CHASE_MOST;
    }
    left *= expf(-CHASE_PER_MS * ms);
    return (fabsf(left) < CHASE_NEAR) ? (float) target : target - left;
}

int cover_flow_repeat_ms (int held_ms) {
    return (held_ms < 900) ? 150 : ((held_ms < 2000) ? 95 : 60);
}

int cover_flow_wanted (int selected, int entries, int sides, int ahead, int max, int *wanted, int *in_view) {
    int count = 0;
    *in_view = 0;
    if (selected < 0 || selected >= entries || max < 1) {
        return 0;
    }
    wanted[count++] = selected;
    *in_view = 1;
    for (int away = 1; away < entries && count < max; away++) {
        for (int way = 1; way >= -1 && count < max; way -= 2) {
            int index = selected + away * way * ((ahead < 0) ? -1 : 1);
            if (index >= 0 && index < entries) {
                wanted[count++] = index;
                if (away <= sides) {
                    *in_view = count;
                }
            }
        }
    }
    return count;
}
