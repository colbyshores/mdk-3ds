// ============================================================================
// input_3ds_tests.cpp — see input_3ds_tests.h.
//
// WHAT IS PINNED HERE, and where each number came from:
//
//   1. THE DIGITAL MAP. One row per button: the OWNER'S DEFAULTS of 2026-11-19
//      (controls_3ds.h), and the controls.ini format they are written in and
//      read back from -- the defaults, a round trip, bad and unknown lines,
//      multi-button bindings, and every action false with its buttons up.
//   2. THE LOOK'S EXACT BITS. Hand-derived float arithmetic, one operation at a
//      time, with the rounding written out for the rows a reader is asked to
//      believe. Each pinned pattern was then produced a second time by an
//      exact-rational model of the same operation chain (see the progress log
//      for the derivation script) — two independent roundings agreeing is what
//      makes a pinned bit pattern evidence rather than a transcription of the
//      implementation.
//   3. THE DEAD ZONE, THE FRAME-GAP CLAMP, THE SIGN of each axis, symmetry, and
//      monotonicity. PROPERTIES of the C# formula, which do not depend on any
//      particular rounding.
//   4. THE MOUSE IS THE GAME'S to drain, not the platform's.
//   6. THE RUN CONTROLS (owner 2026-11-27): the toggle on ZL and SELECT, ZR
//      inverting it both ways; the New 3DS's C-Stick walk with its dead zone and
//      sectors; SWAP STICKS on and off, and ignored without a C-Stick; and the
//      controls.ini migration of a file written before them.
//
// The constants are the C#'s: GamepadMap.DeadZone 0.15, Curve 2, LookRate
// (180, 120) deg/s, Input.LookDegrees 0.15 deg per count, Gamepads.MaxStep 0.1 s.
// ============================================================================

#include "input_3ds_tests.h"

#include <stdio.h>
#include <string.h>

#include <limits>

#include "platform/controls_3ds.h"
#include "platform/input_3ds.h"

#include <string>

using namespace mdk;

