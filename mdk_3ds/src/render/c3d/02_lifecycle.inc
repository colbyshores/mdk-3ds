// Defined in 03_frame.inc; called from mdk_render_destroy below, which the
// translation unit reaches first.
static void logDedupeWindow(RendererC3D* r);
// Defined in 04_textures.inc: a texture pixel buffer back to the heap it came
// from (malloc's, or the linear heap's after a main-heap refusal).
static void freePixels(uint8_t* pixels);
// Defined later (03_shadows.inc, 06_glow_billboards.inc, 07_canvas.inc): the
// session's small GPU objects, made by mdk_render_create below.
static bool makeShadowTint(RendererC3D* r);
static bool ensureGlowBillboards(RendererC3D* r);
static bool ensureCanvasMesh(MdkRenderer rr, RendererC3D* r, int32_t corners);
// The canvas mesh's size at creation: the largest capacities logged were 1716 and
// 2160 corners (needs of 858 and 1080 -- the mesh doubles a need; the statistics
// and the fall, 2026-12-02); a screen that wants more still grows it.
static constexpr int32_t kCanvasReserveCorners = 2048;
// The frame's prepared draws at creation: one per queued batch, both arenas'
// (06_queue.inc reserves more, with headroom, if a frame ever queues more).
static constexpr int32_t kPreparedReserve = 512;
// Defined in 03_toggles.inc beside mdk_render_set_enhanced_toggles; called from
// mdk_render_create below.
static void applyFramePacing(RendererC3D* r);

// 02_lifecycle.inc -- create/destroy, the backend name and capabilities.
// Part of renderer_c3d.cpp's single translation unit (see its header).
// No include guards, no includes of its own; the order is load-bearing.

// THE EYE TARGETS, AT A SCALE.
//
// Scale 1 is the panel's own 240x400 (portrait; the projection rotates it).
// Scale 2 is EDGE SMOOTHING (enableEdgeSmoothing, SPEC.md 7.9): each eye draws
// into a 480x800 target and the display transfer that already copies the target
// to the panel averages every 2x2 block into one pixel (GX_TRANSFER_SCALE_XY).
// That is supersampling done by the PICA's own transfer engine -- the 3DS's
// counterpart of the PC's MSAA, with no CPU work and no extra pass.
//
// VRAM IS SIX MEGABYTES. A scale-2 eye is 1.5 MB of RGBA8 colour plus 1.5 MB of
// DEPTH24_STENCIL8, so two full eyes would be all of it. The eyes are drawn one
// after the other, so at scale 2 the right eye BORROWS the left eye's depth
// buffer (4.5 MB in all) and mdk_render_end_frame clears it between the passes.
// A target created without depth does not own (or free) the buffer it borrows:
// citro3d frees only what it allocated (C3Di_RenderTargetDestroy's ownsDepth).
// The transfer engine's averaging for a target scaled (sx, sy): 2x2 is
// SCALE_XY, 2x1 (the framebuffer's 240-wide axis only) is SCALE_X -- the
// transfer's X is the framebuffer's width (gx.h: "if you activate 2x1 AA the
// destination dimensions are w=240*2 and h=400"; the vault's
// 3ds-hardware-aa-via-display-transfer-downscale.md).
static u32 transferScaling(int sx, int sy) {
    return GX_TRANSFER_SCALING(sx > 1 && sy > 1 ? GX_TRANSFER_SCALE_XY
                               : sx > 1         ? GX_TRANSFER_SCALE_X
                                                : GX_TRANSFER_SCALE_NO);
}

static u32 displayTransferFlags(int sx, int sy) {
    return (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |
            GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) |
            GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | transferScaling(sx, sy));
}

// Outside a frame only: C3D_RenderTargetDelete waits for the GPU queue (and
// breaks if called inside a frame), so nothing in flight still reads them.
static void releaseEyeTargets(RendererC3D* r) {
    if (r->targetRight) {
        C3D_RenderTargetDelete(r->targetRight);
        r->targetRight = nullptr;
    }
    if (r->targetLeft) {
        C3D_RenderTargetDelete(r->targetLeft);
        r->targetLeft = nullptr;
    }
    r->targetsShareDepth = false;
}

// The glow's VRAM (06_glow.inc ensureGlow), outside a frame only, like the eye
// targets: the first C3D_RenderTargetDelete waits for the GPU queue, so nothing
// still reads the textures freed after it. Released whenever the eye targets are
// rebuilt and remade on the glow's next use, so the glow's 0.7 MB never sits
// between the eye buffers a rebuild needs contiguous (review, 2026-11-18: glow on
// first, then edge smoothing, could otherwise fragment the VRAM into a refusal).
// A refusal is forgotten too: it may have been the old layout's.
// The sun shadow's map and its target, with the glow's for the glow's reason
// (they sit in the same VRAM the eye buffers need contiguous), and a refusal is
// forgotten with them. Outside a frame only: C3D_RenderTargetDelete waits on
// the queue.
static void releaseShadowMap(RendererC3D* r) {
    if (r->shadowTarget) {
        C3D_RenderTargetDelete(r->shadowTarget);
        r->shadowTarget = nullptr;
    }
    if (r->shadowMapReady) {
        C3D_TexDelete(&r->shadowTex);
        r->shadowMapReady = false;
    }
    if (r->shadowRampReady) {
        C3D_TexDelete(&r->shadowRamp);
        r->shadowRampReady = false;
    }
    r->shadowRefused = false;
}

static void releaseGlow(RendererC3D* r) {
    for (int i = 0; i < mdk::pica::kGlowSmallCount; i++) {
        if (r->glowTarget[i]) {
            C3D_RenderTargetDelete(r->glowTarget[i]);
            r->glowTarget[i] = nullptr;
        }
    }
    for (int i = 0; i < mdk::pica::kGlowSmallCount; i++) {
        if (r->glowSmallMade[i]) {
            C3D_TexDelete(&r->glowSmall[i]);
            r->glowSmallMade[i] = false;
        }
    }
    if (r->glowReady) {
        C3D_TexDelete(&r->glowTex);
        r->glowReady = false;
    }
    r->glowRefused = false;
}

