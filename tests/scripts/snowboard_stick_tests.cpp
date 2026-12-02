// snowboard_stick_tests.cpp -- the left stick on the board, from the design
// (owner, 2026-12-02: the circle pad moves Kurt on the snowboard as X, Y, A, B
// do, as it moves the bomber's cursor): a centred stick leaves the C#'s keys
// and mouse exactly as they were; the stick steers like the turn/strafe keys
// and pushes/brakes like forward/back, keeping its magnitude; the harder of
// stick and keys wins, the stick on a tie; and a pushed stick is asked before
// the mouse (on the 3DS the same stick also moves mouseX).
#include "snowboard_stick_tests.h"

#include <math.h>
#include <stdio.h>

#include "game/input.h"
#include "scripts/snowboard.h"

namespace mdk {
namespace test {
namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) { failures++; printf("snowboard stick FAIL: %s\n", what); }
}
bool near(float a, float b) { return fabsf(a - b) < 0.001f; }
const float kRate = 4.0f;   // snowboard.cpp kSteerRate (the C#'s x 4)
const float kDt = 1.0f;
float steer(const Input& in) { return scripts::Snowboard::turnInput(in, kDt); }
float speed(const Input& in) { return scripts::Snowboard::speedInput(in); }
} // namespace

int runSnowboardStickTests() {
    {   // nothing: no steer, no push (the goldens' path)
        Input in;
        check(near(steer(in), 0.0f) && near(speed(in), 0.0f), "no input, no steer, no push");
    }
    {   // the keys exactly as before
        Input in; in.down[kKeyStrafeRight] = true;
        check(near(steer(in), kRate), "strafe right steers at the full rate");
        Input in2; in2.down[kKeyTurnLeft] = true;
        check(near(steer(in2), -kRate), "turn left steers at the full rate");
        Input in3; in3.down[kKeyForward] = true;
        check(near(speed(in3), 1.0f), "forward pushes");
        Input in4; in4.down[kKeyBack] = true;
        check(near(speed(in4), -1.0f), "back brakes");
    }
    {   // the mouse exactly as before while the stick is centred
        Input in; in.mouseX = 0.25f;
        const float withMouse = steer(in);
        check(withMouse != 0.0f, "a centred stick leaves the mouse steering");
        Input in2; in2.mouseX = 0.25f; in2.down[kKeyStrafeLeft] = true;
        check(near(steer(in2), withMouse), "a centred stick: the mouse still beats the keys (the C#'s order)");
    }
    {   // the stick steers and pushes, keeping its magnitude, up is a push
        Input in; in.stickX = 0.5f;
        check(near(steer(in), 0.5f * kRate), "half stick right is half the steer");
        Input in2; in2.stickX = -1.0f;
        check(near(steer(in2), -kRate), "full stick left is a held key's steer");
        Input in3; in3.stickY = 0.6f;
        check(near(speed(in3), 0.6f) && speed(in3) > 0.0f, "stick up pushes");
        Input in4; in4.stickY = -0.6f;
        check(speed(in4) < 0.0f, "stick down brakes");
    }
    {   // steering with the stick does not also push or brake: y counts only when
        // the stick is held more up/down than sideways
        Input in; in.stickX = 0.8f; in.stickY = 0.5f;
        check(near(speed(in), 0.0f), "mostly sideways: steers, no push");
        check(near(steer(in), 0.8f * kRate), "mostly sideways still steers");
        Input in2; in2.stickX = 0.5f; in2.stickY = 0.6f;
        check(speed(in2) > 0.0f, "mostly up: pushes (and steers)");
        Input in3; in3.stickX = -0.7f; in3.stickY = -0.4f; in3.down[kKeyForward] = true;
        check(near(speed(in3), 1.0f), "a held forward key still pushes while the stick steers");
    }
    {   // the harder source wins; the stick on a tie
        Input in; in.down[kKeyStrafeRight] = true; in.stickX = 0.5f;
        check(near(steer(in), kRate), "a held key beats a half stick");
        Input in2; in2.down[kKeyStrafeRight] = true; in2.stickX = -1.0f;
        check(near(steer(in2), -kRate), "a full stick the other way beats the key");
        Input in3; in3.down[kKeyForward] = true; in3.stickY = -1.0f;
        check(near(speed(in3), -1.0f), "full stick down beats forward (brake)");
    }
    {   // a pushed stick is asked before the mouse it also moves on the 3DS
        Input in; in.stickX = 0.5f; in.mouseX = 40.0f;
        check(near(steer(in), 0.5f * kRate), "the stick, not its mouse echo, steers");
    }
    if (!failures) printf("snowboard stick: all checks passed\n");
    return failures;
}
} // namespace test
} // namespace mdk
