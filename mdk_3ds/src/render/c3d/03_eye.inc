// 03_eye.inc -- one eye's state: installEye, and the edge smoothing.
// Part of renderer_c3d.cpp's single translation unit (see its header).
// No include guards, no includes of its own; the order is load-bearing.

static void installEye(RendererC3D* r, C3D_RenderTarget* target, float offset) {
    // A wide frame has no right target; if state ever desyncs and asks for a
    // right pass, draw it on the left rather than dereferencing null.
    if (!target) {
        target = r->targetLeft;
    }
    // The last eye may have ended in the shadowed lit draw's layout (units 1-2,
    // stages 1-3): put back before this eye's own stages are installed.
    leaveShadowLitStages(r);
    // THE BORROWED DEPTH (edge smoothing, buildEyeTargets): at scale 2 the right
    // eye draws against the left eye's depth buffer, which still holds the left
    // eye's scene. The split submits the left eye's commands to the GX queue
    // first, so the fill that follows runs after them and before the right eye's
    // (a clear queued without the split would run before EITHER eye's draws: the
    // frame's commands go to the GPU at C3D_FrameEnd). Measured in Mandarine at
    // slider 60: without these two calls the right eye lost 43% of its pixels.
    if (target == r->targetRight && r->targetsShareDepth) {
        frameSplit(r);
        C3D_FrameBufClear(&target->frameBuf, C3D_CLEAR_DEPTH, 0, mdk::pica::kDepthClearValue);
    }
    C3D_FrameDrawOn(target);
    r->eyeTarget = target;

    // The MVP for this eye: the view-projection with both PICA conversions
    // baked in. It is KEPT on the renderer, because a draw that carries a
    // world matrix composes it against this matrix instead of rebuilding the
    // whole chain per draw.
    mdk::pica::eyeViewProjection(r->view, r->projection, offset, r->eyes.convergence,
                                 r->eyeVp);
    // THE PER-EYE FRUSTUM for drawRecorded's cull: the same eye matrix BEFORE
    // the PICA conversions (the conversions are right-multiplications by fixed
    // matrices, so the volume is the same and the engine's clip convention
    // gives the planes directly). One extraction per eye per frame; the queue
    // replay that follows tests each opted-in draw against it.
    {
        float vpEngine[16];
        mdk::pica::eyeViewProjectionEngine(r->view, r->projection, offset, r->eyes.convergence,
                                           vpEngine);
        mdk::pica::frustumPlanes(vpEngine, r->frustum);
        r->frustumValid = true;
    }
    // THE STRIDED READ -- see mdk::pica::registers: register i must hold
    // COLUMN i of the row-major matrix, or a rotation comes out inverted.
    //
    // ALL UNIFORM REGISTERS MUST BE WRITTEN EVERY FRAME. An unwritten
    // uniform holds the previous frame's value or garbage. The shader
    // reads registers 0-3 (the mvp), so exactly those are written. A frame
    // whose draws all carry an identity world is placed by this one write
    // and nothing more; drawRecorded adds one per draw that does not.
    C3D_Mtx gpuMtx;
    mdk::pica::registers(r->eyeVp, gpuMtx.m);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, r->mvpLocation, &gpuMtx);
    r->matrixIsFrame = true;

    // THE UNIFORM THAT EVERY DRAW WITHOUT A TINT LEAVES AT WHITE, written once
    // per eye for the same reason the matrix is: an unwritten uniform holds the
    // previous frame's value, and the last thing that wrote this one was the last
    // canvas quad of the last frame -- a half-transparent red, which would tint
    // the whole scene if it survived into this one. `tintIsWhite` records it so
    // the scene's draws do not re-write it and the first canvas draw does.
    C3D_FVUnifSet(GPU_VERTEX_SHADER, r->tintLocation, 1.0f, 1.0f, 1.0f, 1.0f);
    r->tintIsWhite = true;

    bindProgram(r, &r->program);
    // THE DEDUPE'S EYE BOUNDARY (above: THE DEDUPE). Every vertex uniform is sent
    // again from citro3d's array -- P2's "every uniform written every frame", and
    // what makes the array the registers' value for this eye's compares (the
    // caster pass before the eyes ran its own program and constants). The
    // texture shadow is forgotten, so the eye's first bind is a real one and
    // clears the texture cache (the shadow map was rendered since the last eye).
    if (r->vshUniformVecs > 0) {
        C3D_FVUnifWritePtr(GPU_VERTEX_SHADER, 0, r->vshUniformVecs);
    }
    forgetTextureBinds(r);

    // EVERY GPU STATE, EVERY FRAME. Uninitialised registers give
    // invisible geometry, not an error.
    C3D_AttrInfo* attrInfo = C3D_GetAttrInfo();
    AttrInfo_Init(attrInfo);
    // THE ATTRIBUTES MUST MATCH THE VERTEX LAYOUT EXACTLY. The mesh's
    // vertex is FIVE floats -- the position and the texture coordinate
    // -- and the attribute loaders say so here. Declaring a third
    // loader (a colour) that the vertex does not have makes the
    // attribute unit read past the end of every vertex, and the
    // geometry vanishes with no error at all.
    AttrInfo_AddLoader(attrInfo, 0, GPU_FLOAT, 3);   // position
    AttrInfo_AddLoader(attrInfo, 1, GPU_FLOAT, 2);   // texcoord

    // The combiner. The original look is an unlit, untextured surface for
    // now; the textured path replaces this when the palette expansion
    // lands.
    C3D_TexEnv* env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
    C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    // The context's own stage 0 and buffer table, for the dedupe's compares. The
    // GetBufInfo marks the table dirty too: it is sent once per eye whatever the
    // draws then skip (P2).
    r->liveTexEnv = env;
    r->liveBufInfo = C3D_GetBufInfo();

    // THE DEPTH TEST IS ON, with the oracle's LESS_OR_EQUAL and a write
    // mask, for the frame's default pass. The ORIGINAL look still draws
    // back to front — the queue's pass order is the oracle's and the
    // painter's order still holds — but the C# does not rely on that: it
    // builds every mesh pipeline with `compare_op = LESS_OR_EQUAL`, depth
    // test enabled and depth write enabled except on the blended and exempt
    // passes (Renderer.cs:603-607). Without a test, an arena batch that the
    // queue order happens to place late can paint over something nearer,
    // and the depth pull (`render/depth_pull.cpp`, the oracle's DepthPull
    // for a poster over its wall) has nothing to bias against.
    //
    // The map this pairs with, and the evidence for the pairing, are in
    // pica_matrix.h next to the constants; the ordering they imply is pinned
    // by `PASS PicaMatrix` because no picture on this host can show it.
    installDepthState(r, mdk::pica::depthStateForPass(mdk::Pass::Solid));
    // The stencil off (installStencil): written every eye, as the depth state is.
    r->stencilMode = -1;
    installStencil(r, kStencilOff);

    // THE ALPHA TEST IS THE ORACLE'S DISCARD, and it is frame state: the
    // palette shader discards index 0 on every surface it draws, so the test is
    // installed once per eye and no draw is allowed to turn it off. The
    // reference is `pica::kAlphaTestReference` and the function is GPU_GREATER,
    // so the predicate the hardware applies is the one `pica::alphaTestPasses`
    // states and the host suite pins.
    //
    // citro3d's initialiser leaves this DISABLED
    // (`C3D_AlphaTest(false, GPU_ALWAYS, 0)`, measured from the same object
    // file as the blend call above), so before this line the port had no
    // discard at all: index-0 texels were made invisible by blending with alpha
    // 0 and went on writing depth, hiding the world behind every transparent
    // texel of every arena texture.
    //
    // THREE CORNERS ARE NOT THE ORACLE'S, and they are recorded rather than
    // hidden. (1) The discard is `palette.hlsl`'s and it sits inside its
    // TEXTURED branch, so a FLAT colour of alpha 0 on an unblended pass is
    // painted by the oracle and discarded here. No shipped material does that
    // -- the flat colours are glass (alpha from the DTI, on a blended pass) and
    // the mirrors (alpha 1) -- and the alternative is a per-draw test keyed on
    // "is this a palette texture", for a case the data does not contain.
    // (2) The oracle's OTHER fragment programs do not discard at all: both
    // `mirror.hlsl:36` and `sky.hlsl:63,67` return `float4(..., 1.0)` with no
    // `discard`, so a mirror or sky repaint of palette index 0 paints
    // palette[0].rgb in the oracle. Neither meets this test here: the sky dome
    // remaps its index-0 texels to an opaque colour (render/sky_dome.h), and
    // the mirrors' cubes are RGB565 with index 0 as palette[0]'s own colour
    // (pica::mirrorFaceTexelsRgb565), alpha 1 -- never cut (review-3 F5).
    // (3) `enhanced.hlsl:199-201`, the MODE_CANVAS and MODE_IMAGE branches,
    // return the texel's OWN alpha (`float4(..., texel.a) * colour`) with no
    // discard, so a canvas or image texel of alpha 0 is painted by the oracle
    // and discarded by this frame-wide test. RECORDED, NOT ESTABLISHED
    // (review-5 F5 -- the earlier version of this note claimed a divergence and
    // handed the canvas batch a work item, and neither holds). Every canvas call
    // site is `Pass.Overlay` in the oracle (`Renderer.cs:320,325,329`, and
    // `Renderer.Insets.cs:127` draws the whole canvas in that pass), and
    // Overlay is blended SRC_ALPHA / ONE_MINUS_SRC_ALPHA (`Renderer.cs:565,
    // 571-573`), where a fragment of alpha 0 leaves the target bit-for-bit as a
    // discard does; `Blend::Add` (SRC_ALPHA / ONE) adds zero, the same. And a
    // PARTIAL alpha is above the `> 0` reference, so it survives this test rather
    // than being cut -- the palette expansion's fractional EDGE_CLEAR coverage is
    // not at risk here. (Under Enhanced Mode FILTERING a SCENE draw's reference
    // is the half cover, 127, and a partial alpha below it IS cut, as the PC's
    // HALF_COVER cuts it; the canvas keeps the reference 0 because the PC's
    // canvas modes return before that discard -- pica::alphaTestReferenceFor.) The corner has TWO INDEPENDENT TRIGGERS and either one is
    // enough (review-6 F3 -- an earlier draft of this line made them one
    // conjunction, which is the narrower and wrong reading): an UNBLENDED pass
    // moves COLOUR, because a fragment with blend off replaces the target, so the
    // oracle paints palette[0].rgb exactly where this discard writes nothing, and
    // that is true with depth test and write both off; a DEPTH-WRITING pass moves
    // DEPTH, because the oracle records the fragment's depth and a discard records
    // none, so a later depth-tested draw can win or lose differently even when the
    // colour works out. Neither needs the other. Nothing satisfies either today:
    // Overlay is blended and exempt from depth test and write alike
    // (`Renderer.cs:606-607`).
    // The canvas batch (CONTINUATION item 5b) should re-read this when it picks the
    // canvas's pass, and must NOT spend itself scoping the alpha test per pass
    // before that choice is made (review-4 F9 for the claim, review-5 F5 for the
    // correction).
    // Under Enhanced Mode FILTERING a scene draw's cut is the PC's half cover
    // instead (pica::alphaTestReferenceFor; never the canvas's), so the reference
    // is per draw: installAlphaTest is the one writer, cached, and this is the
    // frame's default -- the first pass the queue draws.
    installAlphaTest(r, mdk::pica::alphaTestReferenceFor(r->toggles.enableFiltering,
                                                         mdk::Pass::Solid), true);

    // The frame's default blend state: the pass the queue starts with. Written
    // every eye so the register is never left to citro3d's initialiser, and
    // the cache is told what was written (the same discipline as the cull mode
    // below -- the cache must describe the context, not intend to).
    installBlendState(r, mdk::Pass::Solid, mdk::Blend::Alpha);

    // (B) THE CULL ENUM: kSolidCull (01_types.inc), measured in the emulator:
    // visible faces arrive CLOCKWISE, so back-face culling is
    // GPU_CULL_FRONT_CCW. The earlier GPU_CULL_BACK_CCW culled the FRONT faces
    // and hid the arena interior on every level. Still owed: a hardware look
    // (AGENTS.md P6).
    C3D_CullFace(kSolidCull);
    // The cache describes the state actually installed above. The mode
    // is GLOBAL to the context, so the first eye's install already
    // covers the second; re-installing it per eye is belt and braces,
    // not the mechanism.
    r->cullMode = kSolidCull;
    // THE HAZE: off, every eye, whatever the last frame left (P2: every GPU state
    // and every uniform set explicitly). The uniform at 0 keeps every vertex's
    // whole colour, and combiner stage 2 passes the previous stage through. A
    // draw that takes the haze switches both on through the hazeOn cache
    // (drawRecorded's setHaze).
    C3D_FVUnifSet(GPU_VERTEX_SHADER, r->hazeLocation, 0.0f, 0.0f, 0.0f, 0.0f);
    C3D_TexEnvInit(C3D_GetTexEnv(2));
    r->hazeOn = false;
    // Stages 3-5 and the combiner buffer belong to the glow pass alone, which
    // resets them after itself; written here too, every eye, because an
    // unwritten PICA register is frame state nobody set (AGENTS.md P2).
    for (int stage = 3; stage <= 5; stage++) {
        C3D_TexEnvInit(C3D_GetTexEnv(stage));
    }
    C3D_TexEnvBufUpdate(C3D_Both, 0);
    // THE LIGHT, likewise: the unlit program bound (above), combiner stage 1 a
    // passthrough, and the world matrix the identity (the VS writes a world
    // position for every draw; only the lit program reads it).
    C3D_TexEnvInit(C3D_GetTexEnv(1));
    r->lightStageOn = false;
    r->litBound = false;
    {
        static const float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        C3D_Mtx worldMtx;
        mdk::pica::registers(kIdentity, worldMtx.m);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, r->worldLocation, &worldMtx);
        r->worldIsIdentity = true;
    }
    C3D_DepthMap(mdk::pica::kDepthMapIsZBuffer, mdk::pica::kDepthMapScale,
                 mdk::pica::kDepthMapOffset);

    // The viewport is a HARDWARE CLIP RECTANGLE. A zero-area viewport
    // SILENTLY DROPS the draw -- the "invisible 3D trap". The full target
    // is the safe default; the insets set their own.
    // The TARGET's size, which is the panel's at scale 1 and twice it per axis
    // under edge smoothing (buildEyeTargets).
    C3D_SetViewport(0, 0, r->targetWidth, r->targetHeight);
    C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, r->targetWidth, r->targetHeight);
}

