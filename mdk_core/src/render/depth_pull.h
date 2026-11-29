#pragma once

// ============================================================================
// depth_pull.h — the oracle's depth pull for coplanar arena surfaces.
//
// A poster drawn over a wall is on the wall's plane. With a depth buffer the
// two would fight for the same depth, so the C# oracle assigns the poster a
// depth layer (src/Mdk.Game/Level/Layers.cs) and pulls it towards the eye by
// a small fraction of its distance (src/Mdk.Engine/Render/DepthPull.cs).
//
// This is the shared half of that transform. The renderer applies it between
// the surface's world transform and the view, exactly as the oracle does:
//
//     world * depth_pull * view * projection
//
// The pull keeps the surface in the same place on screen while making it
// nearer in depth. Lines get a slightly larger share so their edge stays
// visible over the surface it outlines.
//
// THE RULE FOR COPLANAR DRAWS (docs/TODO.md item 4; written once, here):
// two surfaces in the same place are separated by this pull and nothing else.
// The one meant to be on top carries a depth layer (>= 1) and is drawn nearer
// by layer/256 of its distance from the eye (lines 1/128 more): Vulkan by the
// oracle's scale about the eye, the PICA by the equivalent constant added to
// clip z (pica::depthPullOffset), which keeps shared edges closed. A LAYER's
// pull changes only the depth the CAMERA sees: the world position used for
// lighting, haze, point lights and the sun shadow (cast and received) stays
// unpulled, as the oracle's EnhancedVertexUniforms{transform, command.World}
// and DrawDepth. No draw wins over a surface it lies on by draw order, a
// world-space nudge or a polygon-offset / depth-map bias; a draw that cannot
// carry a layer does not depth-test against that surface (Overlay/OnTop, or
// D8's stencil marks). The standing exceptions, which move the drawn geometry
// itself (so it is lit and shadowed where it is drawn):
//   - KurtSprite::boardPull: the ridden board's world scaled about the eye to
//     98% of its floor's depth (a share of distance; scale at least 0.1);
//   - Kurt's feet rows (0.5 units and below) 2 units nearer, at most halfway
//     to the eye (docs/DIVERGENCES.md D8; a fixed distance, Kurt is near);
//   - the 3DS glow halo moved half its sprite towards the camera so its
//     centre is not cut by the surface it sits on (additive, no depth write; a
//     fixed distance: far away the halo is a few pixels and a lost centre
//     does not show);
//   - the orthographic sun map's own normal offset and bias (acne, not a tie).
// Known gaps (measured nowhere yet): a script object's face flush with an
// arena face has no layer; the end-of-level torn pieces lose their layer for
// their first ticks.
// ============================================================================

#include <stdint.h>

#include "render/render_types.h"

namespace mdk {

// Builds the row-major, row-vector world transform that scales a surface
// towards `eye`. `layer` is the arena triangle's depth layer.
//
// The result is the identity for an ordinary triangle on layer zero.
void buildDepthPullMatrix(const Vec3& eye, Primitive primitive, int32_t layer, float out[16]);

// The share of its distance to the eye a surface is pulled by: layer / 256,
// and 1/128 more for lines. 0 for an ordinary triangle on layer zero. The
// matrix above scales by 1 - share.
float depthPullShare(Primitive primitive, int32_t layer);

} // namespace mdk