namespace {

int failures = 0;

void expect(const char* what, long long got, long long want) {
    if (got != want) {
        printf("  FAIL: %s was %lld, expected %lld\n", what, got, want);
        failures++;
    }
}

unsigned bitsOf(float value) {
    unsigned bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

void expectBits(const char* what, float got, unsigned want) {
    if (bitsOf(got) != want) {
        printf("  FAIL: %s was %08X, the derivation has %08X\n", what, bitsOf(got), want);
        failures++;
    }
}

// A frame-gap of one 60 Hz step, which is the step the level runs on
// (flow::kViewerStep) and the number the 3DS frontend's self-test quotes.
const float kStep = 1.0f / 60.0f;

Input applied(const HidFrame& frame, float seconds) {
    Input input;
    input3dsApply(frame, seconds, defaultControlBindings(), &input);
    return input;
}

HidFrame stick(int32_t x, int32_t y) {
    HidFrame frame;
    frame.padX = x;
    frame.padY = y;
    return frame;
}

HidFrame buttons(uint32_t held) {
    HidFrame frame;
    frame.held = held;
    return frame;
}

// ---------------------------------------------------------------------------
// 1. The digital map. For each button, exactly the actions it binds and nothing
//    else is down. X and B are also the scope's zoom (owner 2026-11-21), which
//    only the scope reads (input3dsScopeButtons decides in sniper mode).
// ---------------------------------------------------------------------------
void testDigitalMap() {
    struct Row {
        uint32_t held;
        int key; // -1: no action at all
        const char* what;
        int also = -1; // a second action the same button binds
    };
    const Row rows[] = {
        {kHidX, kKeyForward, "X walks forward (and is zoom in)", kKeyZoomIn},
        {kHidB, kKeyBack, "B walks back (and is zoom out)", kKeyZoomOut},
        {kHidY, kKeyStrafeLeft, "Y strafes left"},
        {kHidA, kKeyStrafeRight, "A strafes right"},
        {kHidL, kKeyJump, "L jumps"},
        {kHidR, kKeyFire, "R fires"},
        {kHidZR, -1, "ZR is the run button: no game action of its own (input3dsRun)"},
        {kHidDLeft, kKeyItemPrevious, "D-pad left is the previous item"},
        {kHidDRight, kKeyItemNext, "D-pad right is the next item"},
        {kHidDUp, kKeySniper, "D-pad up is the sniper key"},
        {kHidDDown, kKeyUseItem, "D-pad down uses the item"},
        {kHidZL, -1, "ZL is the run toggle: no game action of its own (input3dsRun)"},
        {kHidStart, -1, "Start is the frontend's pause menu, no game action"},
        {kHidSelect, -1, "Select is the run toggle too: no game action of its own"},
    };

    for (const Row& row : rows) {
        const Input input = applied(buttons(row.held), kStep);
        for (int key = 0; key < kKeyCount; key++) {
            const bool want = (key == row.key) || (key == row.also);
            if (input.down[key] != want) {
                printf("  FAIL: %s -- action %d was %d, expected %d\n", row.what, key,
                       (int)input.down[key], (int)want);
                failures++;
            }
        }
    }

    // The turn axes are the keyboard's on this target: the view turns with the
    // circle pad, so no button may hold them.
    const Input all = applied(buttons(kHidDUp | kHidDDown | kHidDLeft | kHidDRight | kHidA |
                                      kHidB | kHidX | kHidY | kHidR | kHidL | kHidZL | kHidZR |
                                      kHidStart | kHidSelect),
                              kStep);
    expect("every button at once still leaves the turn axes alone", (int)all.down[kKeyTurnLeft], 0);
    expect("and the right turn axis", (int)all.down[kKeyTurnRight], 0);
    expect("and Escape is no button's on this target", (int)all.down[kKeyEscape], 0);
    expect("forward and back can both be held, as on a keyboard",
           (int)(all.down[kKeyForward] && all.down[kKeyBack]), 1);
    expect("and the axis is then zero, as the C#'s Kurt.Axis", (int)(all.axis(kKeyForward, kKeyBack) == 0.0f), 1);

    // The whole digital state comes from THIS frame: a release has to clear, or
    // the player walks forever. This is the row the double-swap bug in
    // ../forsaken/3DS_PORT_NOTES.md would have passed.
    const Input released = applied(buttons(0), kStep);
    int anyDown = 0;
    for (int key = 0; key < kKeyCount; key++) {
        anyDown += released.down[key] ? 1 : 0;
    }
    expect("an empty mask clears every action", anyDown, 0);
}

// ---------------------------------------------------------------------------
// 2. The look's exact bits.
//
// The chain, in the C#'s order (GamepadMap.Look then Input.AddLook):
//   n = pad / reach ; length = sqrt(nx^2 + ny^2) ; tilt = min(length, 1)
//   ramp = (tilt - 0.15f) / (1.0f - 0.15f) ; strength = ramp * ramp
//   dir = n / length ; degrees = ((dir * strength) * rate) * step
//   counts = degrees / 0.15f
//
// DERIVATION of the 20.0 row, by hand, so the reader can check it:
//   full tilt right: nx = 155/155 = 1, length = 1, tilt = 1.
//   1.0f - 0.15f: 0.15f is 0.1500000059604644775390625, so the difference is
//   0.8499999940395355224609375, exactly halfway between the two nearest floats
//   -- ties to even picks 0x3F59999A = 0.85000002384185791015625, which is also
//   what 0.85f rounds to, so ramp is 1.0 EXACTLY and so is strength.
//   degrees = 180.0f * (1/60f): 1/60f = 0.01666666753590106964111328125, the
//   exact product is 3.0000001564621925354003906250, which is 0.65625 ulp above
//   3 (ulp(3) = 2^-22), so it rounds UP to 3.0000002384185791015625.
//   counts = 3.0000002384185791015625 / 0.1500000059604644775390625 =
//   20.000000794728564, which is 0.4167 ulp above 20 (ulp(20) = 2^-19), so it
//   rounds back to EXACTLY 20.0 -- the number the 3DS frontend logs.
//
// DERIVATION of the 119.99999237060547 row (the clamp boundary, step = 0.1f):
//   180.0f * 0.1f: 0.1f = 0.100000001490116119384765625, the product is
//   18.0000002682209014892578125 = 0.1406 ulp above 18 -> exactly 18.0.
//   18.0 / 0.15f = 119.99999523162842 = 0.625 ulp BELOW 120 (ulp(120) = 2^-17),
//   so it rounds down one ulp to 119.99999237060546875 = 0x42EFFFFF.
//
// The Y rows are the same chain at 120 deg/s: 120.0f * (1/60f) is
// 2.00000010430812835693359375, which is 0.4375 ulp above 2 and rounds DOWN to
// exactly 2.0 -- a different rounding than the X row's, because the rate
// differs -- and 2.0 / 0.15f is 67108864/5033165 = 13.33333280351429, which is
// 0.2222 ulp BELOW 0x41555555 = 13.333333015441895 (ulp = 2^-20), so it rounds
// UP to that same 0x41555555 (review-7 F3 corrected this paragraph: it said
// 13.333332807028579 and called it above the pin, and the pin is what the
// arithmetic actually reaches).
// ---------------------------------------------------------------------------
void testLookBits() {
    const Input right = applied(stick(155, 0), kStep);
    expectBits("full right for one 60 Hz step", right.mouseX, 0x41A00000); // 20.0
    expectBits("and no pitch at all", right.mouseY, 0x00000000);

    const Input left = applied(stick(-155, 0), kStep);
    expectBits("full left is the same turn, negated", left.mouseX, 0xC1A00000);

    const Input up = applied(stick(0, 155), kStep);
    expectBits("libctru's dy is UP, and the look's y is down", up.mouseY, 0xC1555555);
    expectBits("and looking up turns nothing", up.mouseX, 0x00000000);

    const Input down = applied(stick(0, -155), kStep);
    expectBits("looking down is the same pitch, negated", down.mouseY, 0x41555555);

    // The clamp boundary: 0.1 s is Gamepads.MaxStep, and a longer gap buys the
    // same look and no more.
    const Input clamped = applied(stick(155, 0), 0.1f);
    expectBits("one tenth of a second at full tilt", clamped.mouseX, 0x42EFFFFF);
    const Input stalled = applied(stick(155, 0), 100.0f);
    expectBits("a stalled frame buys no more look than the clamp", stalled.mouseX,
               bitsOf(clamped.mouseX));

    // A full tilt on a diagonal: the tilt clamps to 1, so strength is 1 and the
    // DIRECTION is what is unit -- 1/sqrt(2) on each axis (0x3F3504F3), which is
    // why the two components are the X and Y rates times that, and why the ratio
    // of the two is the ratio of the two rates.
    const Input diagonal = applied(stick(155, 155), 0.1f);
    expectBits("a full diagonal", diagonal.mouseX, 0x42A9B4A4);
    expectBits("turns and pitches together", diagonal.mouseY, 0xC2624630);

    // A gap that is zero, negative or NaN looks nowhere. The NaN row is the one
    // that matters: a poisoned accumulator would spin the view for every frame
    // after it, and there is no way back short of a restart.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    expectBits("a zero gap does not look", applied(stick(155, 0), 0.0f).mouseX, 0x00000000);
    expectBits("a negative gap does not look", applied(stick(155, 0), -1.0f).mouseX, 0x00000000);
    expectBits("a NaN gap does not look", applied(stick(155, 0), nan).mouseX, 0x00000000);
    expectBits("and leaves no poison behind", applied(stick(155, 0), nan).mouseY, 0x00000000);
}

// ---------------------------------------------------------------------------
// 3. The dead zone, the curve's shape, and symmetry: properties of the C#
//    formula, independent of any particular rounding.
// ---------------------------------------------------------------------------
void testLookProperties() {
    // GamepadMap.DeadZone is 0.15 OF THE REACH: 0.15 * 155 = 23.25, so 23 is
    // inside the dead zone and 24 is outside it. There is no raw value between
    // them, so this is the whole boundary.
    expectBits("23 of 155 is inside the dead zone", applied(stick(23, 0), 0.1f).mouseX, 0x00000000);
    expect("24 of 155 is outside it", applied(stick(24, 0), 0.1f).mouseX > 0.0f, 1);

    // Monotone in the tilt, and the curve is convex: half tilt is well under half
    // the look of full tilt (Curve 2 squares the ramp past the dead zone).
    const float quarter = applied(stick(39, 0), 0.1f).mouseX;
    const float half = applied(stick(100, 0), 0.1f).mouseX;
    const float full = applied(stick(155, 0), 0.1f).mouseX;
    expect("the look grows with the tilt", half > quarter, 1);
    expect("and keeps growing to full tilt", full > half, 1);
    expect("the curve is convex, not linear", half < full * 0.5f, 1);

    // Symmetry: the same tilt the other way is the same look negated, on both
    // axes. A sign error in the normalisation breaks this and the bits rows
    // above would not catch it, because they are all full tilt.
    expectBits("left is right negated", applied(stick(-100, 0), 0.1f).mouseX,
               bitsOf(-applied(stick(100, 0), 0.1f).mouseX));
    expectBits("down is up negated", applied(stick(0, -100), 0.1f).mouseY,
               bitsOf(-applied(stick(0, 100), 0.1f).mouseY));

    // Past the reach (the pad can report a diagonal whose raw length exceeds it)
    // the tilt clamps, so the look must NOT keep growing.
    expect("a raw length over the reach does not look faster than full tilt",
           applied(stick(200, 0), 0.1f).mouseX <= full, 1);

    // The two axes are independent: pushing right must not pitch, pushing up must
    // not turn, at any tilt inside the dead zone or out of it.
    expectBits("a pure horizontal stick never pitches", applied(stick(120, 0), 0.1f).mouseY, 0);
    expectBits("a pure vertical stick never turns", applied(stick(0, 120), 0.1f).mouseX, 0);
}

// ---------------------------------------------------------------------------
// 4. The mouse belongs to the game. The platform ADDS; the consumer takes. If
//    the platform drained it, Player::mouseLook would see nothing and Kurt would
//    never turn; if neither drained it, the view would run away.
// ---------------------------------------------------------------------------
void testTheMouseIsDrainedByTheGame() {
    Input input;
    input3dsApply(stick(155, 0), kStep, defaultControlBindings(), &input);
    const float first = input.mouseX;
    expect("one frame accumulates", first > 0.0f, 1);

    input3dsApply(stick(155, 0), kStep, defaultControlBindings(), &input);
    expectBits("two frames accumulate", input.mouseX, bitsOf(first + first));

    expectBits("and taking it hands over exactly what was there", input.takeMouseX(),
               bitsOf(first + first));
    expectBits("leaving nothing for the next frame", input.takeMouseX(), 0x00000000);
    expectBits("the pitch is taken separately", input.takeMouseY(), 0x00000000);
}

// ---------------------------------------------------------------------------
// 5. The controls file (sdmc:/3ds/mdk/controls.ini; controls_3ds.h).
// ---------------------------------------------------------------------------
void expectText(const char* what, const std::string& got, const char* want) {
    if (got != want) {
        printf("  FAIL: %s was \"%s\", expected \"%s\"\n", what, got.c_str(), want);
        failures++;
    }
}

// The owner's list, row by row, independently of defaultControlBindings' body.
void testTheDefaults() {
    const ControlBindings d = defaultControlBindings();
    expect("forward = X", d.buttons[kKeyForward], kHidX);
    expect("back = B", d.buttons[kKeyBack], kHidB);
    expect("strafe left = Y", d.buttons[kKeyStrafeLeft], kHidY);
    expect("strafe right = A", d.buttons[kKeyStrafeRight], kHidA);
    expect("jump = L", d.buttons[kKeyJump], kHidL);
    expect("fire = R (ZR is the run button since 2026-11-27)", d.buttons[kKeyFire], kHidR);
    expect("item previous = D-pad left", d.buttons[kKeyItemPrevious], kHidDLeft);
    expect("item next = D-pad right", d.buttons[kKeyItemNext], kHidDRight);
    expect("sniper = D-pad up", d.buttons[kKeySniper], kHidDUp);
    expect("use item = D-pad down", d.buttons[kKeyUseItem], kHidDDown);
    expect("turbo's own hold is unbound", d.buttons[kKeyTurbo], 0);
    expect("run toggle = ZL + SELECT", d.buttons[kControlRunToggle], kHidZL | kHidSelect);
    expect("run button = ZR", d.buttons[kControlRunHold], kHidZR);
    expect("zoom in = X (owner 2026-11-21)", d.buttons[kKeyZoomIn], kHidX);
    expect("zoom out = B (owner 2026-11-21)", d.buttons[kKeyZoomOut], kHidB);
    expect("noclip's down is unbound (package #21; the owner picks it)", d.buttons[kKeyDown], 0);
    expect("the turn axes have no buttons", d.buttons[kKeyTurnLeft] | d.buttons[kKeyTurnRight], 0);
    expect("escape has none (START is the pause menu)", d.buttons[kKeyEscape], 0);
    // No default uses START (the frontend's menu); SELECT is the run toggle's
    // alone, and no game action shares it, ZL or ZR.
    uint32_t all = 0;
    for (int key = 0; key < kKeyCount; key++) {
        all |= d.buttons[key];
    }
    expect("no game action's default binds START, SELECT, ZL or ZR",
           all & (kHidStart | kHidSelect | kHidZL | kHidZR), 0);
    expect("and the run binds no START", (d.buttons[kControlRunToggle] |
                                          d.buttons[kControlRunHold]) & kHidStart, 0);
    expectText("the boot log's line", describeControls(d),
               "forward=X back=B strafe_left=Y strafe_right=A jump=L fire=R "
               "item_previous=DLEFT item_next=DRIGHT sniper=DUP zoom_in=X zoom_out=B "
               "use_item=DDOWN turbo=none down=none run_toggle=ZL+SELECT run_hold=ZR");
}

// THE SCOPE'S BUTTONS (owner 2026-11-21): in sniper mode X zooms in and B zooms
// out without tilting; outside it X and B are forward and back as always.
void testTheScopeButtons() {
    const ControlBindings d = defaultControlBindings();
    Input input;
    HidFrame frame;
    frame.held = kHidX;
    input3dsApply(frame, kStep, d, &input);
    expect("walking: X is forward", input.down[kKeyForward] ? 1 : 0, 1);
    input3dsScopeButtons(frame.held, d, &input);
    expect("scope: X does not tilt", input.down[kKeyForward] ? 1 : 0, 0);
    expect("scope: X zooms in", input.down[kKeyZoomIn] ? 1 : 0, 1);
    expect("scope: X does not zoom out", input.down[kKeyZoomOut] ? 1 : 0, 0);
    frame.held = kHidB;
    input3dsApply(frame, kStep, d, &input);
    input3dsScopeButtons(frame.held, d, &input);
    expect("scope: B does not tilt", input.down[kKeyBack] ? 1 : 0, 0);
    expect("scope: B zooms out", input.down[kKeyZoomOut] ? 1 : 0, 1);
    // A controls.ini that gives the zoom its own buttons keeps forward's tilt.
    ControlBindings own = d;
    own.buttons[kKeyZoomIn] = kHidL;
    own.buttons[kKeyZoomOut] = kHidDDown;
    frame.held = kHidX | kHidL;
    input3dsApply(frame, kStep, own, &input);
    input3dsScopeButtons(frame.held, own, &input);
    expect("own zoom buttons: X still tilts", input.down[kKeyForward] ? 1 : 0, 1);
    expect("own zoom buttons: L zooms in", input.down[kKeyZoomIn] ? 1 : 0, 1);
}

// The default file, written and read back, is the defaults; a file of only
// comments is the defaults; an edited table survives its own round trip.
void testTheRoundTrip() {
    const ControlBindings d = defaultControlBindings();
    const std::string text = writeControls(d);
    ControlBindings parsed;   // all unbound: every bit must come from the text
    ControlsReport report;
    parseControls(text.data(), text.size(), &parsed, &report);
    for (int key = 0; key < kControlCount; key++) {
        if (parsed.buttons[key] != d.buttons[key]) {
            printf("  FAIL: round trip of action %d: %08X, wrote %08X\n", key,
                   (unsigned)parsed.buttons[key], (unsigned)d.buttons[key]);
            failures++;
        }
    }
    expect("sixteen action lines taken", report.applied, 16);
    expect("the file says version 2", report.version, 2);
    expect("none bad", report.bad, 0);
    expect("none unknown", report.unknown, 0);
    expect("every line a line: the text ends with a newline", text.empty() ? 0 : text.back(), '\n');

    ControlBindings edited = d;
    edited.buttons[kKeyJump] = kHidL | kHidA | kHidStart;
    edited.buttons[kKeySniper] = 0;
    const std::string editedText = writeControls(edited);
    ControlBindings back = defaultControlBindings();
    parseControls(editedText.data(), editedText.size(), &back, nullptr);
    expect("a three-button jump survives", back.buttons[kKeyJump], kHidL | kHidA | kHidStart);
    expect("an unbound sniper survives as none", back.buttons[kKeySniper], 0);
    expect("and the file spells it none", editedText.find("sniper=none\n") != std::string::npos, 1);
    expect("and the jump in the fixed order", editedText.find("jump=A+L+START\n") != std::string::npos, 1);
}

// A bad value keeps that action's default; an unknown key is ignored; both are
// counted and the first is named; any case and spaces are accepted.
void testBadAndUnknownLines() {
    const char text[] =
        "# a comment\n"
        "; another\n"
        "\n"
        "  Fire = r + zr  \r\n"
        "jump=Q\n"
        "forward=\n"
        "back=B+\n"
        "strafe_left=Y+DUP\n"
        "crouch=A\n"
        "no equals sign here\n"
        "use_item=none";
    ControlBindings b = defaultControlBindings();
    b.buttons[kKeyFire] = 0;   // so the line has to set it
    ControlsReport report;
    parseControls(text, sizeof(text) - 1, &b, &report);
    expect("fire parsed in any case, with spaces and a CR", b.buttons[kKeyFire], kHidR | kHidZR);
    expect("a button that does not exist keeps jump's default", b.buttons[kKeyJump], kHidL);
    expect("an empty value keeps forward's default", b.buttons[kKeyForward], kHidX);
    expect("a dangling + keeps back's default", b.buttons[kKeyBack], kHidB);
    expect("a two-button strafe", b.buttons[kKeyStrafeLeft], kHidY | kHidDUp);
    expect("none unbinds, on the last line with no newline", b.buttons[kKeyUseItem], 0);
    expect("three lines taken", report.applied, 3);
    expect("three bad", report.bad, 3);
    expect("two unknown (crouch, and a line with no '=')", report.unknown, 2);
    expectText("the first problem is named", report.firstProblem, "line 5: jump=Q");
    expect("an untouched action keeps its default", b.buttons[kKeyItemNext], kHidDRight);
    expect("a file with no version line is version 1", report.version, 1);
    // The button names one by one.
    expect("ZL", controlButtonBit("zl", 2), kHidZL);
    expect("DRIGHT", controlButtonBit("DRight", 6), kHidDRight);
    expect("SELECT", controlButtonBit("SELECT", 6), kHidSelect);
    expect("not a button", controlButtonBit("ZZ", 2), 0);
    expectText("none for an empty mask", formatControlButtons(0), "none");
}

// Through the mapping: a multi-button action is held by ANY of its buttons, and
// with its buttons up every action reads false -- for every action, under the
// defaults and under a table that binds every button somewhere.
void testTheBindingsThroughTheMapping() {
    ControlBindings b = defaultControlBindings();
    b.buttons[kKeyJump] = kHidL | kHidA;
    Input input;
    input3dsApply(buttons(kHidA), kStep, b, &input);
    expect("A alone holds the two-button jump", (int)input.down[kKeyJump], 1);
    expect("and the strafe A also binds", (int)input.down[kKeyStrafeRight], 1);
    input3dsApply(buttons(kHidL), kStep, b, &input);
    expect("L alone holds it too", (int)input.down[kKeyJump], 1);
    expect("and A's strafe is released", (int)input.down[kKeyStrafeRight], 0);

    const uint32_t everyButton = kHidA | kHidB | kHidX | kHidY | kHidL | kHidR | kHidZL | kHidZR |
                                 kHidStart | kHidSelect | kHidDUp | kHidDDown | kHidDLeft |
                                 kHidDRight;
    const ControlBindings tables[2] = {defaultControlBindings(), b};
    for (int t = 0; t < 2; t++) {
        for (int key = 0; key < kKeyCount; key++) {
            // Every button EXCEPT this action's own held: it must read false.
            Input held;
            input3dsApply(buttons(everyButton & ~tables[t].buttons[key]), kStep, tables[t], &held);
            if (held.down[key]) {
                printf("  FAIL: table %d action %d reads held with its buttons up\n", t, key);
                failures++;
            }
            // And with nothing held at all.
            Input none;
            none.down[key] = true;   // a stale latch must be cleared
            input3dsApply(buttons(0), kStep, tables[t], &none);
            if (none.down[key]) {
                printf("  FAIL: table %d action %d survives an empty mask\n", t, key);
                failures++;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 6. THE RUN CONTROLS (owner 2026-11-27; default flipped to ON by the
// owner 2026-11-29: auto-run is the resting state).
// ---------------------------------------------------------------------------

// One played frame through the mapping and the run: the game's Input.
Input runFrame(uint32_t held, RunState* run, bool playing = true,
               const ControlBindings& b = defaultControlBindings()) {
    Input input;
    input3dsApply(buttons(held), kStep, b, &input);
    input3dsRun(held, b, playing, run, &input);
    return input;
}

// The toggle: a PRESS flips it, holding does not flip it again, and ZL and
// SELECT are the same toggle.
void testTheRunToggle() {
    RunState run;
    expect("the run starts on: Kurt runs (auto-run default)", runFrame(0, &run).down[kKeyTurbo] ? 1 : 0, 1);
    expect("ZL pressed: run off", runFrame(kHidZL, &run).down[kKeyTurbo] ? 1 : 0, 0);
    expect("ZL still held: still off, not flipped back",
           runFrame(kHidZL, &run).down[kKeyTurbo] ? 1 : 0, 0);
    expect("ZL released: the toggle stays off", runFrame(0, &run).down[kKeyTurbo] ? 1 : 0, 0);
    expect("SELECT pressed: run on (the Old 3DS's toggle)",
           runFrame(kHidSelect, &run).down[kKeyTurbo] ? 1 : 0, 1);
    expect("released: stays on", runFrame(0, &run).down[kKeyTurbo] ? 1 : 0, 1);
    expect("SELECT again: off", runFrame(kHidSelect, &run).down[kKeyTurbo] ? 1 : 0, 0);
    // ZL pressed while SELECT is still held is a new press of the toggle.
    expect("ZL joins a held SELECT: a press, on",
           runFrame(kHidSelect | kHidZL, &run).down[kKeyTurbo] ? 1 : 0, 1);
    runFrame(0, &run);

    // Not playing (the menu, the strike): a press flips nothing, and the button
    // still held when play resumes is not a new press.
    RunState paused;
    runFrame(kHidSelect, &paused, false);
    expect("a press in the menu does not flip the run", paused.on ? 1 : 0, 1);
    runFrame(kHidSelect, &paused, true);
    expect("and the same press held into play is no new press", paused.on ? 1 : 0, 1);
    runFrame(0, &paused, true);
    runFrame(kHidSelect, &paused, true);
    expect("a fresh press in play flips it", paused.on ? 1 : 0, 0);
}

// ZR held inverts the toggle, both ways; released, the toggle again.
void testTheRunButton() {
    RunState run;   // the toggle starts ON (auto-run default)
    expect("toggle on, ZR held: Kurt jogs", runFrame(kHidZR, &run).down[kKeyTurbo] ? 1 : 0, 0);
    expect("toggle on, ZR released: he runs", runFrame(0, &run).down[kKeyTurbo] ? 1 : 0, 1);
    runFrame(kHidZL, &run);   // toggle off
    runFrame(0, &run);
    expect("toggle off, nothing held: he jogs", runFrame(0, &run).down[kKeyTurbo] ? 1 : 0, 0);
    expect("toggle off, ZR held: he runs", runFrame(kHidZR, &run).down[kKeyTurbo] ? 1 : 0, 1);
    expect("toggle off, ZR released: he jogs again", runFrame(0, &run).down[kKeyTurbo] ? 1 : 0, 0);
    expect("ZR never flips the toggle", run.on ? 1 : 0, 0);
    // ZR is not fire any more: fire stays on R.
    expect("ZR does not fire", runFrame(kHidZR, &run).down[kKeyFire] ? 1 : 0, 0);
    expect("R fires", runFrame(kHidR, &run).down[kKeyFire] ? 1 : 0, 1);
    // A file that binds turbo's own hold: held, it runs whatever the toggle says.
    ControlBindings b = defaultControlBindings();
    b.buttons[kKeyTurbo] = kHidL;
    RunState plain;
    plain.on = false;   // isolate the button from the (default-on) toggle
    expect("turbo's own button holds the run", runFrame(kHidL, &plain, true, b).down[kKeyTurbo]
                                                   ? 1 : 0, 1);
}

HidFrame withStick(int32_t x, int32_t y, bool swap = false) {
    HidFrame frame;
    frame.hasCStick = true;
    frame.stickX = x;
    frame.stickY = y;
    frame.swapSticks = swap;
    return frame;
}

int walkBits(const Input& input) {
    return (input.down[kKeyForward] ? 1 : 0) | (input.down[kKeyBack] ? 2 : 0) |
           (input.down[kKeyStrafeLeft] ? 4 : 0) | (input.down[kKeyStrafeRight] ? 8 : 0);
}

// The C-Stick walks (New 3DS, not swapped): four directions, the diagonals, the
// dead zone, and no look.
void testTheCStickWalk() {
    const int F = 1, B = 2, L = 4, R = 8;
    expect("C-Stick up walks forward", walkBits(applied(withStick(0, 155), kStep)), F);
    expect("down walks back", walkBits(applied(withStick(0, -155), kStep)), B);
    expect("left strafes left", walkBits(applied(withStick(-155, 0), kStep)), L);
    expect("right strafes right", walkBits(applied(withStick(155, 0), kStep)), R);
    expect("up-right is both", walkBits(applied(withStick(110, 110), kStep)), F | R);
    expect("down-left is both", walkBits(applied(withStick(-110, -110), kStep)), B | L);
    // 0.25 of the reach is 38.75: 38 is inside the dead zone, 39 outside.
    expect("38 of 155 is inside the walk's dead zone",
           walkBits(applied(withStick(0, 38), kStep)), 0);
    expect("39 is outside it", walkBits(applied(withStick(0, 39), kStep)), F);
    expect("a resting stick (a few counts off zero) walks nowhere",
           walkBits(applied(withStick(-6, 9), kStep)), 0);
    // The sectors: 50 off the axis at full tilt is under sin(22.5 deg) of the
    // length (0.31), so up stays up; 70 is over it (0.41) and adds the strafe.
    expect("up a little to the right is still up", walkBits(applied(withStick(50, 150), kStep)),
           F);
    expect("further to the right adds the strafe", walkBits(applied(withStick(70, 140), kStep)),
           F | R);
    const Input walking = applied(withStick(155, 155), kStep);
    expectBits("the walking stick does not look", walking.mouseX, 0);
    expectBits("or pitch", walking.mouseY, 0);
    // The circle pad still looks while the C-Stick walks.
    HidFrame both = withStick(0, 155);
    both.padX = 155;
    const Input lookAndWalk = applied(both, kStep);
    expect("the C-Stick walks while", walkBits(lookAndWalk), F);
    expectBits("the circle pad looks, exactly as alone", lookAndWalk.mouseX, 0x41A00000);
    // The buttons keep walking, and the stick never releases them.
    HidFrame pressed = withStick(0, -155);
    pressed.held = kHidX;
    expect("X and the stick's back are both held",
           walkBits(applied(pressed, kStep)), F | B);
    // Without a C-Stick (an Old 3DS), stick values are never read.
    HidFrame old = withStick(0, 155);
    old.hasCStick = false;
    expect("no C-Stick: its values walk nowhere", walkBits(applied(old, kStep)), 0);
}

// SWAP STICKS: the circle pad walks, the C-Stick looks with the pad's own curve;
// off, the defaults; and ignored without a C-Stick.
void testSwapSticks() {
    HidFrame swapped = withStick(155, 0, true);
    swapped.padY = 155;   // the circle pad pushed up
    const Input s = applied(swapped, kStep);
    expect("swapped: the circle pad walks", walkBits(s), 1);
    expectBits("swapped: the C-Stick looks, at the pad's rate", s.mouseX, 0x41A00000);
    expectBits("and the pad pushed up does not pitch", s.mouseY, 0);

    HidFrame unswapped = swapped;
    unswapped.swapSticks = false;
    const Input u = applied(unswapped, kStep);
    expect("not swapped: the C-Stick right strafes", walkBits(u), 8);
    expectBits("and the pad up pitches", u.mouseY, 0xC1555555);
    expectBits("and nothing turns", u.mouseX, 0);

    // The swap without a C-Stick is ignored: the pad keeps looking, nothing walks.
    HidFrame noStick = swapped;
    noStick.hasCStick = false;
    noStick.padX = 155;
    noStick.padY = 0;
    const Input n = applied(noStick, kStep);
    expectBits("no C-Stick: the pad still looks, swap or not", n.mouseX, 0x41A00000);
    expect("and does not walk", walkBits(n), 0);

    // The swapped look is the pad's look, bit for bit, at every tilt tested.
    const int32_t tilts[] = {24, 39, 100, 155, 200};
    for (int32_t t : tilts) {
        Input viaStick = applied(withStick(t, -t / 2, true), 0.1f);
        Input viaPad = applied(stick(t, -t / 2), 0.1f);
        if (bitsOf(viaStick.mouseX) != bitsOf(viaPad.mouseX) ||
            bitsOf(viaStick.mouseY) != bitsOf(viaPad.mouseY)) {
            printf("  FAIL: the swapped C-Stick look at %d differs from the pad's\n", (int)t);
            failures++;
        }
    }
}

// THE MIGRATION of a controls.ini written before the run controls.
void testTheMigration() {
    // The owner's file as the boot log printed it (2026-11-27), one key a line,
    // no version line: version 1.
    const char owners[] =
        "# MDK 3DS controls.\n"
        "forward=X\nback=B\nstrafe_left=Y\nstrafe_right=A\njump=L\nfire=R+ZR\n"
        "item_previous=DLEFT\nitem_next=DRIGHT\nsniper=DUP\nzoom_in=none\nzoom_out=none\n"
        "use_item=DDOWN\nturbo=ZL\ndown=none\n";
    ControlBindings b = defaultControlBindings();
    ControlsReport report;
    parseControls(owners, sizeof(owners) - 1, &b, &report);
    expect("the owner's file is version 1", report.version, 1);
    std::string changes;
    std::string conflicts;
    const int32_t changed = migrateControls(report.version, &b, &changes, &conflicts);
    expect("four old defaults replaced", changed, 4);
    expectText("and named", changes,
               "fire R+ZR->R turbo ZL->none zoom_in none->X zoom_out none->B");
    expectText("and nothing left sharing the run's buttons", conflicts, "");
    const ControlBindings d = defaultControlBindings();
    for (int key = 0; key < kControlCount; key++) {
        if (b.buttons[key] != d.buttons[key]) {
            printf("  FAIL: the migrated owner's file differs from the defaults at %d\n", key);
            failures++;
        }
    }
    // Written back as version 2 and read again: nothing more to migrate.
    const std::string text = writeControls(b);
    ControlBindings again = defaultControlBindings();
    ControlsReport againReport;
    parseControls(text.data(), text.size(), &again, &againReport);
    expect("rewritten: version 2", againReport.version, 2);
    expect("and a second migration changes nothing",
           migrateControls(againReport.version, &again, nullptr, nullptr), 0);

    // A version-1 file the owner CUSTOMISED: nothing of theirs is dropped.
    const char custom[] =
        "fire=R+A\nturbo=L\nzoom_in=DUP\nzoom_out=none\njump=ZR\n";
    ControlBindings c = defaultControlBindings();
    ControlsReport customReport;
    parseControls(custom, sizeof(custom) - 1, &c, &customReport);
    const int32_t customChanged = migrateControls(customReport.version, &c, &changes, &conflicts);
    expect("a customised fire stays", c.buttons[kKeyFire], kHidR | kHidA);
    expect("a customised turbo stays", c.buttons[kKeyTurbo], kHidL);
    expect("a customised zoom_in stays", c.buttons[kKeyZoomIn], kHidDUp);
    expect("an unbound zoom_out was the old default: B", c.buttons[kKeyZoomOut], kHidB);
    expect("a jump on ZR stays", c.buttons[kKeyJump], kHidZR);
    expect("one change", customChanged, 1);
    expectText("named", changes, "zoom_out none->B");
    expectText("and the shared ZR is reported, not removed", conflicts,
               "jump=ZR shares ZR with run_hold");

    // A version-2 file is the owner's as written: fire=R+ZR there is a choice.
    const char current[] = "version=2\nfire=R+ZR\nturbo=ZL\n";
    ControlBindings v2 = defaultControlBindings();
    ControlsReport v2Report;
    parseControls(current, sizeof(current) - 1, &v2, &v2Report);
    expect("version 2 read", v2Report.version, 2);
    expect("version 2 migrates nothing", migrateControls(v2Report.version, &v2, &changes,
                                                         &conflicts), 0);
    expect("fire=R+ZR kept", v2.buttons[kKeyFire], kHidR | kHidZR);
    expectText("and both shares named", conflicts,
               "turbo=ZL shares ZL with run_toggle, fire=R+ZR shares ZR with run_hold");

    // A version line that is not a number is a bad line, and the file version 1.
    const char badVersion[] = "version=two\n";
    ControlBindings bv = defaultControlBindings();
    ControlsReport bvReport;
    parseControls(badVersion, sizeof(badVersion) - 1, &bv, &bvReport);
    expect("a bad version line is bad", bvReport.bad, 1);
    expect("and the file stays version 1", bvReport.version, 1);
    // The run's two actions read like any other.
    const char runs[] = "version=2\nrun_toggle=SELECT\nrun_hold=none\n";
    ControlBindings r = defaultControlBindings();
    parseControls(runs, sizeof(runs) - 1, &r, nullptr);
    expect("run_toggle read", r.buttons[kControlRunToggle], kHidSelect);
    expect("run_hold unbound", r.buttons[kControlRunHold], 0);
}

} // namespace

namespace mdk {
namespace test {

// ON THE SNOWBOARD the circle pad is the board's (owner, 2026-12-02;
// HidFrame::boardSteers): it neither looks nor walks, it still fills
// stickX/stickY (which the board reads), and the C-Stick keeps its job.
void testTheBoardOwnsTheCirclePad() {
    // Old 3DS (no C-Stick): the pad would look; on the board it does not.
    HidFrame pad = stick(155, 0);
    const Input looking = applied(pad, kStep);
    expect("off the board, the circle pad looks", looking.mouseX != 0.0f ? 1 : 0, 1);
    pad.boardSteers = true;
    const Input board = applied(pad, kStep);
    expect("on the board, the circle pad does not look (x)", board.mouseX != 0.0f ? 1 : 0, 0);
    expect("on the board, the circle pad does not look (y)", board.mouseY != 0.0f ? 1 : 0, 0);
    expect("on the board, the circle pad still reaches stickX", board.stickX > 0.9f ? 1 : 0, 1);
    expect("on the board, the circle pad walks nowhere", walkBits(board), 0);
    // New 3DS, swapped: the pad would walk; on the board it does not, and the
    // C-Stick still looks.
    HidFrame swapped = withStick(155, 0, true);
    swapped.padX = 0;
    swapped.padY = 155;
    expect("swapped, off the board, the circle pad walks", walkBits(applied(swapped, kStep)), 1);
    swapped.boardSteers = true;
    const Input swappedBoard = applied(swapped, kStep);
    expect("swapped, on the board, the circle pad walks nowhere", walkBits(swappedBoard), 0);
    expect("swapped, on the board, the circle pad reaches stickY",
           swappedBoard.stickY > 0.9f ? 1 : 0, 1);
    expect("swapped, on the board, the C-Stick still looks", swappedBoard.mouseX != 0.0f ? 1 : 0, 1);
    // New 3DS, not swapped: the C-Stick still walks on the board (the board reads
    // the keys), the circle pad neither looks nor walks.
    HidFrame plain = withStick(0, 155);
    plain.padX = 155;
    plain.boardSteers = true;
    const Input plainBoard = applied(plain, kStep);
    expect("not swapped, on the board, the C-Stick still walks", walkBits(plainBoard), 1);
    expect("not swapped, on the board, the circle pad does not look",
           plainBoard.mouseX != 0.0f ? 1 : 0, 0);
}

int runInput3dsTests() {
    failures = 0;
    testDigitalMap();
    testTheDefaults();
    testTheScopeButtons();
    testTheRoundTrip();
    testBadAndUnknownLines();
    testTheBindingsThroughTheMapping();
    testLookBits();
    testLookProperties();
    testTheMouseIsDrainedByTheGame();
    testTheRunToggle();
    testTheRunButton();
    testTheCStickWalk();
    testSwapSticks();
    testTheBoardOwnsTheCirclePad();
    testTheMigration();
    return failures;
}

} // namespace test
} // namespace mdk