// The eye targets' scale follows enableEdgeSmoothing and edgeSmoothing2x2
// (buildEyeTargets). Called between frames only. A refused build steps down --
// 2x2 to 2x1 (half its VRAM), 2x1 to 1x1 -- and each refusal is latched until
// the setting that asked for it goes off (a full VRAM is one line, not a
// rebuild every frame); a 1x1 build that fails leaves no target to draw into,
// and the renderer stops (ready=false) rather than draw into a deleted one.
static void applyEdgeSmoothing(RendererC3D* r) {
    if (!r->toggles.enableEdgeSmoothing) {
        r->smoothingRefused = false;
    }
    if (!r->toggles.edgeSmoothing2x2) {
        r->smoothing2x2Refused = false;
    }
    // 2x1 by default, 2x2 when the config asks (edgeSmoothing2x2): measured on
    // the Old 3DS, 2x2 cost ~22 ms of an 80 ms stereo frame (2026-11-18), 2x1
    // ~12 (2026-11-19).
    const bool smooth = r->toggles.enableEdgeSmoothing && !r->smoothingRefused;
    const bool fine = smooth && r->toggles.edgeSmoothing2x2 && !r->smoothing2x2Refused;
    const int wantX = smooth ? 2 : 1;
    const int wantY = fine ? 2 : 1;
    if (wantX == r->targetScaleX && wantY == r->targetScaleY && r->targetLeft) {
        return;
    }
    releaseGlow(r);
    releaseShadowMap(r);
    releaseEyeTargets(r);
    if (buildEyeTargets(r, wantX, wantY)) {
        return;
    }
    if (fine) {
        r->smoothing2x2Refused = true;
        mdk::log3dsPrintf("smoothing: 2x2 REFUSED, trying 2x1");
        if (buildEyeTargets(r, 2, 1)) {
            return;
        }
    }
    if (smooth) {
        r->smoothingRefused = true;
        mdk::log3dsPrintf("smoothing: 2x1 REFUSED, back to 1x1");
        if (buildEyeTargets(r, 1, 1)) {
            return;
        }
    }
    mdk::log3dsPrintf("targets: no eye target could be built; the renderer stops");
    r->ready = false;
}

