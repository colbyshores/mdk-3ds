// bomber_cursor_tests.cpp -- expectations from the design: a held key is
// axis 1 exactly as before, the stick keeps its magnitude (sensitivity),
// the larger source wins, stick up is cursor up, and a harder press both
// accelerates faster and tops out faster through the existing cursorStep.
#include "bomber_cursor_tests.h"

#include <math.h>
#include <stdio.h>

#include "game/input.h"
#include "scripts/bomber.h"

namespace mdk {
namespace test {
namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) { failures++; printf("bomber cursor FAIL: %s\n", what); }
}
bool near(float a, float b) { return fabsf(a - b) < 0.001f; }
void axes(const Input& in, float* x, float* y) { scripts::Bomber::cursorAxes(in, x, y); }
} // namespace

int runBomberCursorTests() {
    float x = 0.0f, y = 0.0f;
    {   // nothing: still centred axes (the golden path)
        Input in; axes(in, &x, &y);
        check(near(x, 0.0f) && near(y, 0.0f), "no input, no axis");
    }
    {   // buttons unchanged: forward is cursor-up at full axis
        Input in; in.down[kKeyForward] = true; axes(in, &x, &y);
        check(near(y, -1.0f), "forward key is axis -1 (full)");
        Input in2; in2.down[kKeyStrafeRight] = true; axes(in2, &x, &y);
        check(near(x, 1.0f), "strafe key is axis +1 (full)");
    }
    {   // stick keeps magnitude, up is up
        Input in; in.stickY = 0.5f; axes(in, &x, &y);
        check(near(y, -0.5f), "half stick up is axis -0.5");
        Input in2; in2.stickX = -0.25f; axes(in2, &x, &y);
        check(near(x, -0.25f), "quarter stick left is axis -0.25");
    }
    {   // larger source wins, both ways
        Input in; in.down[kKeyForward] = true; in.stickY = 0.5f; axes(in, &x, &y);
        check(near(y, -1.0f), "key beats half stick");
        Input in2; in2.down[kKeyForward] = true; in2.stickY = -1.0f; axes(in2, &x, &y);
        check(near(y, 1.0f), "full stick down beats forward key");
    }
    // Sensitivity through the shipped step: harder axis, faster top speed.
    check(scripts::Bomber::cursorStep(0.0f, 1.0f, 1.0f) >
              scripts::Bomber::cursorStep(0.0f, 0.5f, 1.0f),
          "full press accelerates faster than half press");
    float half = 0.0f, full = 0.0f;
    for (int i = 0; i < 600; i++) {
        half = scripts::Bomber::cursorStep(half, 0.5f, 1.0f);
        full = scripts::Bomber::cursorStep(full, 1.0f, 1.0f);
    }
    check(full > half * 1.9f && half > 0.0f, "full press tops out at twice the half-press speed");
    if (!failures) printf("bomber cursor: all checks passed\n");
    return failures;
}
} // namespace test
} // namespace mdk