// Both eyes at (sx, sy), or neither (false, nothing held). The caller has
// released the previous pair: the VRAM is not big enough for both generations at
// once.
static bool buildEyeTargets(RendererC3D* r, int sx, int sy) {
    const int w = kScreenWidth * sx;
    const int h = kScreenHeight * sy;
    C3D_RenderTarget* left = C3D_RenderTargetCreate(w, h, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (!left) {
        mdk::log3dsPrintf("C3D_RenderTargetCreate(left %dx%d) FAILED (vram free %u)", w, h,
                          (unsigned)vramSpaceFree());
        return false;
    }
    const bool share = sx > 1 || sy > 1;
    C3D_RenderTarget* right = share
        ? C3D_RenderTargetCreate(w, h, GPU_RB_RGBA8, -1)
        : C3D_RenderTargetCreate(w, h, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (!right) {
        mdk::log3dsPrintf("C3D_RenderTargetCreate(right %dx%d) FAILED (vram free %u)", w, h,
                          (unsigned)vramSpaceFree());
        C3D_RenderTargetDelete(left);
        return false;
    }
    if (share) {
        C3D_FrameBufDepth(&right->frameBuf, left->frameBuf.depthBuf, GPU_RB_DEPTH24_STENCIL8);
    }
    C3D_RenderTargetSetOutput(left, GFX_TOP, GFX_LEFT, displayTransferFlags(sx, sy));
    C3D_RenderTargetSetOutput(right, GFX_TOP, GFX_RIGHT, displayTransferFlags(sx, sy));
    r->targetLeft = left;
    r->targetRight = right;
    r->targetScale = sx > sy ? sx : sy;
    r->targetScaleX = sx;
    r->targetScaleY = sy;
    r->targetWidth = w;
    r->targetHeight = h;
    r->targetsShareDepth = share;
    mdk::log3dsPrintf("targets: %dx%d per eye, scale %dx%d%s (vram free %u)", w, h, sx, sy,
                      share ? ", right eye borrows the left depth" : "",
                      (unsigned)vramSpaceFree());
    return true;
}

// THE 800PX MODE's single mono target (issue #1, 03_eye.inc enterWide): the
// game's 400x240 picture as a 240x800 buffer -- the top framebuffer's memory
// layout is 800 rows of 240 either way (gfxInit always allocates it that way,
// so wide costs no framebuffer memory at all), and the wide panel reads all
// 800 rows as columns instead of 400: the same picture, half-width pixels.
// Vault 10-projects/turok/findings/800-column-top-screen-mode-and-mandarine.md.
//
// `sx` is the edge-smoothing scale ALONG THE MEMORY LINES (the 240 axis): 2
// gives a 480x800 target the transfer averages 2x1. 2x2 is never asked in
// wide: the transfer engine scales along the memory lines or both ways, never
// only along the 800 (same vault note), and 480x1600 would be the whole 3 MB
// bank. The output is GFX_LEFT only -- in wide mode the panel is one screen
// and the right-eye output is not read.
static bool buildWideTarget(RendererC3D* r, int sx) {
    const int w = kScreenWidth * sx;  // along the memory lines: 240, or 480 smoothed
    const int h = kScreenHeight * 2;  // 800: the wide panel is two 400s of columns
    C3D_RenderTarget* left = C3D_RenderTargetCreate(w, h, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (!left) {
        mdk::log3dsPrintf("C3D_RenderTargetCreate(wide %dx%d) FAILED (vram free %u)", w, h,
                          (unsigned)vramSpaceFree());
        return false;
    }
    C3D_RenderTargetSetOutput(left, GFX_TOP, GFX_LEFT, displayTransferFlags(sx, 1));
    r->targetLeft = left;
    r->targetRight = nullptr;
    // targetScale stays 1: the glow's bloom path keys on it (06_glow.inc) and
    // is a narrow-mode path -- wide frames do not run it (03_frame.inc).
    r->targetScale = 1;
    r->targetScaleX = sx;
    r->targetScaleY = 1;
    r->targetWidth = w;
    r->targetHeight = h;
    r->targetsShareDepth = false;
    mdk::log3dsPrintf("targets: 800px wide %dx%d, scale %dx1 (vram free %u)", w, h, sx,
                      (unsigned)vramSpaceFree());
    return true;
}

 MdkRenderer mdk_render_create(const MdkRenderDesc* desc) {

    // R1: the FPSCR's FZ and DN bits MUST be set before any application float
    // work. This is the main thread, and main_3ds.cpp calls the helper
    // before gfxInitDefault; this is the defensive second call, and it is
    // cheap. The read-back is the point of the helper, so its result is not
    // discarded: a failure here means the FPSCR did not take the bits and
    // every float result in this process is suspect.
    if (!mdk::vfpSetFzDn()) {
        mdk::log3dsPrintf("FZ/DN read-back FAILED in renderer create");
    }

    RendererC3D* r = new RendererC3D();

    // THE RUN-LONG TABLES, AT THEIR WORKING SIZE NOW. Each lives as long as
    // the renderer, and each used to reach its size by growing during the
    // first level, so its block was made in the middle of that level's data
    // and stayed there after the level was gone: eight blocks, 151 KB, 16-23
    // MiB up the heap after a LEVEL3 teardown (Mandarine heap map). The next
    // load had to place its large blocks around them. Made here, at boot, they
    // sit under every level instead; with the menu fonts made per level
    // (main_3ds.cpp), the heap's top in play stopped rising on a reload:
    // 25.58 MiB on the first load and on every reload, against 25.18 then
    // 30.69 before (docs/WORK_LEDGER.md 2026-11-27). The sizes are about twice
    // LEVEL3's measured capacities (the texture table: 356 slots used of 512,
    // 224 bytes a slot), because a bigger level would otherwise grow one
    // mid-level, which is the same pin and, while the copy runs, both blocks
    // at once. Not limits: a level that needs more grows the table as before.
    // (hdQueue is not here: 04_streams.inc swaps a new vector in.)
    r->textures.reserve(1024);
    r->creationLog.reserve(1024);
    r->palettes.reserve(16);
    // The lists below are sized from the chain harness's allocation map
    // (2026-12-02, cycle 8): a list that first outgrows its reserve in the
    // middle of a level leaves its new block there for the session, between
    // that level's data. Seen: the mesh table at 16 slots (16 bytes a slot;
    // acquireMeshSlot reuses them level to level), two draw-queue buckets
    // regrown to 128 draws (20 KB each), the canvas's corners to 2048 (48 KB)
    // and the prepared draws to ~390. Each is now made here, at the heap's base.
    r->meshes.reserve(64);
    r->prepared.reserve(kPreparedReserve);
    r->canvasQuads.reserve(256);
    r->canvasVerts.reserve(kCanvasReserveCorners);   // the canvas mesh's own size
    r->insetOverDraws.reserve(16);
    r->packQueue.reserve(64);
    r->queue.reserve(256, 128);

    // The command buffer is 4x the default (256 KB -> 1 MB).
    //
    // IT IS LINEAR MEMORY, AND THE LINEAR HEAP STARTS IN THE VRAM. A 4 MB
    // command buffer -- which is what Forsaken uses, for the draw-call
    // spikes -- takes four of the 3DS's SIX megabytes of VRAM, and then the
    // render targets and the textures have nothing left. The symptom is
    // every texture failing to allocate and a screen that shows only the
    // clear colour.
    //
    // One megabyte is the compromise: enough for a busy frame's draw calls,
    // and it leaves the VRAM for the pictures.
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 2)) {
        mdk::log3dsPrintf("C3D_Init FAILED");
        delete r;
        return nullptr;
    }

    // The top screen's eye pair, at scale 1 (the panel's own 240x400 portrait;
    // the projection rotates it). The toggles arrive after create, and the first
    // begin_frame rebuilds them at scale 2 when enableEdgeSmoothing is on.
    if (!buildEyeTargets(r, 1, 1)) {
        C3D_Fini();
        delete r;
        return nullptr;
    }

    // THE DEPTH STATE, IN THE LOG.
    //
    // WHY THIS IS HERE. The depth map, the test function and the clear value are
    // three numbers that have to agree with each other, and the failure mode of
    // their disagreeing is a screen showing only the clear colour — no error,
    // no crash, nothing to look at. This host has no 3DS emulator and no
    // Old-3DS, so the picture cannot be the evidence (AGENTS.md P6). The log
    // file can: these are the numbers the frame actually installs, read back
    // from the same constants the frame installs, so a run on hardware records
    // the state even when nobody can see the screen.
    mdk::log3dsPrintf("depth: map z*%.1f+%.1f near=%.4f far=%.4f clear=0x%06x test=GEQUAL "
                      "(reversed)",
                      (double)mdk::pica::kDepthMapScale,
                      (double)mdk::pica::kDepthMapOffset,
                      (double)mdk::pica::storedDepth(-1.0f),
                      (double)mdk::pica::storedDepth(0.0f),
                      (unsigned)mdk::pica::kDepthClearValue);

    // The shader.
    r->dvlb = DVLB_ParseFile((u32*)mdk_c3d_shbin, mdk_c3d_shbin_size);
    if (!r->dvlb) {
        mdk::log3dsPrintf("DVLB_ParseFile FAILED");
        releaseEyeTargets(r);
        C3D_Fini();
        delete r;
        return nullptr;
    }
    const Result spInit = shaderProgramInit(&r->program);
    if (R_FAILED(spInit)) {
        mdk::log3dsPrintf("shaderProgramInit FAILED result=0x%08lx", (unsigned long)spInit);
        DVLB_Free(r->dvlb);
        releaseEyeTargets(r);
        C3D_Fini();
        delete r;
        return nullptr;
    }
    // The DVLB's first DVLE is the vertex shader.
    mdk::log3dsPrintf("dvlb numDVLE=%d", (int)r->dvlb->numDVLE);
    const Result spVsh = (r->dvlb->numDVLE >= 1)
        ? shaderProgramSetVsh(&r->program, &r->dvlb->DVLE[0])
        : (Result)-1;
    if (R_FAILED(spVsh)) {
        mdk::log3dsPrintf("shaderProgramSetVsh FAILED result=0x%08lx", (unsigned long)spVsh);
        shaderProgramFree(&r->program);
        DVLB_Free(r->dvlb);
        releaseEyeTargets(r);
        C3D_Fini();
        delete r;
        return nullptr;
    }
    // Logged on SUCCESS as well as failure, and that is the whole point of the
    // line: under Mandarine the guest stops between this and the next line, and
    // a log that only records failures cannot tell "hung in setVsh" apart from
    // "hung in configure". Measured 2026-11-05: `dvlb numDVLE=1` is the last
    // line the guest ever writes, so the pair below is what localises it.
    mdk::log3dsPrintf("shaderProgramSetVsh ok result=0x%08lx", (unsigned long)spVsh);

    // THERE IS NO shaderProgramConfigure HERE, ON PURPOSE.
    //
    // What the shipped binaries say (both read out of the devkitARM archives on
    // 2026-11-05 with objdump -dr, not remembered):
    //   * libctru `shaderProgramSetVsh` frees the old instance, mallocs a new
    //     one and tail-calls `shaderInstanceInit`. It uploads nothing.
    //   * citro3d `C3D_BindProgram` does not configure either: it marks the
    //     shader dirty in the context state — 0x1900 when no program was bound
    //     before, 0x900 / 0x1100 when the vertex or geometry DVLE differs — and
    //     `C3Di_UpdateContext` is what calls
    //     `shaderProgramConfigure(sp, state>>11 & 1, state>>12 & 1)`, from
    //     inside the frame.
    // So the bind in `drawFrame` already uploads the microcode exactly once, and
    // the create-time call that used to sit here was a SECOND send, issued
    // outside any `C3D_FrameBegin`, into whatever GPUCMD command buffer happened
    // to be current before the first frame existed. `shaderProgramConfigure` is
    // GPUCMD_Add from end to end — permutation/operand writes plus the
    // microcode-DEST sequence — so a send outside the frame contract is the
    // suspect for the stop, and it is the only call between the last line the
    // guest ever writes and the readiness token `backend:` that main prints.
    //
    // This is the library's own contract, not an invention: SPEC's create step is
    // "parse the DVLB, build the shader program" and the sibling citro3d port's
    // frame entry does `C3D_FrameBegin` then `C3D_BindProgram` with no configure
    // anywhere at create time. Verified by running it, not by inspection
    // (mdk_3ds/tools/emurun.sh, see docs/PROGRESS_LOG.md).

    // The uniform locations.
    r->mvpLocation = shaderInstanceGetUniformLocation(r->program.vertexShader, "mvp");
    r->uvLocation = shaderInstanceGetUniformLocation(r->program.vertexShader, "uvtransform");
    r->tintLocation = shaderInstanceGetUniformLocation(r->program.vertexShader, "tint");
    r->hazeLocation = shaderInstanceGetUniformLocation(r->program.vertexShader, "haze");
    r->worldLocation = shaderInstanceGetUniformLocation(r->program.vertexShader, "world");
    // THE LIT PROGRAM: the same vertex shader, plus the geometry shader (DVLE[1]),
    // whose input stride is 12 registers: three vertices of four outputs each
    // (position, colour, texcoord, world). Optional -- a failure is logged and
    // lighting is simply unavailable.
    if (r->dvlb->numDVLE >= 2 && R_SUCCEEDED(shaderProgramInit(&r->programLit))) {
        const Result litVsh = shaderProgramSetVsh(&r->programLit, &r->dvlb->DVLE[0]);
        const Result litGsh = shaderProgramSetGsh(&r->programLit, &r->dvlb->DVLE[1], 12);
        if (R_SUCCEEDED(litVsh) && R_SUCCEEDED(litGsh)) {
            shaderInstance_s* gs = r->programLit.geometryShader;
            r->sunDirLocation = shaderInstanceGetUniformLocation(gs, "sunDir");
            r->sunColourLocation = shaderInstanceGetUniformLocation(gs, "sunColour");
            r->skyLocation = shaderInstanceGetUniformLocation(gs, "skyColour");
            r->groundLocation = shaderInstanceGetUniformLocation(gs, "groundColour");
            r->cameraLocation = shaderInstanceGetUniformLocation(gs, "camera");
            r->lightParamsLocation = shaderInstanceGetUniformLocation(gs, "params");
            // The same refusal as the vertex shader's: a -1 location is a write
            // before a .bss array (review-9 F5).
            r->litReady = r->sunDirLocation >= 0 && r->sunColourLocation >= 0 &&
                          r->skyLocation >= 0 && r->groundLocation >= 0 &&
                          r->cameraLocation >= 0 && r->lightParamsLocation >= 0;
        }
        if (!r->litReady) {
            shaderProgramFree(&r->programLit);
        }
    }
    mdk::log3dsPrintf("lit program: %s (sun=%d sky=%d ground=%d camera=%d params=%d world=%d)",
                      r->litReady ? "ready" : "UNAVAILABLE", (int)r->sunDirLocation,
                      (int)r->skyLocation, (int)r->groundLocation, (int)r->cameraLocation,
                      (int)r->lightParamsLocation, (int)r->worldLocation);
    // THE SHADOWED LIT PROGRAM (Enhanced Mode enableSkyShadows): the same vertex
    // shader plus the DVLB's third DVLE, mdk_litshadow.g.pica -- the light AND the
    // sun's shadow in one pass -- with the same input stride. Optional, like the
    // lit program: without it there are no sun shadows.
    if (r->litReady && r->dvlb->numDVLE >= 3 &&
        R_SUCCEEDED(shaderProgramInit(&r->programShadow))) {
        const Result shadowVsh = shaderProgramSetVsh(&r->programShadow, &r->dvlb->DVLE[0]);
        const Result shadowGsh = shaderProgramSetGsh(&r->programShadow, &r->dvlb->DVLE[2], 12);
        if (R_SUCCEEDED(shadowVsh) && R_SUCCEEDED(shadowGsh)) {
            shaderInstance_s* gs = r->programShadow.geometryShader;
            r->shadowSunDirLocation = shaderInstanceGetUniformLocation(gs, "sunDir");
            r->shadowSunColourLocation = shaderInstanceGetUniformLocation(gs, "sunColour");
            r->shadowSkyLocation = shaderInstanceGetUniformLocation(gs, "skyColour");
            r->shadowGroundLocation = shaderInstanceGetUniformLocation(gs, "groundColour");
            r->shadowCameraLocation = shaderInstanceGetUniformLocation(gs, "camera");
            r->shadowParamsLocation = shaderInstanceGetUniformLocation(gs, "params");
            r->shadowSunMtxLocation = shaderInstanceGetUniformLocation(gs, "sunMtx");
            r->shadowLutMapLocation = shaderInstanceGetUniformLocation(gs, "lutMap");
            r->shadowProgramReady =
                r->shadowSunDirLocation >= 0 && r->shadowSunColourLocation >= 0 &&
                r->shadowSkyLocation >= 0 && r->shadowGroundLocation >= 0 &&
                r->shadowCameraLocation >= 0 && r->shadowParamsLocation >= 0 &&
                r->shadowSunMtxLocation >= 0 && r->shadowLutMapLocation >= 0;
        }
        if (!r->shadowProgramReady) {
            shaderProgramFree(&r->programShadow);
        }
    }
    // ... and THE CASTER PROGRAM: the DVLB's fourth DVLE, mdk_caster.v.pica, a
    // vertex shader on its own. Sun shadows need both.
    if (r->shadowProgramReady && r->dvlb->numDVLE >= 4 &&
        R_SUCCEEDED(shaderProgramInit(&r->programCaster))) {
        if (R_SUCCEEDED(shaderProgramSetVsh(&r->programCaster, &r->dvlb->DVLE[3]))) {
            r->casterMvpLocation =
                shaderInstanceGetUniformLocation(r->programCaster.vertexShader, "mvp");
            r->casterProgramReady = r->casterMvpLocation >= 0;
        }
        if (!r->casterProgramReady) {
            shaderProgramFree(&r->programCaster);
        }
    }
    // THE PASS-THROUGH PROGRAM: the vertex shader plus the DVLB's fifth DVLE,
    // mdk_pass.g.pica -- an unlit draw that keeps the PICA in geometry mode
    // (03_frame_state.inc bindProgram has the hardware rule). Optional: without it
    // every return from a geometry program to an unlit draw is a split.
    if (r->litReady && r->dvlb->numDVLE >= 5 && R_SUCCEEDED(shaderProgramInit(&r->programPass))) {
        r->passReady = R_SUCCEEDED(shaderProgramSetVsh(&r->programPass, &r->dvlb->DVLE[0])) &&
                       R_SUCCEEDED(shaderProgramSetGsh(&r->programPass, &r->dvlb->DVLE[4], 12));
        if (!r->passReady) {
            shaderProgramFree(&r->programPass);
        }
    }
    // THE MIRRORS' PROGRAMS (render_c3d_mirror.h): in geometry mode the vertex
    // shader plus the DVLB's sixth DVLE, mdk_mirror.g.pica; otherwise the seventh,
    // mdk_mirror.v.pica, alone -- the program the list is already using decides
    // (drawRecorded), so neither ever splits it. Both or neither: they need the
    // pass-through program beside them for the unlit draws after a geometry
    // one. Optional: without them a mirror draw is skipped.
    if (r->passReady && r->dvlb->numDVLE >= 7) {
        bool geometry = false;
        bool plain = false;
        if (R_SUCCEEDED(shaderProgramInit(&r->programMirror))) {
            if (R_SUCCEEDED(shaderProgramSetVsh(&r->programMirror, &r->dvlb->DVLE[0])) &&
                R_SUCCEEDED(shaderProgramSetGsh(&r->programMirror, &r->dvlb->DVLE[5], 12))) {
                r->mirrorCameraLocation =
                    shaderInstanceGetUniformLocation(r->programMirror.geometryShader, "camera");
                geometry = r->mirrorCameraLocation >= 0;
            }
            if (!geometry) {
                shaderProgramFree(&r->programMirror);
            }
        }
        if (geometry && R_SUCCEEDED(shaderProgramInit(&r->programMirrorPlain))) {
            if (R_SUCCEEDED(shaderProgramSetVsh(&r->programMirrorPlain, &r->dvlb->DVLE[6]))) {
                shaderInstance_s* vs = r->programMirrorPlain.vertexShader;
                r->mirrorPlainCameraLocation = shaderInstanceGetUniformLocation(vs, "camera");
                // Its matrices are written through the scene program's locations:
                // they must be the same registers (mdk_mirror.v.pica).
                plain = r->mirrorPlainCameraLocation >= 0 &&
                        shaderInstanceGetUniformLocation(vs, "mvp") == r->mvpLocation &&
                        shaderInstanceGetUniformLocation(vs, "world") == r->worldLocation;
            }
            if (!plain) {
                shaderProgramFree(&r->programMirrorPlain);
            }
        }
        if (geometry && !plain) {
            shaderProgramFree(&r->programMirror);
        }
        r->mirrorReady = geometry && plain;
    }
    mdk::log3dsPrintf("mirror programs: %s (camera gs=%d vs=%d)",
                      r->mirrorReady ? "ready" : "UNAVAILABLE", (int)r->mirrorCameraLocation,
                      (int)r->mirrorPlainCameraLocation);
    // The vertex shader's uniform registers run from c0 to the world matrix's
    // last row (mdk_c3d.v.pica: mvp c0-3, uvtransform, tint, haze, world c7-10),
    // and on to the mirrors' camera (c11, mdk_mirror.v.pica) when it is there.
    r->vshUniformVecs = r->worldLocation + 4;
    if (r->mirrorReady && r->mirrorPlainCameraLocation + 1 > r->vshUniformVecs) {
        r->vshUniformVecs = r->mirrorPlainCameraLocation + 1;
    }
    mdk::log3dsPrintf("pass program: %s; vertex uniforms c0-c%d",
                      r->passReady ? "ready" : "UNAVAILABLE", (int)r->vshUniformVecs - 1);
    // THE DEDUPE (03_frame_state.inc) reads citro3d's uniform array as the registers'
    // value. A vertex shader's float CONSTANT is uploaded straight to its register
    // at a bind and bypasses that array, so the line says where the constants of
    // every vertex shader in the DVLB sit against the scene's uniforms: below
    // c<vshUniformVecs> would be a register two programs disagree about (installEye
    // re-sends the uniforms every eye, so even then only an in-eye switch could
    // see it). Measured in the shbin when this landed: c94/c95.
    {
        int lowest = C3D_FVUNIF_COUNT;
        for (u32 i = 0; i < r->dvlb->numDVLE; i++) {
            const DVLE_s& dvle = r->dvlb->DVLE[i];
            if (dvle.type != VERTEX_SHDR) {
                continue;
            }
            for (u32 c = 0; c < dvle.constTableSize; c++) {
                const DVLE_constEntry_s& entry = dvle.constTableData[c];
                if (entry.type == DVLE_CONST_FLOAT24 && (int)entry.id < lowest) {
                    lowest = (int)entry.id;
                }
            }
        }
        mdk::log3dsPrintf("draw dedupe: on; vertex-shader constants from c%d (%s the uniforms "
                          "c0-c%d)",
                          lowest,
                          lowest >= r->vshUniformVecs ? "clear of" : "INSIDE",
                          (int)r->vshUniformVecs - 1);
    }
    mdk::log3dsPrintf("shadow programs: lit+shadow %s (sun=%d sky=%d ground=%d camera=%d "
                      "params=%d mtx=%d lut=%d), caster %s (mvp=%d)",
                      r->shadowProgramReady ? "ready" : "UNAVAILABLE",
                      (int)r->shadowSunDirLocation, (int)r->shadowSkyLocation,
                      (int)r->shadowGroundLocation, (int)r->shadowCameraLocation,
                      (int)r->shadowParamsLocation, (int)r->shadowSunMtxLocation,
                      (int)r->shadowLutMapLocation,
                      r->casterProgramReady ? "ready" : "UNAVAILABLE", (int)r->casterMvpLocation);
    // THE IDLE TEXTURE for units 1 and 2 (01_types.inc unitIdle): 8x8 opaque
    // white, linear heap, made once. Without it the shadowed lit draws are off
    // (they would leave a surface bound on unit 1 for every later fragment).
    r->unitIdleReady = C3D_TexInit(&r->unitIdle, 8, 8, GPU_RGBA8);
    if (r->unitIdleReady) {
        memset(r->unitIdle.data, 0xFF, 8 * 8 * 4);
        C3D_TexFlush(&r->unitIdle);
        C3D_TexSetFilter(&r->unitIdle, GPU_NEAREST, GPU_NEAREST);
    }
    mdk::log3dsPrintf("uniforms: mvp=%d uvtransform=%d tint=%d haze=%d", (int)r->mvpLocation,
                      (int)r->uvLocation, (int)r->tintLocation, (int)r->hazeLocation);
    // A NAME THE SHADER DOES NOT EXPORT is not a location, and citro3d does not
    // bounds-check one: `C3D_FVUnifWritePtr` (c3d/uniforms.h:15-21) indexes
    // `C3D_FVUnifDirty[type][id+i]` and `C3D_FVUnif[type][id]` with no test, so a
    // -1 from a stale or stripped .shbin is a write before a .bss array on every
    // eye and every canvas draw -- silent corruption where a refusal belongs.
    // The Makefile has explicit anti-staleness rules for the shader, so this is a
    // narrow window; it is still the only place it can be caught (review-9 F5).
    if (r->mvpLocation < 0 || r->uvLocation < 0 || r->tintLocation < 0 ||
        r->hazeLocation < 0 || r->worldLocation < 0) {
        mdk::log3dsPrintf("shader is missing a uniform it must export -- refusing");
        shaderProgramFree(&r->program);
        return nullptr;   // the same refusal every other create failure uses
    }

    r->scratchSize = kGpuScratchSize;
    r->scratch = linearAlloc(r->scratchSize);
    if (!r->scratch) {
        mdk::log3dsPrintf("linearAlloc(%u) FAILED", (unsigned)r->scratchSize);
        shaderProgramFree(&r->program);
        DVLB_Free(r->dvlb);
        releaseEyeTargets(r);
        C3D_Fini();
        delete r;
        return nullptr;
    }

    // THE SCENE INSETS' DEPTH QUAD (drawSceneInsets), written once: six corners
    // over the whole clip square, just inside the far clip plane (the PICA's clip
    // z runs [-w, 0], and 0 itself is the edge a rasteriser may reject). The
    // stored depth (-z on the reversed map, pica_matrix.h) is 1e-8, which the
    // 24-bit word holds as 0 -- the clear's own far value (2^-24 is 6e-8) --
    // so the inset's scene passes GEQUAL over it out to the far plane. (At
    // -1e-6 it stored ~17 units and rejected geometry past ~19,200 units.)
    // The diagnostic uses the scratch's first 120 bytes.
    {
        static const float kZ = -1.0e-8f;
        const float quad[6][5] = {{-1.0f, -1.0f, kZ, 0.0f, 0.0f}, {1.0f, -1.0f, kZ, 0.0f, 0.0f},
                                  {1.0f, 1.0f, kZ, 0.0f, 0.0f},   {-1.0f, -1.0f, kZ, 0.0f, 0.0f},
                                  {1.0f, 1.0f, kZ, 0.0f, 0.0f},   {-1.0f, 1.0f, kZ, 0.0f, 0.0f}};
        float* at = static_cast<float*>(r->scratch) + kInsetQuadOffset / sizeof(float);
        memcpy(at, quad, sizeof(quad));
        GSPGPU_FlushDataCache(at, (u32)sizeof(quad));
    }
    mdk::log3dsPrintf("renderer created: target=%p dvlb=%p numDVLE=%d scratch=%p",
                      (void*)r->targetLeft, (void*)r->dvlb, (int)r->dvlb->numDVLE, r->scratch);
    r->eyeSeparation = desc ? (float)desc->stereo.separation : 0.0f;
    r->eyeConvergence = desc ? (float)desc->stereo.convergence : 0.0f;
    if (desc) {
        r->toggles = desc->enhanced_toggles;
    }
    applyFramePacing(r);

    r->ready = true;
    r->hdReader.start();

    // THE CANVAS'S WHITE TEXTURE, made once here and never released.
    //
    // A flat canvas quad (the health bar, the damage flash, the selection box) is
    // a colour with no texture, and this combiner takes its colour from the
    // texture times the tint. White is the identity of that multiply, so binding
    // white makes the tint the whole colour.
    //
    // EIGHT texels and not one, which is what `SurfaceCache::flatColourId` uses
    // for the scene's flat surfaces. The UV transform scales a texture by real
    // over padded, and a 1x1 is padded to 8x8 with TRANSPARENT texels, so its
    // scale is 1/8 and a quad's far edge samples the padding instead of the
    // colour. An 8x8 of white has a scale of exactly 1: every uv in [0,1] lands
    // on a white texel whatever the filter does with it.
    //
    // It is made after `ready` because the seam's own texture factory refuses to
    // run before it, and it is never released: the canvas asks for it on any
    // frame, and a texture the backend owns cannot be evicted from under it.
    {
        uint8_t white[8 * 8 * 4];
        for (int i = 0; i < 8 * 8; i++) {
            white[i * 4 + 0] = 255;
            white[i * 4 + 1] = 255;
            white[i * 4 + 2] = 255;
            white[i * 4 + 3] = 255;
        }
        r->canvasWhite = mdk_render_create_rgba_texture(r, 8, 8, white);
        if (r->canvasWhite < 0) {
            mdk::log3dsPrintf("canvas: the white texture FAILED to allocate -- flat "
                              "canvas quads (flashes, bars, the selection box) are dropped");
        }
    }
    // THE SESSION'S SMALL GPU OBJECTS, MADE HERE and not on first use (2026-12-02):
    // libctru keeps a 20-byte MAIN-heap node for every live linear-heap block, made
    // where the main heap has room at the time, so a block made mid-level that lives
    // for the session pinned the main heap's middle (the chain harness's allocation
    // map). The glow billboards' halo (4 KB) and quad buffer (7.5 KB), the sun
    // shadow's tint (4 KB), and the canvas mesh at 2048 corners (40 KB) -- it was
    // grown 384 -> 804 -> 1716 corners (needs up to 1080) by the statistics and
    // the fall. Each is still
    // made on first use if this fails; nothing here is required.
    ensureGlowBillboards(r);
    makeShadowTint(r);
    ensureCanvasMesh(r, r, kCanvasReserveCorners / 2);   // the mesh doubles what it is asked
    return r;
}

 void mdk_render_destroy(MdkRenderer rr) {
    RendererC3D* r = asC3d(rr);
    if (!r) return;

    // The HD reader first: its thread is joined and the buffers it still holds
    // are freed before anything it could name goes away (AGENTS.md P4).
    r->hdReader.stop();
    // The dedupe's last window, once (03_frame.inc logDedupeWindow): the profile's
    // A/B evidence without an SD write inside its frames.
    logDedupeWindow(r);
    if (r->scratch) {
        linearFree(r->scratch);
        r->scratch = nullptr;
    }
    // The textures and the meshes are NOT freed here, and that is
    // deliberate.
    //
    // Their memory comes from the linear heap (C3D_TexInit's linear path is
    // a linearAlloc, and so is a mesh's vertex array), and `C3D_Fini` below
    // is what waits for the render queue to drain -- it calls
    // gxCmdQueueWait with an infinite timeout before it stops the queue.
    // Freeing the textures before that wait would hand back memory the GPU
    // may still be reading (AGENTS.md P3); the heap itself goes when the
    // process exits, which is the only caller of this destructor.
    // Chunked-expansion buffers are malloc's (or, after a main-heap refusal,
    // the linear heap's: freePixels knows which); the linear-heap textures
    // below deliberately are not freed.
    for (size_t i = 0; i < r->textures.size(); i++) {
        freePixels(r->textures[i].expandPixels);
        r->textures[i].expandPixels = nullptr;
        r->textures[i].expandPending = false;
    }
    releaseGlow(r);
    releaseShadowMap(r);
    releaseEyeTargets(r);
    // THE 800PX MODE: leave the panel the way the HOME menu and the next title
    // expect it -- narrow. AFTER the releases and before C3D_Fini, which is what
    // drains the queue: a wide target that is still installed when the mode byte
    // changes is a wide panel pointed at a buffer about to be deleted, and the
    // deletes are exactly the calls that wait for the GPU to be done with it.
    // The mode byte itself never waits on the GPU (gfxSetWide writes libctru's
    // one top-mode variable, applied at the next frame swap, and there is no
    // next swap here), so this cannot strand the teardown behind a GPU the HOME
    // menu already owns -- unlike a frame or a queue wait, which is why the
    // restore is a byte write and not a sync (n2o's rd_shutdown does the same).
    //
    // gfxSetWide(false) lands the panel in plain 2D, and 2D is what is left:
    // there is no frame after this one, so re-raising stereo would only promise
    // a picture nothing draws, and a console handed to the HOME menu in 2D is
    // the mode every title expects to start from. Only a renderer that actually
    // went wide touches the byte -- one that never did leaves the mode the
    // frontend set at startup.
    if (r->wideLive) {
        gfxSetWide(false);
        r->wideLive = false;
    }
    if (r->dvlb) {
        if (r->casterProgramReady) {
            shaderProgramFree(&r->programCaster);
        }
        if (r->shadowProgramReady) {
            shaderProgramFree(&r->programShadow);
        }
        if (r->mirrorReady) {
            shaderProgramFree(&r->programMirrorPlain);
            shaderProgramFree(&r->programMirror);
        }
        if (r->passReady) {
            shaderProgramFree(&r->programPass);
        }
        if (r->litReady) {
            shaderProgramFree(&r->programLit);
        }
        shaderProgramFree(&r->program);
        DVLB_Free(r->dvlb);
        r->dvlb = nullptr;
    }
    C3D_Fini();
    // The glow's linear memory after C3D_Fini, which waited for the queue that
    // may still have been reading it (AGENTS.md P3).
    if (r->glowScratchTiled) {
        linearFree(r->glowScratchTiled);
    }
    // The tint and the idle texture: linear heap, sampled by the queue C3D_Fini
    // has just waited for.
    if (r->shadowTintReady) {
        C3D_TexDelete(&r->shadowTint);
        r->shadowTintReady = false;
    }
    if (r->unitIdleReady) {
        C3D_TexDelete(&r->unitIdle);
        r->unitIdleReady = false;
    }
    // The mirror cubes: linear heap, sampled by the queue C3D_Fini has waited for.
    for (int32_t i = 0; i < mdk::kMirrorRowShiftsMax; i++) {
        if (r->mirrorCubes[i].valid) {
            C3D_TexDelete(&r->mirrorCubes[i].tex);
            r->mirrorCubes[i].valid = false;
        }
    }
    r->mirrorCubeCount = 0;
    if (r->glowHaloReady) {
        C3D_TexDelete(&r->glowHalo);
        r->glowHaloReady = false;
    }
    if (r->glowQuadMesh) {
        linearFree(r->glowQuadMesh);
        r->glowQuadMesh = nullptr;
    }
    if (r->copyDrain) {
        linearFree(r->copyDrain);
        r->copyDrain = nullptr;
    }
    if (r->glowScratch) {
        linearFree(r->glowScratch);
    }
    if (r->glowQuad) {
        linearFree(r->glowQuad);
    }
    if (r->glowLevelQuad) {
        linearFree(r->glowLevelQuad);
    }
    delete r;
}

 const char* mdk_render_backend_name(MdkRenderer r) {
    (void)r;
    return "PICA200 Citro3D";
}

 mdk::MdkCapabilities mdk_render_capabilities(MdkRenderer r) {
    (void)r;
    mdk::MdkCapabilities caps;
    // THE 3DS DOES NOT HAVE THE PC'S ENHANCED LOOK AS A WHOLE: that needs a
    // programmable fragment shader (the tone curve, the ambient occlusion, the
    // post pass) and the PICA200's fragment stage is fixed-function (SPEC.md 5.3,
    // 7.3). What the PICA CAN express lands feature by feature behind the
    // Enhanced Mode toggles instead (SPEC.md 7.9, owner direction 2026-11-17):
    // so far the haze (pica_matrix.h, THE HAZE), bilinear filtering and mip
    // chains (06_draw.inc). This flag stays false because it means the whole look.
    caps.enhanced_look = false;
    caps.msaa = false;              // the PICA200 has no multisampling
    caps.colour_mips = false;       // the PC's colour-texture chains; the 3DS's own
                                    // chains are Enhanced Mode enableMipmaps
    caps.hardware_stereo = true;    // the top screen's parallax barrier
    caps.flat_stereo = false;       // SBS / interlaced composites are for flat displays
    caps.insets = true;             // the PICA viewport is a hardware clip rect
    caps.canvas_filtering = false;  // the palette lookup is fixed-function
    caps.panorama_linear = false;
    caps.vertex_colours = false;    // the vertex is position + UV (03_frame.inc's loaders)
    caps.line_primitive = false;    // triangles, strips and fans only (06_draw_submit.inc)
    caps.max_texture_size = 1024;
    // ONE NUMBER, ONE DEFINITION. This used to say 512 while
    // `mdk_render_canvas_capacity` — the value the queue and the mesh actually
    // enforce — said 4096, so the capability the frontend was told was smaller
    // than the one it got, and a frontend that trusted `caps` would have
    // truncated the menus and the message queue, which want hundreds of quads
    // (review-1 F4). Both now read `kCanvasQuadCapacity`.
    caps.max_canvas_quads = kCanvasQuadCapacity;

    // THE SPRITE RESIDENCY BUDGET.
    //
    // THE ARITHMETIC. The 3DS has six megabytes of VRAM and the linear heap
    // starts there, so everything the GPU reads comes out of it first:
    //
    //   the two eye targets      2 x (400x240 colour + 400x240 depth)  1.5 MiB
    //   the command buffer        C3D_DEFAULT_CMDBUF_SIZE x 2         0.5 MiB
    //   an arena's textures       the expanded, padded RGBA8          ~3.0 MiB
    //                                                            ----------
    //                                                            ~5.0 MiB
    //
    // which leaves about a megabyte for everything else -- and Kurt's
    // sprite frames are 96 KiB each as GPU textures (measured: 49.94 MiB for
    // all 360 frames of TRAVSPRT.BNI, 12.00 MiB for K_CHUTEC alone). So the
    // sprite cache keeps ONE megabyte resident and makes the rest again as
    // they are wanted.
    //
    // THE NUMBER IS AN ESTIMATE from the arithmetic above, not a
    // measurement: the Old-3DS timing and the real residency are still
    // UNMEASURED (AGENTS.md P6). What the bound buys is that the set can
    // never be the 49.94 MiB the eager upload asked for.
    caps.sprite_residency_bytes = 1024 * 1024;
    // THE START SET, preloaded (render_types.h; EnhancedToggles::kurtCompressed).
    // K_STILL, K_FALL, K_LAND and K_IDLE as ETC1A4 at their original padded sizes
    // are 105 frames, 2,662,400 bytes (measured over the GOG TRAVSPRT.BNI, no mip
    // chain: kurt_etc1_convert.py's default). As RGBA5551 the same frames are
    // 5,324,800 and as RGBA8 10,649,600, so only the compressed set is ever
    // preloaded. Kept for the level, outside the megabyte above, which then
    // rotates only the other animations: at one byte a texel every one of them
    // fits whole (the largest, K_BANG, is 999,424 bytes), so their cycles stop
    // re-making frames.
    //
    // AND THE CHUTE (2026-11-19, the owner's level-7 hitches). K_CHUTE and
    // K_CHUTEC were 512x512 textures (3,751,936 bytes for the two as ETC1A4) that
    // could never fit the rotation: the sway churned them through it every frame
    // and stood them in as 16-bit expansions while their bytes streamed. Fitted
    // to 256x256 by the converter they are 20 frames, 1,130,496 bytes, and are
    // now part of the preload: 2,662,400 + 1,130,496 = 3,792,896 bytes.
    //
    // AND THE JUMP (the owner's next hardware report: hitches on every jump, the
    // same stream-and-stand-in cause). K_JUMP (442,368) and K_RJMP (606,208) are
    // the take-offs of Kurt's most routine button, and a jump leads only into
    // K_FALL and K_LAND (already preloaded) or K_CRASHL after a long fall:
    // 3,792,896 + 1,048,576 = 4,841,472 bytes. FIVE megabytes holds that with
    // 401,408 to spare (a --mips set, a third more, only in part: the rest is
    // made on first draw). WHY THAT IS SAFE on the Old 3DS: these are
    // linear-heap allocations, and the Old-3DS appliance showed ~15.7 MB of
    // linear heap free in the loop with the old 3 MiB bound; the pinned set
    // grows by at most 2,179,072 bytes, while the rotation (1 MiB above) is
    // unchanged and no longer holds 256 KB chute frames or 512 KB 16-bit
    // stand-ins of them, so the peak rises by about two megabytes against
    // ~15 MB of headroom. K_RUN, K_SIDE, K_SHOT and K_RUNFIR are NOT here (2.1
    // MB more): they are prefetched from the pack in the background after level
    // load, and a frame whose bytes are still in flight holds the previous one
    // (KurtSprite::chooseFrame) rather than stalling.
    caps.sprite_preload_bytes = 5 * 1024 * 1024;
    return caps;
}