// ===========================================================================
// THE 800PX MODE (issue #1, render_types.h wideMode, owner 2026-12-29)
//
// With the option on and the physical 3D slider at its bottom, the top screen
// runs its 400x240 WIDE mode: one mono 240x800 target (buildWideTarget) shown
// as 800 columns of half-width pixels, instead of the narrow stereo pair. The
// slider wins over the option -- slider up is stereo, always -- and the Old 2DS
// has no wide mode at all, so the wish is gated by the frontend's CFGU check
// (render.h mdk_render_set_wide_available). pica::wideModeWanted folds the
// wish; this section acts on it.
//
// THE ORDER OF AN ENTRY IS LOAD-BEARING (vault
// 10-projects/turok/findings/800-column-top-screen-mode-and-mandarine.md,
// measured there on the devkitPro wide_mode_3d example):
//  * the wide target must EXIST before the mode is set -- a wide screen whose
//    target allocation failed shows nothing;
//  * the mode is read when a finished frame is swapped in, so it changes only
//    with the GPU queue drained (gxCmdQueueWait, the same wait the HD
//    originals' release uses, 03_toggles.inc) and only OUTSIDE a frame, like
//    the smoothing rebuild above;
//  * gfxSetWide and gfxSet3D write ONE mode variable (gfxTopMode): 3D comes
//    down on the way in and is NEVER touched again while wide -- gfxSet3D(false)
//    mid-wide switches wide back off. The sniper's scope in 2D writes that same
//    byte (level_3ds.cpp), so the renderer is told what the scope wants
//    (render.h mdk_render_set_scope_mono): an entry captures the byte it found
//    and puts back EXACTLY that on every failure path, and an exit restores the
//    scope's wish instead of forcing stereo over a raised rifle.
//
// THE SMOOTHING LADDER IS ONE LADDER (buildWideLadder): entry and rebuild ask
// for the same buffer and step down the same way, and a refusal belongs to the
// smoothing setting, not to the attempt -- an entry that cleared a refusal the
// rebuild had just latched asked VRAM for the same buffer twice.
//
// A failed entry latches (wideFailed) until the option is re-toggled
// (03_toggles.inc), and the wish must hold for kWideDebounceFrames consecutive
// frames before anything is rearranged: the slider's detent, a menu opened
// over a half-travel slider, or a console whose slider reads noisy must not
// realloc the VRAM every frame.
// ===========================================================================

