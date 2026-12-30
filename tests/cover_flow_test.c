#include <math.h>
#include <stdio.h>
#include "../src/menu/cover_flow_math.h"

#define WIDE_BOX    (158.0f / 112.0f)

static int checks = 0, failed = 0;

static void ok (bool good, const char *what) {
    checks++;
    if (!good) {
        failed++;
        printf("FAILED: %s\n", what);
    }
}

static cover_flow_place_t at (float pos, int sides, bool wide) {
    cover_flow_place_t p = { 0 };
    ok(cover_flow_place(pos, WIDE_BOX, sides, wide, &p), "a cover in view has a place");
    return p;
}

int main (void) {
    for (int wide = 0; wide < 2; wide++) {
        cover_flow_place_t c = at(0, 4, wide);
        float shape = (c.right - c.left) / c.height * (wide ? 4.0f / 3.0f : 1.0f);
        ok(fabsf((c.left + c.right) / 2 - 320) < 0.01f, "the selected cover is centered");
        ok(fabsf(c.left_near - 1) < 0.001f && fabsf(c.right_near - 1) < 0.001f, "the selected cover faces forward");
        ok(fabsf(shape - WIDE_BOX) < 0.01f, "the selected cover keeps its shape on the TV");
        ok(c.bright > 0.999f, "the selected cover is at full brightness");

        for (int sides = COVER_FLOW_SIDES_MIN; sides <= COVER_FLOW_SIDES_MAX; sides++) {
            float before = c.right;
            for (int i = 1; i <= sides; i++) {
                cover_flow_place_t r = at(i, sides, wide), l = at(-i, sides, wide);
                ok(fabsf((r.left + l.right) - 640) < 0.01f && fabsf((r.right + l.left) - 640) < 0.01f, "the two sides mirror each other");
                ok(r.right_near > r.left_near && l.left_near > l.right_near, "side covers face the middle");
                ok(r.right > before, "each cover shows past the one before it");
                ok(r.right <= 640 && l.left >= 0, "every cover in view is whole");
                ok(r.right > r.left && l.right > l.left, "no cover is inside out");
                before = r.right;
            }
            ok(at(sides, sides, wide).right > 600, "the covers reach the sides of the screen");
            cover_flow_place_t gone;
            ok(!cover_flow_place(sides + 1, WIDE_BOX, sides, wide, &gone), "covers past the last are not drawn");
            ok(!cover_flow_place(-sides - 1, WIDE_BOX, sides, wide, &gone), "nor on the left");
        }

        cover_flow_place_t last = at(-1, 4, wide);
        for (float pos = -0.98f; pos <= 1.0f; pos += 0.02f) {
            cover_flow_place_t p = at(pos, 4, wide);
            ok(p.left > last.left - 2 && fabsf(p.left - last.left) < 14 && fabsf(p.right - last.right) < 14, "a cover glides without jumps");
            last = p;
        }
    }

    cover_flow_place_t tall;
    ok(cover_flow_place(0, 112.0f / 158.0f, 4, true, &tall) && tall.height > COVER_FLOW_HEIGHT, "a tall box stands taller");
    ok(tall.height < COVER_FLOW_BASE_Y - 40, "and stays on the screen");
    ok(fabsf(cover_flow_bottom(1) - COVER_FLOW_BASE_Y) < 0.01f, "the selected cover stands on the floor");
    ok(cover_flow_bottom(0.9f) < COVER_FLOW_BASE_Y, "covers further away stand further up the screen");

    float pos = 0;
    int frames = 0;
    while (pos != 1 && frames < 200) {
        float next = cover_flow_chase(pos, 1, 33);
        ok(next > pos && next <= 1, "moves on without going past");
        pos = next;
        frames++;
    }
    ok(frames < 24, "one step settles in under 0.8 seconds");
    ok(cover_flow_chase(3, 3, 33) == 3, "at rest it stays");
    ok(cover_flow_chase(0, 200, 33) >= 200 - 6, "a long jump starts near its end");
    ok(cover_flow_chase(200, 0, 33) <= 6, "and so backwards");
    ok(cover_flow_chase(5, 4, 2000) == 4, "a long frame lands on the cover");

    ok(cover_flow_repeat_ms(0) >= cover_flow_repeat_ms(1500) && cover_flow_repeat_ms(1500) >= cover_flow_repeat_ms(4000), "holding speeds up");
    ok(cover_flow_repeat_ms(60000) >= 34, "never more than a cover a frame");

    for (int n = 1; n <= 60; n++) {
        for (int s = 0; s < n; s++) {
            for (int ahead = -1; ahead <= 1; ahead += 2) {
                for (int max = 1; max <= 27; max += 13) {
                    int wanted[27], in_view;
                    int count = cover_flow_wanted(s, n, 4, ahead, max, wanted, &in_view);
                    bool good = count >= 1 && count <= max && in_view >= 1 && in_view <= count && wanted[0] == s;
                    for (int i = 0; i < count; i++) {
                        good = good && wanted[i] >= 0 && wanted[i] < n;
                        good = good && (i >= in_view || (wanted[i] >= s - 4 && wanted[i] <= s + 4));
                        for (int j = 0; j < i; j++) {
                            good = good && wanted[i] != wanted[j];
                        }
                    }
                    ok(good, "the covers asked for are in the list, once each, those in view first");
                }
            }
        }
    }
    int wanted[27], in_view;
    cover_flow_wanted(20, 60, 4, 1, 27, wanted, &in_view);
    ok(in_view == 9 && wanted[1] == 21 && wanted[9] == 25, "going right, covers further right come first");
    cover_flow_wanted(20, 60, 4, -1, 27, wanted, &in_view);
    ok(wanted[1] == 19 && wanted[9] == 15, "going left, covers further left come first");
    ok(cover_flow_wanted(0, 0, 4, 1, 27, wanted, &in_view) == 0, "no games, no covers");

    printf("%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
