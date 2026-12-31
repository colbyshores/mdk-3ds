#pragma once

// ============================================================================
// camera_builder.h — building the game's camera.
//
// THE MATRIX CONVENTION IS THE ENGINE'S, and it is the C# ORACLE'S
// (System.Numerics.Matrix4x4.CreateLookAt / CreatePerspectiveFieldOfView):
//
//   * ROW-MAJOR, with a ROW-VECTOR convention: the point is a row and the
//     transform is `p_clip = p_world * M`.
//   * RIGHT-HANDED: the camera looks down -Z in view space, and the depth
//     runs 0 (near) to 1 (far) with clip.w = -z_view.
//
// The 3DS's vertex shader is column-vector, and its depth range is [-1, 0],
// so the 3DS backend TRANSPOSES and REMAPS. That is the backend's job
// (SPEC.md 7.2); the engine's matrices are the engine's.
//
// MDK's COORDINATES ARE Z-UP, and the level's angles are in DEGREES with 90
// facing +Y. So "up" is +Z and the level's angle is a heading in the XY
// plane.
// ============================================================================

#include "render/render_types.h"

namespace mdk {

// A camera looking from `eye` towards `target`.
//
// `fovDegrees` is the vertical field of view. `aspect` is the width over
// the height. Returns false when the direction is degenerate.
bool buildLookAtCamera(Camera* camera, const Vec3& eye, const Vec3& target, const Vec3& up,
                       float fovDegrees, float aspect, float nearPlane, float farPlane);

// The view frustum as six planes (a,b,c,d per plane, a point inside has
// a*x + b*y + c*z + d >= 0 on all six), extracted from a Camera's
// view-projection in the engine's row-vector convention -- the same
// Gribb-Hartmann read the 3DS backend does per eye, so a game-side cull
// and the backend's per-eye cull agree about the volume.
struct Frustum {
    float planes[6][4] = {{0}};
};

bool buildFrustum(const Camera& camera, Frustum* out);

// Whether a world sphere is wholly outside the frustum: true only when
// it is on the outside of some plane by more than its radius, so an
// inside or intersecting sphere is never outside. A caller covering
// both stereo eyes inflates the radius by half the eye separation
// (the eyes are this frustum translated along the camera's right axis
// by at most that much, eyePlan's clamped symmetric split).
bool frustumSphereOutside(const Frustum& frustum, const Vec3& center, float radius);

// THE STEREO PAIR'S CULL VOLUME, for the 3DS's converged eyes (the backend's
// pica::eyeViewProjection with a convergence distance). Each eye is this
// camera moved `halfSeparation` along its right axis AND its picture slid
// sideways by up to
//
//     shift = halfSeparation * |P00| / convergence      (NDC x)
//
// (pica::stereoScreenShift at full slider), so beyond the convergence distance
// an eye sees past the centre frustum's side planes by a strip that widens with
// depth -- a constant sphere margin cannot cover it. This is buildFrustum with
// the horizontal bounds widened from |x_ndc| <= 1 to |x_ndc| <= 1 + shift (the
// projection's x column scaled by 1 / (1 + shift)); the caller still inflates
// each sphere by `halfSeparation` for the eyes' translation. With
// `halfSeparation` or `convergence` not positive it is buildFrustum exactly.
bool buildStereoFrustum(const Camera& camera, float halfSeparation, float convergence,
                        Frustum* out);

// THE SEPARATION FOR A MAGNIFIED VIEW (the sniper scope). Both the eyes'
// translation parallax and the convergence shift scale with the projection's
// x scale, so at the scope's zoom (up to ~250x a far locked target) a pair
// spaced for the follow camera would split the picture by hundreds of pixels.
// The separation is divided by the view's magnification over `reference` (the
// follow camera: |view P00| / |reference P00|, never below 1), which keeps the
// on-screen disparity of every depth the same as the unmagnified view gives
// it: the scope's far scene sits behind the panel at the follow camera's
// background depth instead of tearing apart.
float stereoSeparationForView(float separation, const Camera& view, const Camera& reference);

// THE 3D STYLE (EnhancedToggles::stereoStyle, issue #2): DEEP (1, the default)
// moves the screen's glass twice as far back AND pushes the eyes out to 1.28x
// the set separation, so Kurt and the things beside him stand IN FRONT of the
// panel; CLASSIC (0) keeps the pause menu's 3D DEPTH / 3D SCREEN DISTANCE
// values exact, bit for bit. FAR (a convergence of 0, the parallel pair) stays
// FAR: the style scales the pair, it does not invent a convergence. Anything
// but 1 reads as CLASSIC.
//
// WHY THE EYE FACTOR IS 1.28 AND NOT n2o's 0.64. n2o's DEEP_PARALLAX scales the
// WHOLE convergence-doubled shift (n2o-remastered, n2o_core/src/game/view.c:
// DEEP_GLASS 2.0f, DEEP_PARALLAX 0.64f) -- it is a fraction of a shift measured
// AT THE GLASS, and the glass has just moved twice as far back. MDK's separation
// is the PHYSICAL eye base, one step earlier in that chain, so the factor the
// base carries is the product: 0.64 * 2 = 1.28. Taking n2o's 0.64 on the base
// directly halves the intended depth amplitude -- less pop than CLASSIC near the
// panel, which is the opposite of what Deep is for.
//
// The two ends of the depth range, with a depth z's disparity proportional to
// separation * (1/z - 1/convergence):
//
//   very near (z -> 0) pops 1.28x what CLASSIC gives, and MORE as z nears
//   CLASSIC's glass, where CLASSIC's own pop falls to nothing: at the default
//   distance of 10, Kurt (z about 8) pops 0.096 against 0.025, 3.84x;
//   the far point (z -> infinity) is separation / convergence, so it falls to
//   1.28 / 2 = 0.64 of CLASSIC -- the deep background is SHALLOWER.
//
// That is n2o's Deep read on MDK's pair: the panel recedes, what is in front of
// it comes further out, and the far scene compresses.
const float kDeepGlass = 2.0f;     // DEEP_GLASS: the glass, twice as far back
const float kDeepParallax = 0.64f; // DEEP_PARALLAX: n2o's shift scale, on the DOUBLED shift

inline float stereoStyleSeparation(float separation, int32_t style) {
    // 0.64 * 2 = 1.28 on the eye base: see the derivation above.
    return style == 1 ? separation * (kDeepParallax * kDeepGlass) : separation;
}

inline float stereoStyleConvergence(float convergence, int32_t style) {
    return style == 1 ? convergence * kDeepGlass : convergence;
}

// THE PROJECTED PIXEL SIZE: how many screen pixels `worldSize` world units
// cover at view depth `zNear` on a `width` x `height` picture,
//
//     px = worldSize * max(P00 * width / 2, P11 * height / 2) / zNear
//
// (P00, P11 the projection's x and y scales, so the sniper scope's zoom is
// in them). The larger axis is taken, so the answer never undersells a
// thin object. A `zNear` at or in front of the near plane -- the size
// reaching the camera -- answers the largest float: never "small". Callers
// that want a sphere's FULL diameter pass 2 * radius and its nearest
// depth (sphereNearDepth). A draw-side measure only: nothing that moves
// gameplay may read it.
float projectedPixelSize(const Camera& camera, float worldSize, float zNear, int32_t width,
                         int32_t height);

// A world sphere's nearest view depth: its centre's depth along the view
// (the view matrix's -z) less its radius. Negative behind the camera.
float sphereNearDepth(const Camera& camera, const Vec3& center, float radius);

// A camera at `eye` looking along a heading in the XY plane.
//
// `headingDegrees` is the level's angle convention: 90 faces +Y, and 0
// faces +X. `pitchDegrees` tilts the view up (positive) or down.
bool buildHeadingCamera(Camera* camera, const Vec3& eye, float headingDegrees, float pitchDegrees,
                        float fovDegrees, float aspect, float nearPlane, float farPlane);

} // namespace mdk