static const int kWideDebounceFrames = 3;

// THE WIDE TARGET LADDER, and it is the ONE place that decides which wide buffer
// the frame gets: the entry (enterWide) and the smoothing rebuild
// (applyWideSmoothing) both come through here, so a refusal means the same thing
// and latches the same way in both -- which is what the two separate ladders
// this replaces did not do (an entry cleared the refusal a rebuild had just
// latched, and the next rebuild asked for the buffer VRAM had already refused).
//
// Smoothing on asks the 480x800 buffer (2x1 along the memory lines,
// buildWideTarget); a refusal latches `wideSmoothingRefused` and steps down to
// the 240x800 1x1 one, exactly as the narrow ladder steps 2x2 -> 2x1 -> 1x1
// (applyEdgeSmoothing). The latch belongs to the smoothing ASK, not to the
// attempt that failed: it clears when the setting that asked for 2x1 goes off,
// or when the wide option is re-toggled (03_toggles.inc) -- never merely because
// an entry failed.
//
// The caller has drained the queue and released what the wide buffer displaces
// already; this only builds. It returns the scale it managed (2 or 1), or 0 when
// even the 1x1 wide buffer was refused -- the caller's floor is then the narrow
// pair.
static int buildWideLadder(RendererC3D* r) {
    if (!r->toggles.enableEdgeSmoothing) {
        r->wideSmoothingRefused = false;  // the ask that refused is gone
    }
    if (!r->toggles.enableEdgeSmoothing || r->wideSmoothingRefused) {
        return buildWideTarget(r, 1) ? 1 : 0;
    }
    if (buildWideTarget(r, 2)) {
        return 2;
    }
    mdk::log3dsPrintf("800px: smoothing 2x1 REFUSED (vram free %u), stepping down to 1x1",
                      (unsigned)vramSpaceFree());
    r->wideSmoothingRefused = true;
    if (buildWideTarget(r, 1)) {
        return 1;
    }
    return 0;
}

// Leave wide: the wide buffer goes first (the pair does not fit beside it),
// then the mode, then applyDisplayTargets falls through to applyEdgeSmoothing,
// which builds the pair at the smoothing scale it wants. The queue is drained
// first for the deletes, exactly as on entry.
//
// It is also the way out of a wide frame that could not be kept (the smoothing
// rebuild that found no wide buffer at all, applyWideSmoothing), which is why
// the mode restore lives here and nowhere else.
static void exitWide(RendererC3D* r) {
    gxCmdQueueWait(nullptr, -1);
    r->gpuPending = false;
    releaseGlow(r);
    releaseShadowMap(r);
    releaseEyeTargets(r);
    gfxSetWide(false);
    // gfxSetWide(false) lands the panel in plain 2D, and 2D is what the NEXT
    // frame reads its slider through: 03_frame.inc plans one eye whenever
    // gfxIs3D() is false, so a byte left at 2D strands the frame mono after the
    // slider comes back up -- the wide wish went away with the option, and
    // nothing else raises the byte. So stereo comes back, with ONE exception:
    // the scope in 2D (EnhancedToggles::scopeMono, level_3ds.cpp) is the other
    // writer of this byte and it is asking for 2D right now. Restoring stereo
    // over a sniper's scope is the frame of doubled picture this used to draw
    // on its way out of wide; leaving the byte where the scope put it is what
    // the frontend asked for, and the level's own scope block restores stereo
    // when the scope drops. The slider is NOT consulted: with it down the panel
    // shows the left eye either way, and the byte is the only thing that turns
    // the slider back on.
    if (!r->scopeMonoActive) {
        gfxSet3D(true);
    }
    r->wideLive = false;
    // The narrow refusals belonged to the VRAM the wide buffer held; the pair
    // gets a fresh chance now that it is back.
    r->smoothingRefused = false;
    r->smoothing2x2Refused = false;
    mdk::log3dsPrintf("800px: wide mode OFF, narrow pair back (vram free %u)",
                      (unsigned)vramSpaceFree());
}

// Edge smoothing while wide: the wide buffer follows its toggle the way the
// pair follows it in narrow (buildWideLadder). Called between frames only.
static void applyWideSmoothing(RendererC3D* r) {
    if (!r->toggles.enableEdgeSmoothing) {
        r->wideSmoothingRefused = false;
    }
    const bool smooth = r->toggles.enableEdgeSmoothing && !r->wideSmoothingRefused;
    const int wantX = smooth ? 2 : 1;
    if (wantX == r->targetScaleX && r->targetLeft) {
        return;
    }
    releaseGlow(r);
    releaseShadowMap(r);
    releaseEyeTargets(r);
    if (buildWideLadder(r) > 0) {
        return;
    }
    // Nothing wide could replace what was released -- not the 2x1, not the 1x1.
    // The only floor left is the narrow pair, and the mode has to come back with
    // it. exitWide is the one way out: it puts the panel right for the mode the
    // frontend actually wants (not the stereo this used to force over a sniper's
    // scope) and forgets the narrow refusals the wide buffer displaced. Latch the
    // wide wish off -- the option stays on, the renderer will not try again until
    // it is re-toggled (03_toggles.inc).
    mdk::log3dsPrintf("800px: no wide target could be built; leaving wide");
    exitWide(r);
    r->wideFailed = true;
    applyEdgeSmoothing(r);
}

// Enter wide. The caller (applyDisplayTargets) has decided the wish is real
// and held its frames; this does the rearrangement or refuses it. On refusal
// it leaves NO target built and wideLive false: applyDisplayTargets then falls
// through to applyEdgeSmoothing, which builds the narrow pair (and stops the
// renderer if even 1x1 fails).
static void enterWide(RendererC3D* r) {
    // WHAT THE PANEL WAS DOING before this function touches it, and the whole
    // point of the variable: the scope in 2D may already have the barrier down
    // (level_3ds.cpp writes gfxSet3D for the sniper's mono), and an exit that
    // "puts stereo back" then does not restore anything -- it overwrites the
    // scope's wish with its opposite, and the scope stays wrong until the player
    // lowers and raises the rifle. Every failure path below puts back exactly
    // this byte, no more.
    const bool was3D = gfxIs3D();
    // The queue must be done before the mode changes (the mode takes at the
    // frame swap -- a change with work in flight shows the last narrow picture
    // as 800 columns) and before the deletes below wait on it anyway.
    // gxCmdQueueWait ignores its queue argument in libctru 2.7.0 and waits on
    // the running one (03_toggles.inc).
    gxCmdQueueWait(nullptr, -1);
    r->gpuPending = false;
    // The glow and the shadow map go with the pair: the wide buffer needs the
    // VRAM contiguous, and small effect buffers left behind the old targets
    // block it (releaseGlow's comment; the vault turok note measured exactly
    // this -- 480x800 needs 1500 KB in one bank).
    releaseGlow(r);
    releaseShadowMap(r);
    releaseEyeTargets(r);
    // 2x1 when smoothing is on, and a VRAM that refuses it steps down to the
    // 1x1 wide buffer HERE -- not to the narrow pair: giving up on wide because
    // the smoothed wide buffer did not fit threw away a mode the console could
    // have run, and it did it silently (buildWideLadder).
    const int scale = buildWideLadder(r);
    if (scale > 0) {
        if (was3D) {
            gfxSet3D(false);  // one mode variable: 3D down before wide up
        }
        gfxSetWide(true);
        if (gfxIsWide()) {
            r->wideLive = true;
            // The narrow refusals belonged to the layout the wide buffer
            // displaced; the pair gets a fresh chance when wide mode ends.
            r->smoothingRefused = false;
            r->smoothing2x2Refused = false;
            mdk::log3dsPrintf("800px: wide mode ON (%dx1, vram free %u)", scale,
                              (unsigned)vramSpaceFree());
            if (r->toggles.enableGlowBillboards && r->toggles.glowBloom) {
                mdk::log3dsPrintf("800px: glow bloom is a narrow-mode path -- glow "
                                  "falls back to billboards while wide");
            }
            return;
        }
        // THE READBACK CONFIRMS THE REQUEST, IT DOES NOT AUDIT THE PANEL. In the
        // libctru this links (2.7.0), gfxSetWide is a store of the wanted mode
        // into the gfx config byte and nothing else -- arm-none-eabi-objdump of
        // gfx.o in the linked libctru.a: `lsl r0,r0,#1; strb r0,[r3]; bx lr`, no
        // service call -- and gfxIsWide reads that same byte back, so after
        // gfxSetWide(true) it answers true whatever the hardware goes on to do
        // (the mode itself is applied later, when a finished frame configures the
        // screen). So this branch is a cheap guard for a libctru that DOES make the
        // call fallible, not the thing that keeps an Old 2DS out of the mode: that
        // is the CFGU model gate in main_3ds.cpp, which hides the row so the wish
        // is never formed here (wideModeWanted folds wideAvailable). Undo the
        // attempt before anything else, while not wide.
        mdk::log3dsPrintf("800px: gfxSetWide(true) did not take");
        gfxSetWide(false);
        releaseEyeTargets(r);
    }
    // VRAM refused, or the mode did not take: the panel goes back to the byte
    // this call found (2D stays 2D -- the slider is at its bottom, so the panel
    // shows the left eye alone either way, the same picture the narrow mono
    // frame draws), the wish latched off until the option is re-toggled.
    if (was3D) {
        gfxSet3D(true);
    }
    r->wideFailed = true;
    r->smoothingRefused = false;
    r->smoothing2x2Refused = false;
    mdk::log3dsPrintf("800px: entry FAILED, narrow until 800PX MODE is re-toggled");
}

// THE DISPLAY MODE, decided outside the frame before every begin: wide or
// narrow, and then the smoothing scale of whichever mode the frame runs in.
// This replaces applyEdgeSmoothing's direct call in mdk_render_begin_frame --
// in wide mode smoothing applies to the wide target (along the memory lines
// only), in narrow mode to the eye pair, so one entry point decides both.
static void applyDisplayTargets(RendererC3D* r) {
    const bool wantWide = mdk::pica::wideModeWanted((float)osGet3DSliderState(),
                                                    r->toggles.wideMode, r->wideAvailable,
                                                    r->wideFailed);
    if (wantWide != r->wideLive && !aptShouldClose()) {
        // THE DEBOUNCE: the wish has to hold its frames before the VRAM moves.
        if (++r->wideDebounce >= kWideDebounceFrames) {
            r->wideDebounce = 0;
            if (wantWide) {
                enterWide(r);
            } else {
                exitWide(r);
            }
            if (!r->ready) {
                return;
            }
        }
    } else {
        r->wideDebounce = 0;
    }
    if (r->wideLive) {
        applyWideSmoothing(r);
        return;
    }
    // Narrow -- including the debounce frames of an entry, whose pair may not
    // exist yet at boot: applyEdgeSmoothing builds what is missing and is a
    // no-op when the scale already matches.
    applyEdgeSmoothing(r);
}
