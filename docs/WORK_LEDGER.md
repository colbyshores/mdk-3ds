# Work ledger — what was done, and why

The owner asked on 2026-11-20 for every piece of work to be logged with its justification, so it can be referred back to later. Each entry says:
- **what** was done,
- **why** (the owner's direction, a measurement, or a rule in AGENTS.md / SPEC.md),
- **evidence**,
- the **commit**, or why there isn't one.

Newest entries are at the bottom. Performance experiments keep their own table in `docs/3DS_PERF_EXPERIMENTS.md`, with the protocol for measuring them; this file links to that table rather than copying it.

## 2026-11-20

### Recovery after the NAS outage (I/O errors on /mnt/nas, the second outage on 2026-11-19)
- **What:**
  - `git fsck --no-dangling` was clean.
  - All four agents that were stopped mid-work checked their own files for damage (empty, cut short or containing NUL bytes). None was damaged.
  - The gun port, left staged when the outage hit, had its checks re-run: release, formats, the full scripts suite and `tools/check.sh`.
- **Why:** the earlier run of those checks failed on NAS reads, not on code. A commit is only made after its checks pass (AGENTS.md §0).
- **Commit:** **fc3a869**, "Kurt fires the chain gun", cherry-picked from `port/kurt-firing` c775e92.

### The console stays with ../forsaken; functional checks move to Mandarine
- **What:** every 3DS change is checked in Mandarine r1.2.1 (md5 0d2adab6):
  - always through `mdk_3ds/tools/emurun.sh` on `DISPLAY=:99`;
  - always through the scratchpad wrapper `emu_one.sh`, which takes one lock so only one MDK emulator ever runs.
- **Why:**
  - The owner lent the console to Forsaken.
  - AGENTS.md P8: when there's no hardware, every batch still gets emulator evidence.
  - The owner capped MDK at one Mandarine instance (2026-11-19).
- **What the emulator can't show:**
  - Timing: it is never used to measure speed.
  - The geometry shader: Mandarine has none.
  - Core reservation: it emulates a New 3DS.
  - Clipping at the near plane: its OpenGL renderer clips there whether or not the console would.

### Emulator builds turn the geometry-shader lighting off
- **What:** emulator payloads of builds that light through the geometry shader are built with `TOGGLES='enableLighting=0'`.
- **Why:**
  - The owner's direction: "you could always toggle it off … we can get the rest of the game finished up and not be blocked."
  - With the lighting on, Mandarine draws those faces black, which hides everything else a functional check is looking for.
- **Note:** lighting itself is judged on hardware only. E11's baked path draws correctly in Mandarine either way.

### E11 (baked light and shadow) checked in the emulator, then parked
- **What:** run on levels 3 to 8, with captures. Every level is lit and shadowed, the bake loads in 39–135 ms, nothing is split by the geometry shader, and nothing crashed.
- **Why parked:** it's a performance experiment, and it gets merged on an Old-3DS profile A/B (AGENTS.md §2; the protocol in `docs/3DS_PERF_EXPERIMENTS.md`). The owner has also put gameplay porting first.
- **Evidence:** `docs/evidence/2026-11-19-3ds-baked-sun-shadows.txt` on the E11 branch (uncommitted there).
- **Commit:** none on the main branch.

### Core-1 workers (E14) checked in the emulator, then parked
- **What:** branch 6807a5f, run on level 7 for 3,000 frames:
  - both workers start on core 1;
  - the CPU-time limit reads back as 30%;
  - the music never dropped or restarted.
- **Why parked:** the owner's 2026-11-19 decision puts both workers on core 1 on both models. Merging it depends on the Old-3DS A/B showing that audio isn't starved on the time-limited core.

### Walk harness (E13) merged
- **What:** `WALK=` scripted input plus an arena-entry profile table.
- **Why:**
  - It reproduces the owner's room-entry hitch without anyone holding the console.
  - The release binary is byte-identical to before.
- **A failure that wasn't a code failure:** `linux_arg_parse` failed because `build-linux/mdk` was a Nov-19 binary from before `--walk` existed, and the suite doesn't rebuild it. The scratchpad gate script now rebuilds the Linux binary before running the suite.
- **Commit:** **09c8ed8**.

### E12 merged: chute stall fix, pause menu, controls file
- **What:**
  - Kurt's chute frames are shrunk to fit 256×256 and preloaded along with the jump frames.
  - While a frame's bytes are still loading, Kurt's previous frame is held on screen.
  - START opens a pause menu instead of quitting.
  - `sdmc:/3ds/mdk/controls.ini` is written with the owner's default layout when it's missing.
- **Why:**
  - Owner-reported hitches when the chute opens and when Kurt jumps.
  - The owner's control layout, held in a file so a remapping screen can be built on it later.
  - "R must fire the gun."
  - "I need a pause menu overlay to toggle on and off settings."
- **The preload bound went from 3 to 5 MiB.** Taken under the owner's rule of memory over texture precision: about 13 MB of linear memory stays free. The owner can ask for 4 MiB back.
- **Merge fixes:**
  - The walk harness's action names gain `sniper`.
  - The look-rate divisor in `input_3ds.cpp` is named as a float local. Its constant moved into the header, where the R11 integer-division screen can't see it; it is a float divide either way.
  - `kurt_stream_tests` passes the body mesh to `drawFrame`.
- **Evidence:** in the emulator on level 7, the controls file is written on first boot, all 164 start frames load (4.84 MB, 277 ms), and the route matches Linux.
- **Commit:** **e8c49e4**.

### Pickups, inventory and items merged
- **What:** CollectPickups, the inventory, the THROW state, and Items.cs with every item, all checked against 11 recordings from the C# version.
- **Why:** gameplay parity.
- **Commit:** **627e6bc**.

### The blue wedge when firing is not a bug
- **What:** in Mandarine, a large blue fan appeared from Kurt while he fired.
- **Finding:** it's an enemy BIGBOLT plasma bolt hitting Kurt. Linux draws the same model (frame 355, `/tmp/kilo/bolt-compare.png`).
- **Commit:** none needed.
- **Open, hardware only:** whether the PICA200 clips at this port's near plane. Queued as a console probe.

### Owner direction: port all gameplay before any more graphics work
- **What:** "I want everything else working including things like kurts machine gun, all enemies, doors, etc lets get everything ported over from the C# code in to C++ and then we can revisit the graphics."
- **Consequences:**
  - A gap audit, C# compared with C++, ranks the remaining port jobs by what stops a level being finished.
  - Port agents run in parallel only where they don't share the same files.
  - Every port is checked against recordings from the C# version.
  - Graphics work is parked: E11, E14, the console A/Bs, HD imports and point lights.
  - The menu sliders and 30 fps cap job, already running, finishes, but its merge waits behind the gameplay ports.
- **In flight:**
  - HUD pickup messages and the tornado (Twister) trail.
  - The level-7 corridor wall: is it a port divergence?
  - The gap audit.

### Gap audit, C# vs C++; the first wave of gameplay ports started
- **What:** a read-only audit compared the C# oracle `src/` with `mdk_core` and both frontends. Its result is `docs/PORT_GAPS.md`: 21 packages, ranked by what stops a level being finished, with the files they share and the order they merge in.
  - Its opcode counts come from decoding every reachable script in LEVEL3-8. They correct `OPCODE_COVERAGE.md`'s claim that "none of the 11 fire": that held only because the reachability probe's Kurt stands still.
- **Why:** the owner's 2026-11-20 direction to port everything from the C# before graphics work resumes.
- **The headline:** no level can be finished today. Opcode 131 (`special_event` → `EndTheLevel`) is unported, and neither frontend can load the next level.
- **Wave 1:** three agents in separate worktrees, all following the same written brief: golden-gated against C# probes, full gates, a ledger entry each.
  - #1 end of level;
  - #3 solids, platforms and lifts, which also fixes the VM default case: the C# branches to the else-gosub, the C++ skipped it;
  - #4 the combat and hazard opcodes 158/159/167/172/178/184, plus path speed set by Kurt.
- **Merge order:** they merge one at a time; #2 (loading the next level) starts after #1 lands.
- **Open for the owner:** packages #19 (save/load) and #20 (menus and screens) were cut by the owner's 2026-11-05 directive. Whether "port everything" brings them back is the owner's call.
- **Commit:** this entry, with `docs/PORT_GAPS.md`.

### Level 7, DANT_1 -> CDANT_1: the second arena is faithful; Kurt walks through closed doors
- **What:** reproduced the walk harness's report on Linux headless: DANT_1 stays the active second arena from frame 227 to frame 683.
  - Wrote the C# probe `tests/scripts/corridor_probe` and its C++ twin, `tick1 dump corridor`. Both print, per step, Kurt's arena, the second arena, the solid list, his feet, and the wall he ran into.
  - Pinned `golden/L7_corridor_middle.txt` (800 steps down the middle of CDANT_1's north leg) and added a note to `docs/OPEN_ITEMS.md`.
  - No behaviour change.
- **Why:** to find out whether DANT_1 staying solid and blocking the corridor is the C#'s behaviour or a bug in the port's second-arena logic.
- **Evidence:**
  - The C# and C++ output is byte-identical over 800 steps, and over the harness's 1,400-step route.
  - Breaking the door-close release makes the golden fail.
  - The divergence happens earlier, at the door. X7DOOR starts locked. In the C# a locked door is solid (SolidsWithin, Solids.cs), so Kurt stops at y=478.4. The C++ has no Kurt-vs-object collision, so he walks through. The door never closes behind him, DANT_1 is never released, and its triangle 60 then blocks the middle of the corridor.
  - The fix is package #3 (solids, in flight). The probe's Kurt is let through by clearing the door's locked bit at step 40, so this golden must stay identical after #3.
- **Commit:** 202d811 on the agent's branch, cherry-picked here.

### HUD pickup messages and twister ribbons
- **What:**
  - Ported `Hud/Messages.cs` to `game/messages.{h,cpp}`: a fixed queue with no heap use after load, drawn last by `HudView` on both frontends.
  - `Inventory.PickedUp` became `Kurt::PickupHook`, a plain function pointer.
  - `ScriptRuntime.Messages` became `ScriptRuntime::hudMessages`.
  - Ported `Ribbon.cs` `Triangles` and `ScaleOf` to `Ribbon::triangles`. `EffectsView` draws each ribbon with the WMIBTEX texture in one draw call (`AddRibbon`).
- **Why:** parity with the C# (`Hud/Messages.cs`, `Viewer.cs:245/249/710`, `Scripts/Ribbon.cs`, `Objects/EffectsView.cs` `AddRibbon`). These were the two pieces `bef19e1` left open, under the owner's 2026-11-20 direction to port all gameplay.
- **Evidence:**
  - `items_probe hud|ribbon` produces `golden/L8_hud_queue.txt`, `golden/L7_hud_collect.txt` and `golden/L8_ribbon_tornado.txt`, and `tick1 dump hud|ribbon` matches all three byte for byte. The eleven items goldens are unchanged.
  - Breaking the code fails them: the queue time not doubled, no small font, the pickup message pushed unzoomed, ScaleOf's divisor changed, the ribbon's last segment on the wrong texture row.
  - On merge, the full set of checks was re-run on the main branch.
- **Commit:** 74d9b8f on the agent's branch, cherry-picked here.
- **Merge fix:** the corridor dump in `tick1.cpp` (d02e8ca) still called `parseItemsSchedule` with three arguments, but this port added a fourth (pushes). The dump now passes it and refuses a schedule that uses it.
- **Still open:** the town-flattened message (FlattenTown). Watch the 3DS `main()` stack, which grew about 540 bytes.

### Pause menu: sliders, choices, five look dials and a 30 fps cap
- **What:** `EnhancedMenu` gained t2k-style toggle, slider and choice items, bound to config fields in one table (no templates). The list scrolls: 20 rows, 12 visible.
  - **Five dials,** each a percent of today's value, default 100. Each scales a number the 3DS renderer already uploads.
    - haze density
    - glow strength
    - shadow darkness
    - exposure
    - tint saturation
  - **Shadow map choices:** its size, and how often it refreshes.
  - **30 FPS CAP toggle,** off by default. It uses `C3D_FrameRate(30)`, citro3d's own pacing, with no extra vblank waits. Gameplay keeps its speed because the fixed-step loop runs two steps per frame.
  - **Edge smoothing** stays on/off (owner: t2k's 2x1 only).
- **Why:**
  - The owner's dial-in workflow from t2k: tune live on hardware, fix the defaults, then cut what hurts.
  - The 30 fps cap: the owner wanted it "if it is part of the toggles and the change is meaningful".
  - Merged now, ahead of the gameplay ports: it touches none of their files, so waiting would only invite conflicts.
- **Evidence:**
  - `tests/formats`: sliders step and clamp, choices wrap, the list scrolls, the config round-trips and clamps, and every glyph the menu draws exists in the font.
  - PicaMatrix: with every dial at 100 the output is byte-identical, and each dial moves only its own number.
  - `gates_frames` is unchanged, so the default look is unchanged.
  - No hardware run yet. Owner checks are listed in the agent's report: the menu fits, each dial moves its effect live, and the cap holds a steady 33.3 ms.
- **Commit:** 5e8d9c9 on the agent's branch, cherry-picked here.

### Package 1: the end of a level
- **What:** ported the end of a level from the C#, operation for operation:
  - opcode 131 (`special_event`): the <= 50 arm, `EndTheLevel`, and `EndLevel.cs` whole (`mdk_core/src/scripts/end_level.{h,cpp}`), updated at its RunTick position; its `Finished` is the runtime's `levelEnded()` latch (the C#'s `LevelEnded`);
  - Kurt's `Frozen`, `Rising` and `Pose` (K_TAKEOF, K_FLOATC), and the follow camera's rising;
  - the torn arena and its flying pieces on Linux and the 3DS, through the existing arena and effects draws;
  - both frontends log the end and leave 0.5 s after it with the exit reason "level ended", at a marked hook for package 2;
  - Linux `--event=N` and the 3DS harness `EVENT=N`, the C#'s `--event` test option.
  - The arms above 50 (cutscenes, Gunter, the end of the game) are package 13: still counted as unimplemented, with the script's control flow the C#'s.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Every retail level ends through this opcode, so until now no level could be finished (L3-L8).
- **Evidence:**
  - The C# probe `tests/scripts/end_probe` and `tick1 dump end` are byte-identical on four goldens: `L3_end_level` (Kurt firing and turning, then frozen with keys held; a second special_event ignored), `L7_end_level` (665 pieces), `L7_end_air` (frozen mid-fall, the air pitch held at 0), `L8_end_level` (value 50). `vm_tests` pins the dispatch.
  - The goldens bite: no Frozen branch fails all four; no Rising hold fails `L7_end_air`; no LevelOver guard fails `L3_end_level`; an unfused piece rotation fails all of them.
  - `tests/formats` `ATornArenaIsRewrittenEveryFrameWithItsTrianglesCollapsed` pins the torn arena's mesh (the dynamic swap, a rewrite every drawn frame, the collapsed corners); leaving one corner uncollapsed fails it.
  - Linux headless, level 3, `--event=1`: the end starts at frame 60, LevelEnded at 459, exit "level ended" at 489; captures show the torn arena, Kurt floating and the white-out.
  - Not pinned: the camera's clearance skip while frozen (no golden reaches a blocked view). Open items in `docs/OPEN_ITEMS.md`.
- **Commit:** 22a74e0 on the agent's branch, cherry-picked onto the main branch after the HUD messages and the menu dials. Merge fixes: two additive conflicts, the tick1 includes and this ledger, with both sides kept. The end dump's `parseItemsSchedule` call now passes d7e91e4's fourth argument (pushes) and refuses a schedule that uses it.

### Combat and hazard opcodes (PORT_GAPS package 4)
- **What:** ported, operation for operation, the six opcodes that fell to the VM's default case, and the consumer of a seventh's flag:
  - 158 `touch_damage` (ScriptVm.cs:1528) over the new `ScriptRuntime::touchDamage` (ScriptRuntime.cs:2758, `mdk_core/src/scripts/hazards.cpp`): Kurt hurt once per visible part touching him, the other objects' hit and damage, death on hit, the branch on hit.
  - 159 `spawn_box` (ScriptVm.cs:1024) over `ScriptRuntime::spawnBox` and its box models (ScriptRuntime.cs:1593-1647). `EffectsView` now draws the boxes' FIRE/PULSE sprites, as EffectsView.cs:66-76 does, on both frontends.
  - 167 `move_to_bomb` (ScriptVm.cs:885), drawing the game's random for the aside where the C# does.
  - 172 `explosion`, 178 `explosion_damage` (a counted blast) and 184 `explode` (an uncounted blast, then the kill) (ScriptVm.cs:1544-1572), with `ScriptVm.Point` (op172_position).
  - 164's flag now has its consumer, `ObjectMotion.UpdatePathSpeed` (ObjectMotion.cs:189), in `motionPath`. The path push it needs (`FlagPathPushes`, ObjectMotion.cs:309-310: the path drives Push instead of the position) was also missing, so it is ported with it: LEVEL4's snowboarders ride their paths that way.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Decoding every reachable script of LEVEL3-8 counts 158 ×68, 167 ×84, 184 ×38, 178 ×36, 172 ×32, 159 ×15. Without them nothing hurt Kurt by contact, objects that should explode kept running their scripts, explosions did no damage, aliens ignored the bomb, and the fire/pulse hazards were missing.
- **Evidence:**
  - The C# probe `tests/scripts/hazards_probe` (the items probe plus `tp:` teleport, `run:` — a spawn that enters the level's own bytecode at an opcode — and `watch:`) and its twin `tick1 dump hazards` print the same bytes for nine goldens, `tests/scripts/golden/L*_hazards_*.txt`: L6 bomb (167), L5 touch (158 on Kurt), L8 bang (184), L8 kill (184's uncounted kill), L4 snow (164 and the path push), L4 blast (178's counted kill, a BIGBOLT's 158, XC's FIRE boxes), L4 touch (158's branch on hit), L3 boxes (159 modes 0 and 2, 172 mode 0) and L8 points (172 at a model's reference point). Every existing golden is unchanged.
  - Breaking the code fails them; 14 of 15 mutants are caught: no Kurt hurt (L5_touch), no object damage and never dies on hit (L4_blast), no branch on hit (L4_touch), 184 counted and 184 without its kill (L8_kill, L8_bang), 172 mode 3 at the position and no explosion (L8_points, L3_boxes), 178 uncounted (L4_blast), 159 mode 2 ignored (L3_boxes), 167 without its random draw (L6_bomb), half the path-speed easing and no path push (L4_snow), a full-size box model (L3_boxes, L4_blast). The one survivor, touch_damage's untouchable mask, is recorded in `docs/OPEN_ITEMS.md` with why no retail object can show it.
  - `docs/OPCODE_COVERAGE.md`: the six move to ported (C# 238, C++ 234 with package 1's 131, remaining 28, 114, 130, 224), and its stale partial entries are fixed after checking the code: 16/56, 165/166 and 215 are complete; 81/195 stay partial for the sniper rounds alone.
- **Commit:** the agent branch's commit, rebased onto 9853f81 (its hash is in the agent's report). Merge fixes: `effects_view.cpp` keeps package 1's `addEndPieces` and this batch's `queueSprite`; the build lists keep both `end_level.cpp` and `hazards.cpp`; the hazards schedule passes `parseItemsSchedule`'s fourth argument (d7e91e4) and refuses a `push:` token, which the hazards probe has no HUD for; 131 joins the partial table (its arms above 50 are package 13).

### The stream's simulation (package #18a): Flight, StreamTube, TubeBasis, WatcomRandom
- **What:**
  - Ported `src/Mdk.Game/Stream/{WatcomRandom,TubeBasis,StreamTube,Flight}.cs` to `mdk_core/src/stream/` (`watcom_random.h`, `tube_basis.{h,cpp}`, `stream_tube.{h,cpp}`, `stream_flight.{h,cpp}`), operation for operation and in the C#'s tick order. The tube's per-ring arrays are fixed (no per-frame allocation); the events and sounds are fixed lists.
  - `StreamRun` builds the generator, the tube and the flight in StreamScreen's order; `streamIndexOf`/`streamKindOf` are StreamScreen's index clamp and Gunter test. The seed is a parameter: `WatcomRandom::kDefaultSeed` (1) for a stream started directly, the tick count otherwise.
  - Not ported here: StreamScreen and StreamView (package #18b).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. The stream sits between every level and the statistics, and after LEVEL8 it carries Kurt's health into LEVEL5 (or ends the game).
- **Evidence:**
  - `tests/scripts/stream_probe` runs the C# simulation (its four files compiled straight from `src/`) with fixed seeds and scripted steering. It prints every float as its IEEE bits, every step: Kurt, the camera, the fade, the background, the bonus or Gunter, Bones, the sprites, the events and sounds, and the generator's state. It also prints each new ring (origin, basis, a hash of its points, its segment's colours and a hash of its planes), the walk's angles, radius and shade, each spawn, and every 15 steps the transforms, the animation frames and a hash of `AddTriangles`/`Rgba` over the drawn tube.
  - `tick1 dump stream|streamrand` (tests/scripts/stream_dump.cpp) matches all seven goldens byte for byte: `stream_rand` (four seeds), `stream_L7_weave` (41 wall hits to 1 health, rescue), `stream_L7_bonus` (the health bonus, Bones at segment 177, 150 health out), `stream_L8_planet` (Gunter, straightening, the planet, Survived), `stream_L8_death` (Hard, Died), `stream_L3_rescue` (1 health), `stream_L6_stop` (Esc). They run in tick1's case list.
  - They bite. An unfused Vector3.Lerp fails all six flights (`.NET 10` lowers Lerp to a fused multiply-add on this host: 200000 of 200000 cases; the port uses `std::fma`). Damping the walk by the double 0.8 instead of the float 0.8f fails bonus and planet. Wall damage without its random draw fails four. A rand increment off by one fails all seven.
  - `otherFrame`'s `(int)Frame % FrameCount` is `(int)fmod(Frame, FrameCount)`, which is equal for a non-negative frame, so there is no runtime integer divide (R11). The libm trig sites carry R6 pins (glibc matches .NET's MathF/Math bit for bit, 20000 cases).
- **Commit:** this entry's commit.
- **Still open (#18b):** see `docs/OPEN_ITEMS.md`, "The stream's screen".

### Sniper mode: the scope and the mode (gap package #5)
- **What:** Kurt can enter and leave sniper mode, ported operation for operation from the C#.
  - `Kurt.Sniper.cs` -> `game/player_sniper.cpp` plus `Player::sniperMove` in `player.cpp`: the sniper key, entering (on a floor, alive, not knocked down or throwing), leaving (the key with SNIPEROFF; death, falling and `StopFiring` silently), the sidestep at a quarter speed, the BREATH/ZOOM loops, SNIPRELD/SNIPERSHOT, and the mouse look through the scope.
  - `Scope.cs` -> `game/scope.{h,cpp}`: the look, the zoom (keys and wheel), the clip of 3, the ammo keys, the eye and line of sight, and `ToScreen`/`Locks`/`LockLimit` for the target lock.
  - `Inventory.SelectAmmo`/`UseAmmo`/`NextAmmo` -> `Kurt`.
  - `FollowCamera.SniperView`/`CameraMath.ScopeView`/`ScopeProjection`/`UpOf` -> `follow_camera` (`buildSniperCamera`); the follow camera's clearance and mouse look skip a sniping Kurt.
  - `kKeyZoomIn`/`kKeyZoomOut` after `kKeySniper` (walk script `zoomin`/`zoomout`); the 3DS writes them `none`; Linux binds the C#'s Page Up/=, Page Down/- and the right mouse button.
  - Seams: `Player::setSniperHooks` for #6's `FireSniper`, `Scope::zoomLimit` and the lock helpers for #6's `UpdateSniperTarget`, `buildSniperCamera` and the public scope state for #7.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Every level has sniper-hit checks (`if_hit_weapon 0`); this package lets Kurt into the scope, and #6 (the rounds) builds on it to reach those targets.
- **Evidence:**
  - The C# probe `tests/scripts/sniper_probe` (Kurt alone, one schedule, levels 3 and 7: enter, look down, sidestep, zoom by keys and wheel, fire a strike round until the clip falls back to bullets, fire bullets, look up, turn, zoom out, the ammo keys, homing rounds until they run out, leave, a refused entry in the air) gives `golden/L3_sniper.txt` and `golden/L7_sniper.txt`; `tick1 dump sniper` matches both byte for byte, every float as its bits, the scope view's view-projection and projection included.
  - Two System.Numerics facts were measured on the way: `Vector3.Dot` is unfused (an fmaf chain is one ULP off the view's translation at L3 step 60), and `CreatePerspectiveOffCenter` multiplies by the reciprocals (dividing is one ULP off its M32).
  - Breaking the code fails them: `NextAmmo` stopping on an empty type (at the first ammo key, step 390), the eye's forward shift scaled by one ULP (from step 50), SNIPEROFF played on the silent exits instead of the key's (L7 step 540), the projection divided instead of reciprocal-multiplied (step 1), the fmaf-chain dot (step 60). The shot gap does not bite: at 60 Hz it never binds (OPEN_ITEMS).
  - No existing golden changed.
- **Commit:** see the git log ("Sniper mode: the scope and the mode").
- **Still open:** the rounds (#6), the frontends' scope view, overlay and listener (#7), the 3DS zoom buttons (owner), the beta helmet, the saves' clip fields.

### The fall before a level: the simulation (gap package 17a)
- **What:**
  - Ported `Fall/FallSim.cs` with its partials `FallSim.Missiles.cs`, `FallSim.Pickups.cs` and `FallSim.Radar.cs` to `mdk_core/src/fall/fall_sim.{h,cpp}`, and `Fall/FallMissile.cs` to `fall/fall_missile.{h,cpp}`. They are ported operation for operation, in the C#'s tick order. The parts are: the intro in space, steering and the pull back to the centre, the camera and its braking, the radars, the missiles and their hits, the explosions, the pickups on their chutes, Bones, the palette effects, and the end (Landed or GameOver).
  - The C# `Sound`/`Message` events became `FallSim::Hooks`, which are function pointers. The input is `FallSim::Input`: steering x/y (−1/0/1) and skip. The seeded `System.Random` is `mdk::Random`. Every place where the C# draws twice inside one call's arguments has those draws put in order explicitly.
  - The fall's inventory is a `Kurt`. Its health makes the round trip the way `Kurt.Collect` does. `Kurt::setDifficulty` is new, and is the C#'s `Inventory.Difficulty = setup.Difficulty`.
  - The handoff to the level is two calls. `FallSim::carry(FallCarry*)` is `FallScreen.Next` on Landed. `fall::carryIntoLevel(carry, Kurt*)` is `Viewer.CarryFromFall`: it collects the pickups again with no messages, then sets the health.
  - `fall::fallSetup(bni, level, difficulty, Setup*)` is the setup `FallScreen` builds: the clamped index, `FALLPU_n`, and the KURTANIM, KURT_HIT and BONESANM animations.
  - The view's parts are package 17b and are not here.
- **Why:** the owner's 2026-11-20 direction to port all the gameplay from the C#. The fall is the skydive before LEVEL7/6/3/4/8. It decides the health Kurt starts each of those levels with, and the pickups he carries into it. Until now the C++ had only the data parser (`formats/fall3d.cpp`), and the flow carried nothing (`game_flow.cpp`, `play()`).
- **Evidence:**
  - A new C# probe, `tests/scripts/fall_probe`, is built against the C# FallSim. It wrote `golden/L6_skydive_chase.txt`, `L8_skydive_hard.txt`, `L3_skydive_slow.txt` and `L7_skydive_skip.txt`. `tick1 dump skydive` matches all four byte for byte. They cover:
    - three pickups taken and carried into the level's inventory;
    - Bones, and a hard-mode death ending in GameOver with no carry;
    - 0.15 s frames clamped to three ticks a step, through the 30-33 s pull-back and fade;
    - the FALL_T1 message and Esc.
  - Each step prints an FNV-1a hash of all the public state, so a single-ULP drift fails. The full state prints every 10th step and on every event.
  - Beyond the goldens, 36 more probe-vs-C++ runs matched byte for byte, over every level (5 clamps to 8's fall), difficulty, a negative seed, 0.021 s frames and the full mode.
  - Breaking the code fails the goldens:
    - the pickup's x and y draws swapped: all four fail at the first P_FALL;
    - `carryIntoLevel` without its health: L6 and L3 fail on the `level` line;
    - the missile's homing pull at 0.21: all four fail.
  - There are no opcode changes, so `docs/OPCODE_COVERAGE.md` is unchanged.
- **Commit:** 48f570a on the agent's branch (on e0d79d4), cherry-picked onto the main branch after sniper mode (9fb8235); the only conflict was this ledger ("The fall before a level: the simulation").

### Package 2: the next level
- **What:** after a level's end, play goes on into the next level, as the C#'s `Game` does:
  - `GameFlow::skipScreen` / `skipUnported` (`mdk_core/src/game/game_flow.{h,cpp}`): the screens this port lacks are skipped the way the C# skips them. Stream: `Flight.Stop`, health kept, the menu below 1. Statistics: `StatsScreen.EndPhase` moves the level on. Fall: `FallSim.Skip` gives a carry of 100 and no pickups. Save prompt: closed. Each one is logged as "flow: skipped X (package #N not ported)".
  - Both frontends report the level (`runtime->stats`, Kurt's health), take `Event::LevelEnded`, skip, and load the level the flow names, in the C#'s order 7, 6, 3, 4, 8, 5. A level is entered at `flow.levelHealth()`: 100 after a skipped fall, LEVEL8's end health into LEVEL5. The menu after LEVEL5 ends the run.
  - A level loop in `mdk_linux/src/main.cpp` and `mdk_3ds/src/main_3ds.cpp`. The body is not re-indented, to keep the diff mergeable. The teardown runs between frames, in this order: Kurt's pack read settled (`KurtSprite::settleStream`), the music, the DSP path closed while the bank lives, the runtime, the pose caches, the arena views; then the level block's objects in reverse order; then `mdk_render_release` of the level's scope, newest first; then two empty frames on the 3DS (four on Linux), so the deferred frees land before the next level allocates.
  - The 3DS backend's `mdk_render_mark/release` was a no-op. It now keeps a creation log like the Vulkan one, skipping the renderer's own canvas mesh and white texture, and it reuses released palette and mesh slots. The Vulkan backend now frees a released texture's index copy.
  - The C#'s test options are the first level's only (Game.cs:487): `--event`, `--at`, and the 3DS `EVENT=` / `AT=`. `--event-every-level` (Linux) and `EVENT_EVERY=1` (3DS) repeat the event in every level. `--replay-level` (Linux) reloads the level that ended, as a leak test.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Before this, finishing a level stopped the game.
- **Evidence:**
  - `golden/flow_next_level.txt` is the C# probe `tests/scripts/flow_probe`'s output: the real `Flight`, `FallSim`, `LevelFlow` and `GameState`, for 7 levels × 4 end healths. `vm_tests dump-flow` matches it byte for byte. `flow_tests` also pins `skipUnported`'s trail.
  - The goldens bite. A fall carry of 99 fails the golden and the trail test. A statistics page that does not advance the level fails both.
  - `tests/scripts/level_chain_test.sh` runs headless on DISPLAY :99 with lavapipe. Level 3 chains to 4, 8 and 5, then exits at the menu, with every skipped screen logged.
  - The chained frame 600 (level 4) and frame 1100 (level 8) are byte-identical to direct `--level=4` and `--level=8` runs at their own frames 111 and 122.
  - Four level-3 teardowns leave the heap at 67.43, 67.47, 67.48 and 67.48 MB, with 42 fds and the renderer log at 0 each time.
  - Without `mdk_render_release`, the test fails: the renderer log climbs by 95 a level and the heap by 2 MB a level.
  - 3DS: the release and harness builds compile. No emulator run here; the parent runs it.
- **Commit:** this entry's commit.

### Owner un-cuts save/load and the menus and screens
- **What:** packages #19 and #20 in `docs/PORT_GAPS.md` are back in scope.
  - #19: save and load, the snapshot, LASTGAME, the save prompt.
  - #20: the main menu, briefings, the statistics screen and slideshow, the end movies, intro and loading screens, and settings (difficulty, gore).
  - The owner's 2026-11-05 directive had cut both.
- **Why:** the owner, 2026-11-20, asked whether "port everything" includes them: "yes I want them back".
- **Plan:**
  - Both start once #2 (the level-to-level flow) lands, because they hang off its screens.
  - #20 splits into three agents: menus/UI/settings, the statistics screen and slideshow, and the movies (the FLC/MVE parsers already exist).
  - `docs/OWNER_DIRECTIVE_2026-11-05.md` is not edited. This entry records the reversal.
- **Commit:** lands with the next merge.

### Package #3: solid objects, platforms, lifts and the keeper; the VM default case
- **What:** ported from the C#, operation for operation:
  - `Collision/Solids.cs` (Walk, Platform, Touching) as `game/solids.{h,cpp}`; `ArenaSpace.Move(..., solids)` and `ArenaSpace.Touching` as a delimited block in `game/arena_space`.
  - Kurt's half in `game/player`: `Nearby`, `FindPlatform`, the platform landing in `FallMove` (`Platform`, 0.05 lift), `Contact`/`TakeContacts`, `UpdateTouched` (also in `UpdateSpecial`), `Shove` against the objects, `Carry` (the transform measured on .NET 10: one rounded product, then one fused multiply-add), and all of `Kurt.Keeper.cs` (CheckKeeper, KeptPlatform, KeepOn, StayOnKeeper, the kept Kurt not walking, the teleport letting go).
  - The runtime's half in the new `scripts/platforms.cpp`: `SolidsWithin`, `MdkObject.Footing`, `GetKurtPlatform`, `KeeperAt`, `KurtTouchesGroups` (called after UpdateArenas, as the C#), the object loop's Carry, and `ClipView`, wired into `FollowCamera` and both frontends (Viewer.cs:237).
  - VM: opcode 114 (`if_player_on_me`), 209's platform half, and the default case: an unhandled opcode with a branch action now takes it as false (`ScriptVm.cs:1799`), so a GosubElse calls its else-target.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Before this, Kurt walked through doors and object walls, fell through lifts, lifts waiting on opcode 114 never moved and floor triggers never fired (L3, L4, L6, L7, L8).
- **Evidence:** C# probe `tests/scripts/platform_probe` and `tick1 dump platforms`, byte for byte:
  - `L3_plat_keeper` (700 steps): the empty hover ship waits on 114 (false while Kurt stands beside it), Kurt lands on it, 114 turns true, it keeps him and flies him through HMO_9, turning him with it.
  - `L7_plat_tank` (300): carried on the tank's turret. `L6_plat_gun` (600; it stopped at 66 until package #4's combat opcodes landed, and now agrees to step 1200): kept by the flying gun.
  - `L7_plat_door` (300) and `L7_corridor_locked` (the corridor probe without its unlock): the locked X7DOOR stops Kurt at y = 478.4, he slides along it, and it clips the camera's sight. `L7_corridor_middle` is unchanged.
  - `L4_plat_trigger` (60): landing on MEAT_1's hatch hits its group (hit type -11), it opens, he falls through.
  - `vm_tests`: `IfPlayerOnMeIsFalseWithoutAPlatform`, `UnhandledGosubElseCallsTheElseTarget` (opcode 225, in neither VM).
  - Every existing golden passes unchanged.
  - The goldens bite. Each of these breaks fails the named goldens: 114 always false (keeper, gun); no KurtTouchesGroups (trigger); no Carry (keeper, tank, gun); no object pass in the move (corridor_locked, door); the old default case (the vm_test); no ClipView (door); no StayOnKeeper (keeper, gun). Not pinned: Carry's fused-vs-unfused rounding (no golden turns a carried, unkept Kurt).
- **Still open:** the ride parts of the same code (package #9); the slide branch of FallMove (#8); the upstream C#'s later triangle-platform and kept-in-air changes; Old-3DS cost unmeasured. All in `docs/OPEN_ITEMS.md`.
- **Commit:** this entry.

### Sniper rounds (gap package #6): the rounds, the lock, the mortar puzzle
- **What:** a sniper shot now flies and hits, ported operation for operation from the C#.
  - `Scripts/SniperRounds.cs` -> `scripts/sniper_rounds.{h,cpp}`: the three slots and the five round types (bullet, homing, grenade, homing grenade, mortar), straight flight tested against the objects (world box, then the pose's faces in model space) and the arena, homing (`Steer`), the mortar's drag, gravity, bounces and box sweep, `bomb_follow_path`'s guided flight, `HitObject` (hit event, hit type = the round's type, hit direction = its yaw, shot part/point, 8 damage under 65000, sparks, the kill), the explosions (two `Items.Blast`es, the effect, EXPLODE), the round camera and the round models' state.
  - `ScriptRuntime.UpdateSniperTarget`, `FireSniper` and `Sweep` -> ScriptRuntime members (in `sniper_rounds.cpp`); `runTick` updates the rounds after the debris and the lock after the end of the level, where the C# does; the runtime binds `Player::setSniperHooks` and unbinds it in its destructor.
  - Opcode 28 (`bomb_follow_path`) -> `script_vm.cpp`.
  - System.Numerics' `Matrix4x4.Invert` twin moved from `mdk_linux/src/render/` to `mdk_core/src/util/` so the rounds' face test can use it.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Every level has sniper-hit checks (`if_hit_weapon 0`), the homing and mortar rounds reach targets the chain gun cannot, and LEVEL7's DANT_6 puzzle (groups 10-13) is only solvable with a guided mortar round.
- **Evidence:**
  - The C# probe `tests/scripts/rounds_probe` (Kurt and the runtime at 1/60 s; enter the scope, aim by yaw/pitch bits, fire, give ammo, teleport, set a target's health) gives `golden/L8_rounds_ship.txt` (bullets on XBSHIP's faces, the lock, a homing round, a grenade, a homing grenade), `golden/L8_rounds_kill.txt` (a bullet kill, then a wall shot) and `golden/L7_rounds_mortar.txt` (a mortar on DANT_6's group 12, opcode 28's path 109157 to the blast, then a bouncing mortar); `tick1 dump rounds` matches all three byte for byte, every float as its bits.
  - Breaking the code fails them: the homing yaw acceleration 540 -> 541 (L8_rounds_ship line 522), opcode 28 a no-op (L7_rounds_mortar line 312), the hit type written as 0 (L8_rounds_ship line 583), the mortar bounce 1.75 -> 1.5 (L7_rounds_mortar line 168), the vector dot fused (L8_rounds_kill line 49). The kill's explosion facing does not bite (the killed XG has a death script; OPEN_ITEMS).
  - No existing golden changed: the full `tick1` suite passes with the hooks bound.
- **Commit:** see the git log ("Sniper rounds").
- **Still open:** the strike arm (#14), drawing the round models and the round cameras (#7), the wall's bullet hole (#16); see OPEN_ITEMS.

### Kurt in updrafts, the slide and the wind (PORT_GAPS package 8)
- **What:** ported, operation for operation:
  - `Kurt.Updraft.cs` into `Player` (`updateUpdraft`, called where the C# calls it: after the floor/air branch in `updateVertical` and in `updateDeath`): inside a fan's box the fan sets his vertical speed and opens his chute (CHUTEOUT, the FAN loop); out of every fan he rises at most 40 u/s, except while knocked down. `updateAir` no longer closes the chute while a fan holds him.
  - `Kurt.Slide.cs` into `Player` (`startSlide`, `enterArena`, `stopSlide`, `slideAccel`, `updateSlide` and its helpers), taking the step where the C# does (`Kurt.cs:185`, ahead of the Hang/HardLand branch); FallMove's Sliding branch (`Kurt.cs:540`); `CameraRoll::slide` (CameraRoll.cs:54). The slide's heading is libm (the C#'s `MathF`), pinned R6.
  - `ScriptRuntime::kurtUpdraft` (his arena's fans, else the second arena's), `fanSpark` (the fans' still fire spark, now bound: `Fans.Spark = FanSpark`) and `windZone`, with opcode 224 (`ScriptVm.cs:1166`), in the new `mdk_core/src/scripts/updraft_wind.cpp`; `Kurt.EnterArena()` at the arena crossing (`ScriptRuntime.cs:926`).
  - The 3DS frontend now loads Kurt's level animations (K_SLIP, K_SLIDE, K_FSLIDE, K_BSLIDE, K_SURF, K_SURFJ) from the SNI archives as Linux already did, so a sliding Kurt has frames there and the Player's frame counts match.
  - The debris half package 4 asked about was already ported (`Debris::move`'s updraft); what was missing was the spark the fans let out, now bound. There is no crouch-slide in the C#: the slide is the wind tunnels'.
  - On package 3's solids: `slideMove` moves against the arena and the solid objects nearby through `nearby`/`contact`, and the slide step runs `updateTouched`, exactly as `Kurt.Slide.cs` does.
  - Sniper mode's `canSnipe` (package 5) now refuses while sliding (`Kurt.Sniper.cs:61`'s `!Sliding`, which package 5 took as true while the slide was missing); the slide takes the step after the sniper's (`UpdateSniper(...) || UpdateSlide(...)`).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Fans are in every level (opcode 142 ×23) and gate vertical routes (LEVEL3's CHMO_6 shaft into HMO_8, LEVEL6's COLYM_7 shaft into OLYM_8); LEVEL6's wind tunnels (opcode 224 ×9) are its route down. Without this the fans lifted nothing but sparks that did not exist and LEVEL6's tunnels were walked, not slid.
- **Evidence:**
  - The C# probe `tests/scripts/wind_probe` and its twin `tick1 dump wind` (Kurt's state, feet, yaw, vertical speed, floor/chute/updraft/slide flags, the slide's velocity, cap and counters, the roll, the fans and their wobble, the debris sums, the voices) match byte for byte on six goldens: `L3_wind_shaft` (rise through CHMO_6 into HMO_8 on the second arena's fan, hover, drift out), `L8_wind_fan` (GUNT_3, strafing out mid-rise at the 40 u/s cap), `L6_wind_tunnel` (COLYM_1: slip, slide, fast, brake, turn, air), `L6_wind_arena` (COLYM_5 into OLYM_6: EnterArena's 15 ticks, fall, land), `L6_wind_fan` (COLYM_7: the wind slides him to the fan, wind off, the fan lifts him into OLYM_8), `L6_wind_wall` (COLYM_2: SlideMove's wall turn).
  - Package 4's two fan-dependent hazards scenarios are re-pinned against its own probe: `L4_hazards_fan` (MEAT_10's XBN_BOMBs) and `L6_hazards_balls` (OLYM_2, COLYM_2's fan as the second arena). Its third, the GUNT_2 explode beside a victim, is NOT a fan divergence (GUNT_2 has no fan) and stays open in `docs/OPEN_ITEMS.md`.
  - .NET 10's `float.Lerp` is fused on this host (200000 of 200000 random cases equal `MathF.FusedMultiplyAdd(a, 1 - t, b * t)`), so `CameraRoll::slide` uses `fmaf`; the unfused spelling put the tunnel's roll a 4th-decimal unit off at step 205.
  - The goldens bite; every mutant is caught: no second-arena fallback (L3_wind_shaft, L6_wind_fan), no 40 u/s exit cap (L8_wind_fan), fan sparks unbound (four wind goldens and both re-pinned hazards goldens), no EnterArena (L6_wind_arena), no FallMove Sliding branch (three L6 goldens), the chute closing in an updraft (three fan goldens), an unfused Lerp (L6_wind_tunnel), wind_zone off ignored (L6_wind_fan), the wall turn dropped (L6_wind_wall).
  - `vm_tests` `SlideEndsInTheAirAndAtRest` pins the two endings no retail route reaches within a golden (20 air ticks, at rest on a floor) and a dead Kurt's slide.
  - Gates: `make -C mdk_3ds`, `tests/formats`, the Linux build, `make -C tests/scripts test` and `tools/check.sh` (see the commit). No emulator or hardware run (the parent runs Mandarine).
- **Commit:** this entry's commit.
- **Still open:** `docs/OPEN_ITEMS.md`, "Kurt in updrafts, the slide and the wind".

### Package 20a: the menus, the briefing and the settings
- **What:** the C#'s main menu, its options, the pause menu, the settings file and the briefing, ported operation for operation, on both frontends.
  - `game/menu_items.{h,cpp}` ports `Menu/MenuItems.cs`: the rows (36 high from y 5, smaller and the small font past 9 items), the 65 % items growing at 2.1 a second, Up/Down/Left/Right/Accept/Esc, the held-key repeat (0.4 s, then 0.06 s), the options pages. The C#'s lambdas are action ids the owner acts on where the C# would invoke them (`handle`, the owner, `grow` is `Update`'s order). The options pages are filtered per host as the C# filters them per platform (`DisplayMenu.Items`): the frontends show Graphics (Gore), Audio (three volumes, the music filter) and Game (Difficulty); `Host::Oracle` lists the C#'s eight desktop pages for the golden.
  - `game/main_menu.{h,cpp}` ports `MainMenu.cs`: Continue, New Game, Level: n, Saved Game, Beta Levels, Options, Quit; "Really Quit?"; New Game is `GameState.NewGame(index)` then `Event::Briefing`. The saves are #19's: `menu::MenuSaves` is three null hooks (list, peek, load) that read as an empty folder, which is the C#'s menu on a fresh user folder.
  - `game/pause_menu.{h,cpp}` ports `PauseMenu.cs` (Resume, Options, Main menu, Quit over the dimmed game). Linux shows it on Esc, as the C#. On the 3DS the owner's START menu (`game/enhanced_menu.{h,cpp}`) keeps every row and gains the C# pause menu's two missing ones, OPTIONS and MAIN MENU, just above QUIT; OPTIONS opens `PauseMenu::openOptions` (the same pages), MAIN MENU leaves the level for the menu.
  - `game/game_settings.{h,cpp}` ports `Flow/Settings.cs` whole: every field, `Parse`/`Set` with .NET's parsers' rules, `Format` in the C#'s order and spelling (shortest round-trip floats), `Apply`'s audio half. Linux reads and writes the C#'s `settings.cfg` in `$MDK_USER_DIR` (or `./`); the 3DS keeps the game's lines (volumes, music filter, difficulty, gore) in `sdmc:/3ds/mdk/config.ini` after the toggles. Each level applies them as the C# Viewer does: `Kurt::setDifficulty` (the writer `player.h` lacked), `ScriptRuntime::option` from gore, the volumes on the runtime's mixer (the pause menu's changes reach it live).
  - `game/briefing.{h,cpp}` ports StatsScreen's Briefing page and `Typesetter.cs`: L<n>_MAP fading in, BRIEF<n> typed at 15 a second (60 with Fire/Jump), the cursor, a key to fade out, then `Event::Fall` (skipped: #17b) and the level. `game/screen_view.{h,cpp}` is the C#'s ScreenView (600 x 360 fitted on the canvas) and PalettedImage.
  - The flow: `GameFlow::skipUnported` stops at the Briefing now that it is shown; the Menu and the Briefing are package 0 in the skip log.
  - Linux: `mdk_linux/src/menu_screens.{h,cpp}` runs the menu and the briefing; no `--level` starts at the menu; `--press=Menu.Down@0.5,...` (the C#'s TestPresses, `game/menu_presses.{h,cpp}`) drives them headless; the window reports the C#'s menu keys (`windowTakeMenuKeys`). A level that ends into the menu (after LEVEL5) shows it.
  - 3DS: `mdk_3ds/src/menu_screens_3ds.{h,cpp}`; a release build and a harness build without `LEVEL=` boot into the menu (D-pad, A/START, B); `make AUTOQUIT=.. MENU=...` presses keys in the menus; `CAPTURE=` works there too.
  - Not ported, with cause: MDK12.FLC behind the menu, the slideshow and the INTRO1A splash (#20b/#20c; the C#'s own fallback MDKOPT is drawn), the menus' sounds, the pointer, the typed keys (Y/N, SEETHEWHOLEGAME: #21), the desktop's Display/3D Stereo/Keyboard/Gamepad/Mods pages, the pause menu's quick-save hint (#19).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#, and the un-cut of the menus: before this a run ended at "Menu follows, which this frontend cannot show", nothing chose a level or a difficulty, and `Kurt::difficulty_` had no writer.
- **Evidence:**
  - `tests/scripts/menu_probe` drives the C#'s own MainMenu, MenuItems, PauseMenu, Settings, Typesetter and StatsScreen through a real headless Ui (SDL offscreen, lavapipe) by key schedules at 1/60 s, printing each frame's page, selection, every item's growth, the rows, the events and the settings file. `golden/menu_{settings,typeset,main,pause,briefing}.txt` (91, 55, 559, 113 and 432 lines); `vm_tests dump-menu <section>` prints the same bytes (`PASS MenusMatchTheOracle`).
  - The goldens bite, one mutation at a time: the growth rate 2.17 fails main and pause; volumes wrapping at 90 fail main; `\n` one unit lower fails typeset; typing at 16 a second fails briefing; bools written lower case fail settings and main; NextLevel keeping the top row fails main; Esc always resuming fails pause.
  - Frames: the Linux headless main menu (frame 60), its Game options page and the level-7 briefing mid-typing (frame 240) are BYTE-IDENTICAL (0.000 %, max delta 0) to the C# app's (`--menu --original --wait=..`, the same `--press`) at 1280 x 960, run with MDK12.FLC hidden so the C# draws its MDKOPT fallback too. Pair (C# left, port right): `docs/evidence/2026-11-20-menus/*-pair.png`; the pinned level-3 frame is `docs/frames/2026-11-20-menus.png`.
  - `tests/scripts/menu_frontend_test.sh`: the entry menu, the options' file written and read back, New Game -> briefing -> fall skipped -> level 7 -> Esc -> Main menu -> the menu again, Really Quit? -> Yes, and `--level` still starts in the level. `level_chain_test.sh` now ends at the menu after LEVEL5 ("Level: 6", as the C#'s).
  - 3DS: release and harness builds compile; no emulator run here (the parent's).
- **Commit:** this entry's commit.

### Package 13: the cutscenes and special events 51-93
- **What:** ported the cutscenes from the C#, operation for operation:
  - opcode 131's arms above 50 (`ScriptRuntime::specialEvent`, ScriptRuntime.cs:1009-1077): the dog (52), the end of a cutscene (53, 92), shot 2 (55), Gunter (61), the end of the game (81), the boss intros (91 at L8 GUNT_10, 93 at L7 DANT_10), and 51's cutscene half (the teleport, the strike cutscene, its shot);
  - `StartCutscene`, `EndCutscene`, `FindObjectNamed`, `CutsceneTick` (RunTick's Cutscene branch: which objects run and show, Kurt's `Visible`) and `UpdateCutsceneCamera` (shots 0, 1, 2, 11 and 12); RunTick's object motion became one function, `motionUpdate`, shared by both ticks;
  - `Kurt.Visible` (`Player::visible`, read by `KurtSprite::draw`), and `CutsceneCamera.cs` (`game/cutscene_camera.{h,cpp}`), which both frontends use in the C# Viewer's places;
  - `GameFinished` is the runtime's `gameFinished()` latch: both frontends log it and end the run "game finished", at a hook beside package 2's LEVEL-END HOOK.
  - 51's full-screen strike (`PlayStrikeScene`) is package 14, a marked hook; until it lands 51 alone still counts opcode 131 as unimplemented.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Without this the boss intros (L7, L8), Gunter's scene and the end of the game (L5) did nothing, and the game could not finish.
- **Evidence:**
  - The C# probe `tests/scripts/cutscene_probe` and `tick1 dump cutscene` are byte-identical on seven goldens, each driving the event the way the retail script does (from the controller of Kurt's arena): `L7_cut_boss` (93, 92), `L8_cut_boss` (91, 92), `L5_cut_gunter` (61, 53), `L5_cut_dog` (52, 54 the no-op, 55, 53), `L5_cut_dog_long` (the orbit's 1800-tick ease-in running out), `L5_cut_strike` (51, 53), `L5_cut_end` (81). The camera's yaw, pitch, distance, position and point are compared as bit patterns.
  - The goldens bite: no Cutscene branch in RunTick fails all seven; Kurt always visible fails four; the pickups not hidden fails `L7_cut_boss`; the settled weights swapped fails `L5_cut_dog_long`; the blend never letting go of the point fails `L5_cut_dog_long`; the orbit angle off by 10 degrees fails four; 51 not moving its object fails `L5_cut_strike`.
  - `vm_tests` pins the dispatch (51 counted, 52/53/54/81 not; 81 latches `gameFinished()`) and `CutsceneCamera` (Active from the first shot, the blend, the jump and turn cuts).
  - Linux headless: `--level=5 --at=465,-6,-2263,0 --event=81` ends "game finished" at frame 61; captures of 93, 91, 52 and 61 show each shot (Gunter framed in his).
  - Not pinned: `CutsceneBoss` keeping the stored position (shot 12's point is the stored one); a moving target's shot. The oracle's targets look wrong (the controllers, at the origin) and are ported as they are. Open items in `docs/OPEN_ITEMS.md`.
- **Commit:** see `git log` (the commit that adds this entry).

### Bullet holes (gap package #16): special_130, the last unported VM opcode
- **What:** a sniper round that hits a special_130 object now leaves a hole in that object's texture, ported operation for operation from the C#.
  - `Scripts/BulletHoles.cs` -> `scripts/bullet_holes.{h,cpp}`: `Nearest` (the textured face of the hit part nearest the point -- the C#'s approximation, kept: the original keeps the face its round found), `Weights` (clamped, normalised barycentrics), `Stamp` (the hole centred on the rounded UV, index 0 transparent, wrapping both ways).
  - `ScriptRuntime.StampBulletHole` / `ArenaTexture` -> runtime members in `bullet_holes.cpp`: the hit turned into the model's frame (the runtime's fused `Vector3.Transform`), BHOLE or BHOLE2 by the gore option. Opcode 130 -> `script_vm.cpp`. The retail sites are arena-script loops (`if_hit_part ANY` -> gosub special_130) in L5 MUSE_2/MUSE_5, L6 OLYM_10 (XB2) and L8 GUNT_10 (XGUNTAM). The C#'s rounds stamp nothing on a WALL, so neither does the port: #6's marker in `moveStraight` was a guess, and the oracle says no.
  - The C#'s `TextureStamped` event -> the runtime's `stampedTextures()` list, which both frontends take after each step and pass to the new `SurfaceCache::refresh` (the C#'s `MaterialResolver.Refresh`, Viewer.cs:263) -> `mdk_render_update_texture`; plus a synchronous hook for the golden harness.
  - A stamped texture is pinned (`formats::Texture::pinPixels`): the arena stream would otherwise drop its pixels when Kurt leaves the arena and read the hole-less ones back from the MTO. The C# keeps every texture for the level, so the hole stays there too.
  - The 3DS path: `mdk_render_update_texture` takes the stamped indices into the backend's system-memory source at once (so an eviction comes back with the hole), unlinks the texture's HD-pack copy (the PC drops a changed texture's replacement the same way, the C#'s `Renderer.Changed`), and re-expands the GPU copy at the frame boundary, ONE restamped texture a frame, after `C3D_FrameBegin`'s wait. Why this path: the arena and object textures are palette-indexed sources expanded to 16-bit (or RGBA8) stores, never ETC1 -- ETC1/ETC1A4 is only Kurt's frames and the HD pack -- so re-expanding the one texture is exact and simple; a decal quad would not give the C#'s result (the hole is on the texture, so every object sharing it shows it). The cost is one texture's expansion per hit, deferred and budgeted (owner rule: no main-thread stalls).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. special_130 was the last unported VM opcode (224 landed with package 8): every C# VM case is now dispatched; its effect is cosmetic, on the shot turret, robot and guards of L5, L6 and L8.
- **Evidence:**
  - The C# probe `tests/scripts/holes_probe` (the rounds probe's stepping and schedule, plus `opt:` and `stampall:`; every texture copied at load, each stamp printed as the texture's FNV-1a before/after, the changed rectangle and count) gives `golden/L8_holes_guntam.txt` (two rounds on GUNT_10's XGUNTAM, a miss, then BHOLE2 on all 15 parts' nearest faces, wrapping in x and y) and `golden/L6_holes_xb2.txt` (two misses at OLYM_10's glass, two rounds on XB2, then BHOLE on all 20 parts across four textures); `tick1 dump holes` matches both byte for byte. `holes_pinned` (tick1 suite) drives the arena stream: a pinned texel survives GUNT_10's trim and re-read while an unpinned sibling is dropped and read back.
  - Breaking the code fails them: the weights unclamped (both), the gore option ignored (L8), no wrap at the texture's edge (both), the first face kept instead of the nearest (both); `adoptPixels` ignoring the pin fails `holes_pinned` (back=0). Writing the world-to-model turn unfused does NOT bite (the texel rounds the same; OPEN_ITEMS).
  - No existing golden changed.
- **Emulator check for the parent (not run here):** `make -C mdk_3ds AUTOQUIT=60 FIXED=1 LEVEL=8 AT=20,3360,-427.01,123.8016 WALK='sniper@30-32;forward@40-78;fire@100-110' CAPTURE=200` -- Kurt on GUNT_10's floor facing XGUNTAM, the scope raised ~26 degrees by 38 frames of forward (the oracle hits with 37-39), one round into XGU_BODY; the capture should show the dark hole on the turret's body. Found with the C# probe (`up:160-197` / `-199` both stamp XGU_BODY; `-195` and `-201` miss).
- **Commit:** this entry.
- **Still open:** no capture of a hole yet; the Old-3DS cost of the re-expansion is unmeasured; L5's MUSE sites have no golden of their own (the same XGUNTAM model and path). See OPEN_ITEMS.

### Package #19: save and load
- **What:** the C#'s saves, byte for byte, and what a death does.
  - `mdk_core/src/util/json.{h,cpp}`: JSON written as System.Text.Json writes it. Floats are the shortest round-trip decimal in .NET's form (`1E+09`, `1E-05`, `-0`), strings use JavaScriptEncoder.Default's escapes (`\u003C`, `\u002B`...). The reader acts as JsonDocument does: 64 levels deep, the last duplicate name wins, each value's raw span kept.
  - `game/save_games.{h,cpp}` (Flow/SaveGames.cs): the SaveGame record (ToJson, Parse and its fallbacks) and the `<NAME>.sav` folder (Write, Read, Delete, List, QuickSlot, LASTGAME). A write goes to `.tmp`, is flushed and checked, then renamed over the save. Where rename will not replace a file (the 3DS FS), the old save steps aside to `.bak`, and a read falls back to it. A short read is an error.
  - `game/game_state` gains Load and Save; `GameFlow` does `--load`, `--save`, KurtDied's LASTGAME write, and the menu's "Continue" as its skip (it loads LASTGAME, MainMenu.Load).
  - `scripts/script_snapshot.cpp` (ScriptRuntime.Snapshot.cs, Snapshot.cs, Kurt.Snapshot.cs, Fans and TriangleGroups' Snapshot/Restore): `capture()`, `load()`, `canSnapshot()`, `snapshotHash()`. MdkObject's 107 public fields are listed in the C#'s reflection order; one list does both directions. The sniper clip fields are saved (#5's leftover). The runtime keeps its arena states' creation order (the C#'s Dictionary order) and counts TownTicks down (FlattenTown is #15's).
  - `game/save_prompt.{h,cpp}` (Menu/SavePrompt.cs): the prompt's decisions, with `layout()` giving the C#'s text runs for whoever draws it (#20a).
  - `game/viewer_saves.{h,cpp}`: the Viewer's OnDied, OpenSnapshot/SnapshotSave, QuickLoad, RestoreSnapshot and ShowNotice.
  - The one-ArenaSpace hole, for loads: a restore's arenas (`ScriptRuntime::enteredArenas`) go into Kurt's space too.
  - The harness's start in an arena only a teleport reaches: `ARENA=NAME` with `AT=` (3DS), `--arena=NAME` with `--at` (Linux).
  - Linux: a death writes LASTGAME and the level reloads from its start. F2 opens the prompt (FONTBIG on black, a typed name, Enter saves); F9 loads. New options: `--save-dir`, `--load`, `--save` and `--die` (the C#'s test death). Saves go to `--save-dir`, else `$MDK_USER_DIR/saves`, else the C#'s Linux folder `~/.local/share/mdk-sdl/saves`.
  - 3DS: saves go to `sdmc:/3ds/mdk/saves`. A death reloads the level as on Linux. In the pause menu, X saves under the level's number (F2 + Enter) and Y loads (F9). Harness options: `DIE=1` and `SAVETEST=1` (X at 5 s, Y at 8 s).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C# (and to have #19 back). Before this there were no saves, and a death respawned Kurt in place without reloading the level, so a group a script had hidden stayed hidden.
- **Evidence:**
  - `tests/scripts/save_probe` (the C# probe) plays a level, captures it, writes the save file, parses it into a fresh world and runs on, printing a whole-state hash each step. `tick1 dump save` prints the same bytes for six goldens:
    - `L3_save_box`: 46 objects, a box, a second arena;
    - `L3_save_teleport`: HMO_7, reached only by teleport;
    - `L7_save_decoy`: the inventory, the clip, the decoy;
    - `L7_save_bomb`;
    - `L4_save_groups`;
    - `L5_save_idle`;
    - `L3_save_fan`: HMO_6's fan (after the rebase onto package 8).
  - The cross-load: each golden's C#-written file, loaded by the C++ (`tick1 dump save-load`), prints the C#'s restore lines. That includes `L3_save_fan` (a fan), a full golden since package 8's updrafts made the port's HMO_6 play match. The other way, the C++'s files (`tick1 dump save-file`) loaded by `Probe load` print the same lines, measured for L3_save_box and L7_save_decoy (98 542 and 20 514 bytes, identical files).
  - `golden/save_flow.txt` (`Probe flow`) pins the record: the light saves, 15 Parse cases, the folder's list, read and delete, and a death's LASTGAME. `golden/json_floats.txt` holds 20 000 floats as the C# writes them; the formatter matched all 199 589 it was tried on.
  - `save_tests` also checks the prompt (typing, the cursor, Space vs Enter, the layout) and the death, then the menu's Continue, through GameFlow. It checks the write's safety too (the `.bak` read, a folder under a file refused with a reason).
  - The goldens bite. Each of these breaks fails a golden:
    - Yaw and Pitch packed in swapped order fails L3_save_box (line 2);
    - the groups not restored fails L4_save_groups (line 6);
    - the arenas' Started not restored fails L5_save_idle (line 6);
    - the loaded arenas kept out of Kurt's space fails L3_save_teleport: Kurt falls at the first step;
    - the float exponent switching at 1E+10 fails json_floats;
    - deaths written before health fails save_flow.
  - Linux headless: `--die` writes LASTGAME and reloads level 3 at frame 317. `--load` of the C#'s L3_save_box file logs "restored hash cf41a6be998bcfc2, objects 46", the C#'s own hash.
  - The 3DS release and `DIE=1 SAVETEST=1` harness builds compile. The parent's Mandarine runs: `DIE=1` on L7 ("Kurt died at frame 316", LASTGAME loaded, level 7 again, deaths 1) and `SAVETEST=1` on L3 ("Saved game 3 (30148 bytes, 57.6 ms)", loaded, restored hash 77c80424abe4ca48, 13 objects, Kurt back in HMO_1) pass. `AT=` into HMO_7 fell forever: `AT` moves only the feet, so an arena only a teleport reaches was never entered or loaded. `ARENA=NAME` (3DS, with `AT`) and `--arena=NAME` (Linux, with `--at`) now enter it the way a script's teleport does (`teleportKurt`, the arena added to Kurt's space; the C# console's map does the same). On Linux `--at=677.5,2125,41,96 --arena=HMO_7` stands Kurt at z 0 in HMO_7, and without `--arena` he falls past -1964 by frame 598.
  - The main menu's save hooks (#20a's `MenuSaves`: list, peek, load) are `flow::menuListSaves/menuPeekSave/menuLoadSave` in `game/viewer_saves`, pinned in `save_tests`.
  - Not saved, because the C# does not save them: the random stream, voices, Kurt's motion. There are no opcode changes; `docs/OPCODE_COVERAGE.md` notes the load's ArenaSpace fix.
- **Update (rebased onto the menus, fca4633):**
  - The menus (#20a) are shown now, so the flow no longer skips the main menu. A death follows the C#: LASTGAME is written and the main menu follows (Game.Handle(KurtDied) -> Handle(Menu)), Continue first. Taking it reloads the level from LASTGAME. Linux headless: `--level=3 --die --press=Menu.Accept@9` shows "Continue | New Game | Level: 3 | Saved Game | Options | Quit", then level 3 again. On the 3DS, `DIE=1` now stops at the menu; add `MENU=Menu.Accept@2` to continue.
  - The main menu's saves are wired in both frontends (`FrontScreens::saves`, `FrontScreens3ds::saves` -> `flow::menuListSaves/menuPeekSave/menuLoadSave`). `golden/menu_saves.txt` is `menu_probe saves`: a folder with LASTGAME, A, B and an invalid BAD gives Continue first and the Saved Game page "A  (Level 3) | B  (Level 4) | BAD  (Invalid/Corrupt File) | LASTGAME  (Level 2)". B loads into its briefing (level 4, deaths 2, the strike). A second menu's Continue loads LASTGAME into level 6. menu_tests' dumpSaves prints the same bytes; a load hook that drops "before level" fails it.
  - Linux, menu start: the C#'s L3_save_box file on the Saved Game page restores with "restored hash cf41a6be998bcfc2, objects 46", the C#'s own.
- **Update (rebased onto bullet holes, 438773e):** the C# saves nothing of a stamped texture (Snapshot has no texture), and its load is a new Viewer over a new LevelData that reads the textures from the archives again, so a loaded game has no bullet holes. The port matches by construction: a load is a level-loop pass with a fresh LevelData (unpinned textures) and a fresh runtime (empty stamped list), and `ScriptRuntime::load` now also refuses a runtime whose stamped list is not empty.
- **Commit:** this entry's commit.

### The air strike and the strike scene (gap package #14): L5's final fight
- **What:** Bones' air strike and the full-screen strike scene, ported operation for operation from the C#:
  - `Scripts/AirStrike.cs` -> `scripts/air_strike.{h,cpp}`: `FindTarget` (the crosshair's point with open sky 1000 above), `Call` (the raspberry without a target or when used up; the dive and `UsedUp` after the fourth level of the order), `Start` (the five points, `ClearPoint`, the curve), `Update` (150 u/s along the curve, the heading, the dive's velocity and gravity, the nine X_TOOTH grenades one every 15 units), `Crash` (450 within 80 on objects and groups, 67 on Kurt, hit type -6, the explosion), `DropTooth`, and `BezierPath` (64 samples a segment, `Sample` by .NET's binary search, `ClosestOffset`). System.Numerics as the oracle's host computes it (fused Lerp, left-to-right dots).
  - `Scripts/StrikeScene.cs` -> `scripts/strike_scene.{h,cpp}`: `Play` (X_STRIKB from the items' animations, X_STRIKD from the arena's; the plane's parts only for the dive), `Update`, `Skip`, the camera on the model's reference points turned by `CreateRotationZ`; `ScriptRuntime.PlayStrikeScene` beside it. The C#'s `StrikeSceneChanged` event has no subscriber in `src/`, so it is not ported.
  - The runtime: `AirStrike.Update(1f)` after the rounds in RunTick (ScriptRuntime.cs:957), `FireSniper`'s strike arm (:1284), special_event 51's `PlayStrikeScene(Kurt, WithPilot)` (:1022): 131 is whole, nothing counts it as unimplemented.
  - The frontends (`game/strike_view.{h,cpp}`, SniperView.DrawStrike + Viewer.Update): while the scene plays the game waits, the frame is the sky and the model from the scene's camera, Esc (Linux) / START or SELECT (3DS) skips it instead of pausing. Both draw the model through the ordinary object pass, whose GPU state is set per draw on the 3DS. `StrikeUsed` is read when the runtime is made and written back on a death (Viewer.cs:236, :891).
  - The probe's twin `tick1 dump strike`; `vm_tests` now expects 51 not to count as unimplemented.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Without this Kurt's strike ammo did nothing (the clip kept the round), the dive that hits MUSE_4's XGUNTAM with if_hit_weapon -6 never came, and 51's full-screen strike was missing from the end of L5.
- **Evidence:**
  - The C# probe `tests/scripts/strike_probe` (Kurt then the scripts at 1/60 s; the game waits on the scene as Viewer.Update does; AirStrike's and StrikeScene's private state by reflection) and `tick1 dump strike` are byte-identical on three goldens: `L5_strike_gunter` (the dive: X_STRIKB without Bones, the curve, the crash into XGUNTAM, hit type -6, then the used-up raspberry), `L3_strike_teeth` (the scene skipped, the curve over the target, nine teeth and their blasts on XS, the curve's end), `L5_strike_event51` (51 end to end: X_STRIKD, then the cutscene until 53).
  - They bite: the tooth bias 4 fails `L3_strike_teeth`; the turn rate 44 fails all three; an unfused Lerp fails `L5_strike_gunter` and `L3_strike_teeth`; hit type -7 fails `L5_strike_gunter`; the plane's parts not hidden fails `L5_strike_gunter`. Normalize as a reciprocal multiply does NOT bite (OPEN_ITEMS).
  - No existing golden changed (`L5_cut_strike` still passes: the cutscene probe never waits on the scene).
  - Linux headless `--level=5 --at=465,-6,-2263,0 --event=51 --fixed-step`, frame 150: Kurt in X_STRIKD over the sky, the same picture as the oracle's `--wait=2.5` frame (43% of pixels differ: the model turns and the two strike clocks are not on the same step).
- **Emulator check for the parent (not run here):** `make -C mdk_3ds AUTOQUIT=60 FIXED=1 LEVEL=5 AT=465,-6,-2263,0 EVENT=51 CAPTURE=150` -- special_event 51 at frame 60; frames 61-300 should show only the sky and Kurt in his X_STRIKD plane, turning; START skips it; then 51's cutscene from 10 behind the controller.
- **Commit:** this entry.
- **Still open:** #7's overlay hook (`SniperView::aim` -> `airStrike().findTarget`), the 3DS's first-frame bake of the scene's animation, the harness cannot give SW_BONES. See OPEN_ITEMS.


### The town timer, the shake, the sky modes and the group textures (gap package #15)
- **What:** four things the scripts asked for and nothing drew, ported operation for operation from the C#:
  - The town timer (ScriptRuntime.cs:38-47, 366-370, 901-908, 2139-2154): `ScriptRuntime::townTicks` from Kurt's difficulty (81000/54000/36000; none in the last level of the order), counted down each game tick, and `flattenTown` at 0 -- shake 5, the OOT_L<n>[A] message zoomed in front for 5 s, the flattened-town global flag (the second town's with FlagSecondTown), which the debriefing reads through `stats.townFlags`. #19 counted the timer down (for its saves) but nothing happened at 0; the C# raises no GameOver for a flattened town, and neither does the port.
  - The shake (FollowCamera.cs:59-62, 94, 137-139, 194-244): `raiseShake` raises the C#'s ShakeRaised (`setShakeRaisedHook`), which both frontends bind to `FollowCamera::raiseShakeHook`; `updateShake` and `followCameraTurn` (Turn's shake half, then the roll) in `update` and `blend`. The C#'s camera Random is time-seeded (`new Random()`); the port's is `mdk::Random`, the oracle's seeded generator, seeded by the frontend with the scripts' seed.
  - The sky modes (Level/SkyModes.cs, Viewer.Background/SkyColour): `game/sky_modes.h`, read every frame by both frontends into the new `MdkFrameParams::backdrop` and the clear colour. Linux skips the sky unless Sky and clears to the DTI's sky colour (black in mode 1); the 3DS skips its dome unless Sky, clears black in mode 1, and under Keep clears only the depth.
  - The group textures (opcode 140's consumer, TriangleGroups.Changed -> LevelView.Rebuild): `setGroupTexture` records the arena (`retexturedArenas`), and both frontends rebuild its view (`ArenaViews::refresh` -> `LevelView::refresh`) after the views' sync.
  - A save's restored group materials (#19's `script_snapshot.cpp`) record their arena for the same rebuild, as the C#'s Restore -> SetFlags -> Changed does.
  - On the way: the 3DS frontend reset its follow camera after binding the runtime's ClipView to it, which dropped package #3's object pass on every spawn there; the reset now comes first.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Opcode 135 fires in every level and shook nothing; the minecrawler's towns were never flattened; level 3's HMO_3 glass never appeared before it shattered; the scripts' black and hidden skies were drawn as sky.
- **Evidence:**
  - The C# probe `tests/scripts/screen_probe` (Kurt, the scripts and the camera at 1/60 s; the camera's Random swapped for `new Random(camseed)` by reflection; hooks `diff:`, `town:`, `gflag:`, `tp:`, `kill:`, `avar:`) and `tick1 dump screen` are byte-identical on four goldens: `L3_screen_town` (Easy's 81000 ticks, set to 7, the flattening, OOT_L3, the shake's 16 offsets and drain), `L3_screen_hmo3` (HMO_3's sky -1 on entry, its XG's death script's shake 2 and group 1, the 140s on groups 2 and 9-12 and their shattering), `L4_screen_second` (Hard's 36000, MEAT_6's sky 1, OOT_L4A and the second town's flag, camera seed 7), `L5_screen_last` (no town in the last level).
  - The goldens bite: the shake never draining, the Y offset drawn before the X, no ShakeRaised and no countdown each fail all three shaking goldens; the second-town flag swapped fails `L4_screen_second`; Keep drawn as Clear and the group material not stored each fail `L3_screen_hmo3`.
  - `screen_retextured_arenas` (tick1 suite): group 0 and a missing group record nothing, two groups of HMO_3 record it once until taken. `ARetexturedGroupRebuildsItsArenasView` (tests/formats): HMO_3's view rebuilt by `ArenaViews::refresh` draws group 2 with exactly the resolver's -1027 surface (not before), every other group's batches unchanged, one mesh released and one made; no view, nothing made.
  - No existing golden changed.
  - Linux headless (`--headless --fixed-step --level=3 --at=-56,320,104,90 --event=0 --capture-frame=66`, 320x240): the end of the level's shake 5 moves the view by a few pixels against the same frame from the pre-#15 binary; `--level=3 --at=-60,1410,-960,0` logs `sky: mode -1 (Keep) at frame 1`. The retail arenas that set 1 or -1 (L3 HMO_3/HMO_10, L4 MEAT_6, L7 DANT_4 checked) are closed rooms: their frames are pixel-identical with and without the sky, so the new `sky: mode` log line is how a run shows the change.
  - Gates: `make -C mdk_3ds`, `tests/formats`, a fresh `build-linux`, `tests/scripts test` and `tools/check.sh` (ALL GATES PASSED, the frame gate included).
- **Emulator check for the parent (not run here):** `make -C mdk_3ds AUTOQUIT=40 FIXED=1 LEVEL=3 AT=-56,320,104,90 EVENT=0 CAPTURE=66` -- special_event 0 at one second ends the level, and its StartShake (5) shakes the view for ~32 frames: frame 66's capture is offset by a few pixels from an unshaken one (compare with `CAPTURE=58`, or the same build without the camera hook); then `LEVEL=3 AT=-60,1410,-960,0` (HMO_3) must log `sky: mode -1 (Keep)` and draw no dome while Kurt is in HMO_3.
- **Commit:** this entry.
- **Still open:** Vulkan draws Keep as Clear (no load-op pass); the 3DS's Sky clear stays 0xFF102030; no capture of HMO_3's glass (it needs its XG killed and three sub-objects destroyed); see OPEN_ITEMS.

### Linux: the level's sound reaches the speakers
- **What:**
  - `mdk_linux/src/main.cpp`: each level's (and each respawn's) runtime mixer device is given the SDL stream, `setSink(audioSink, nullptr, audioQueued)`, right after the settings' volumes and music filter are applied to it. Music and effects both go through it, and the pause menu's volume changes reach the same device live.
  - `--mute` (the C#'s option, Program.cs:186 → `Output.Muted`). `--headless` implies it, so every test and capture runs on the muted device's `owed` accounting, as before; a real queue drains at wall-clock pace and would make which voices are still playing depend on the host.
  - `audio_sdl`: `audioStats()` (frames sent, peak sample). The log says `[audio] the level's mixer -> the SDL stream (master, music, effects)` when a level wires it, `[audio] level N: V voices started; F frames sent (peak P)` at its teardown, and the totals at close.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Package #18b found the level silent on Linux: the stream was opened (`[audio] 44100 Hz stereo F32LE`) but nothing called `setSink`, so every level mixed into the muted branch. The C#'s Viewer mixes into the game's one `AudioDevice` (Game.cs:206), whose `Update` pushes to its SDL stream (AudioDevice.cs:214-266). The 3DS was not affected (the DSP path).
- **Evidence:**
  - Level 3 windowed on `DISPLAY=:99`, lavapipe, `SDL_AUDIO_DRIVER=disk`, `--fixed-step --frames 400 --walk=forward@30-200;fire@60-300;jump@200-220`: `[audio] the level's mixer -> the SDL stream (master 0.80, music 0.50, effects 0.70)`, `[audio] level 3: 7 voices started; 287318 frames sent to the stream (peak 0.592)`. The disk driver's file holds 589 824 samples, 566 596 of them non-zero, peak 0.592.
  - Headless: `[audio] muted (--headless) ...`, `0 frames sent`.
  - The full scripts suite is green (no golden or frame changed). `tools/check.sh`: four gates pass; core parity's only findings were package #21's new files, not yet in the Linux list in the worktree it ran on (that package's commit adds them).
  - Frame: `docs/frames/2026-11-21-linux-level-sound.png`.
- **Open:** the fall screen (#17b) is not in this base; when it lands on Linux its device takes the same `setSink` line (docs/OPEN_ITEMS.md, the fall's section).
- **Commit:** c6a8573, "Linux: the level's sound reaches the speakers".

### Package #21: the cheats
- **What:**
  - `game/cheats.{h,cpp}` (Flow/Cheats.cs): `Cheats::type`, the 15-letter window that completes `TOOSCARYFORME` (the settings' gore flipped, not saved) and `SEETHEWHOLEGAME` (GameState's debug keys), and `cheatLetters`, Viewer.TypeCheats' filter (upper-cased ASCII letters).
  - Kurt.Cheats.cs: `Kurt::setMortality` (god: `damage()` already refused under it; `Player::fall` now skips the fall-out death, Kurt.cs:494), and `Player::setClipping` with `updateNoclip` (C# UpdateNoclip, operation for operation: 60 u/s, turbo x3, jump up and the new `kKeyDown` down, the turn keys still turn; no collision, no gravity). `updateTurning` is C# UpdateTurning, now shared by the walk and noclip.
  - The main menu's typed keys (MainMenu.HandleKeys/DebugKey): `menu::Keys::typed`; with SEETHEWHOLEGAME on, 3-8 play that level, F the fall, S the stream, D the statistics with random counts; "Really Quit?" takes Y/J/O/S/T and N.
  - Opcode 13 (`if_cheat_key`) stays the C#'s explicit false (ScriptVm.cs:1709, "cheat keys aren't done"): ported faithfully, nothing to change.
  - Linux: the text input is on from the window's creation (Window.cs:71-75), so the cheats are typed in a level (Viewer.TypeCheats' place in the frame: not under the prompt or the pause menu) and the debug keys in the main menu; Q is `kKeyDown`. `--god` and `--noclip` are the C# console's `god`/`noclip` held for the session (every level's and respawn's Kurt, Viewer.cs:286-288). `--type=TEXT@SECONDS` types text in the first level (a test aid).
  - 3DS: the START menu has a **CHEATS** row (above OPTIONS) that opens a page of toggles, `game/cheats_menu.{h,cpp}`: GORE (TOOSCARYFORME's effect: the settings' gore and the running level's script Option), GOD MODE and NOCLIP (held for the session). A page of toggles, not swkbd: the swkbd applet would need its own APT round trip and a typed word for three switches. SEETHEWHOLEGAME is left out on the 3DS: the main menu cannot be typed at. `controls.ini` gains `down` (unbound; the owner picks it). Harness: `make AUTOQUIT=.. GOD=1 NOCLIP=1`; `WALK=` takes `down`.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. The PORT_GAPS row: the gore toggle and god mode (player.cpp's "God mode is not ported"); noclip and the debug keys came with them.
- **Evidence:**
  - `tests/scripts/cheats_probe` (the C# probe: Cheats, Viewer.TypeCheats, MainMenu.DebugKey, Kurt with LevelCommands.SetGod/SetNoclip). Byte-identical twins:
    - `golden/cheats_typed.txt` (9 typed strings, letter by letter: the cheat, gore, debug keys, the Option, the window) and `golden/cheats_menu.txt` (14 typed texts) vs `vm_tests dump-cheats typed|menu`;
    - `golden/cheats_L3_noclip.txt` (noclip through the floor, then the fall-out death), `cheats_L3_god.txt` (no damage, survives the fall out, dies at once when mortal), `cheats_L7_hurt.txt` (a hurt lands, none under god, one again when mortal) vs `tick1 dump cheats`.
  - `cheats_tests.cpp` also pins the CHEATS page (rows, wrap, flips, BACK, close) and the main page's frame() reading the typed keys.
  - The goldens bite. Each break fails a golden: the god guard dropped from `fall` (cheats_L3_god); jump and Down swapped in noclip (cheats_L3_noclip, cheats_L3_god); the window 14 letters (cheats_typed); DebugKey's fall index 3 (cheats_menu); the god guard dropped from `Kurt::damage` (cheats_L3_god, cheats_L7_hurt).
- **Commit:** "The cheats: TOOSCARYFORME, SEETHEWHOLEGAME, god mode and noclip (#21)", the commit after c6a8573.

### The stream's screen (package #18b): StreamScreen, StreamView, the flow's stream
- **What:**
  - `Stream/StreamScreen.cs` -> `mdk_core/src/stream/stream_screen.{h,cpp}`: STREAM.BNI, STREAM.MTI and the palette (SYS_PAL's 64 colours, then the BNI's PAL), the clips, the WIND loop, the "Stream after LEVELn" line; Frame's order (Back -> `Flight::stop`, `update`, PlaySounds with its 8 players and HITSIDE not restarted while it plays, Report); `SteeringOf`; `Health`; the Died -> Menu / StreamEnded event. The frame is split at the renderer seam: `update()` before `begin_frame` (it sets the camera), `draw()` inside.
  - `Stream/StreamView.cs` -> `stream/stream_view.{h,cpp}`: the background quad 900 ahead, KURT/BONES/SWH150/GUNTA in their poses (Model.Parse NoFlags/Named, ModelAnimation Bake, Build's corner walk and batches), the tube far to near (Blended, vertex RGBA), the planet and the additive lights (256 sprites), the health box (SC_STAT, SNIP_TXT, the blink at 20), the fade (red added, white, black), and ViewOf's camera.
  - The sounds go through the shared `SoundMixer`: the BNI's WAVs are laid out as a one-archive SNI in memory (full volume, gain 1 = Ui.Play's) for a `SoundBank`, so the SDL sink and the 3DS's DSP channels need nothing new.
  - The flow (`game_flow`): `streamDirect()`/`streamSeed(clock)` (Game.cs:515-516: DefaultSeed for `--stream`, else the clock) and `setStreamHealth()` (AfterStream's `StreamScreen.Health`, LEVEL5's entry after the Gunter stream). `skipScreen`'s Stream arm stays for the flow golden; the frontends no longer skip the stream.
  - Rebased onto the menus (#20a) and the cutscenes: after a stream the flow's main menu (Kurt died in the Gunter tube) is shown by #20a's front screens, and the level chain now ends at the menu after LEVEL5 instead of exiting.
  - Linux: `--stream=N` and `--health=N`; the level-end hook tears the level down and the level loop's top plays the stream (its own renderer scope, released, four empty frames), handles its event, skips what is still unported, loads the next level. A `--fixed-step` run seeds every stream with the default seed; the `--walk` keys steer it. Sound to the SDL sink when there is a window.
  - 3DS: the same hookup in `main_3ds.cpp` (`runStream3ds`): aptMainLoop, the resume rebase, the harness deadline/budget/capture/walk, the circle pad (past a third of its throw) added to the keys, START = Back; the screen and its `StreamRun` on the heap; the DSP path opened on the stream's bank and closed before it goes. `make AUTOQUIT=.. STREAM=1 LEVEL=n` starts in the stream (the C#'s `--stream=N`); FIXED=1 seeds every stream with the default seed.
  - Two 3DS-specific pieces, through the existing renderer API: the PICA vertex has no colour, so `MdkCapabilities::vertex_colours` (false on the 3DS) makes the tube draw from a 64x6 RGBA table of exactly `StreamTube::rgba`'s colours, each corner's UV its (colour, level) texel; and the 600x360 background is cut at the image's edges (the 3DS pads it to 1024x512, so a repeat would read padding). On Linux the cut is pixel-identical to the uncut quad (measured). `pica::alphaTestReferenceFor` no longer applies the filtered half cover to Blended draws: their alpha is translucency (the tube is 0x0F-0x5A; the glass's one-pixel texture too), which the half cover deleted whenever filtering was on.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. The stream sits between every level and the next; after LEVEL8 it decides LEVEL5's health or ends the game. Package 2 skipped it.
- **Evidence:**
  - `golden/stream_screen_L{7,8,3}.txt` are the C# app's own stdout (`mdk_sdl --hidden --original --gpu=vulkan --size=320x240 --mute --wait=50 --stream=N`, the oracle build in a private namespace on :99). `tests/scripts/stream_screen_test.sh` runs `build-linux/mdk --headless --fixed-step --stream=N` and matches the report byte for byte: the tube's line, the first wall hit (segment, t, x, z, yaw, speed, health), Bones, the end. It also checks LEVEL5 entered at the Gunter stream's 63 health and the stream's renderer scope back at its mark.
  - They bite: without `setStreamHealth` LEVEL5 enters at the wrong health (L8 fails); reporting before the update drops the end line (all three fail).
  - `golden/stream_view_models.txt` is `tests/scripts/stream_view_probe` (the C#'s Mdk.Formats): the stream's five images and every (model, animation) pair the view draws, every baked frame's corners hashed; `tick1 dump streamview` matches it byte for byte.
  - Frames: Linux `--stream=7` frame 600 against the C# oracle's screenshot at 10 s (320x240): 76,755 of 76,800 pixels identical; the 45 that differ are one patch inside Kurt. The first comparison found Kurt 12% small: the camera was set after `begin_frame`, which the Vulkan backend reads at `begin_frame`, so the frame drew last frame's eye; fixed by the update/draw split.
  - The chain (`level_chain_test.sh`, updated): 3 -> stream -> 4 -> stream -> 8 -> Gunter stream -> 5 (entered at 63) -> menu; the chained level-4 and level-8 frames still equal direct starts (now at chained frames 2624 and 5159); four level-3 teardowns, each followed by its stream, leave the heap flat (70.78, 70.79, 70.79 MB) with the renderer log at 0.
  - `flow_tests`: the seed choice (direct vs after a level) and the stream's end health into LEVEL5. `pica_matrix_tests`: Blended keeps the oracle's discard with filtering on.
  - 3DS: the release build compiles. No emulator run here (the parent runs it).
- **Still open:** see `docs/OPEN_ITEMS.md`, "The stream's screen": the 45-pixel patch on Kurt, the canvas mods, the 3DS's look and cost unmeasured. The difficulty is the settings' (#20a's GameSettings), as the C#'s ui.Settings.Difficulty.
- **Commit:** this entry's commit.

### Sniper mode's frontends and screen (gap package #7)
- **What:** sniper mode now looks through the scope on both frontends, ported operation for operation from the C#.
  - `Hud/SniperOverlay.cs` -> `game/sniper_overlay.{h,cpp}`, owned and drawn by `HudView` in place of the HUD (`HudView.Draw`): the SNIPERS1 frame (cut by `CutView`), the SNIPERS2 mask, the round cameras' fills and SNIPERGA's miss animation, the air strike's iris and pulse, CROSS, the zoom percent and SNIP_RNG's gauge, the ammo icons/label/count, the health in the frame's panel.
  - `SniperView.cs` -> `game/sniper_view.cpp` (`CameraMath.View`, `ClipPlace`, `OnCanvas`, the round-camera and clip views, `Aim`, the SniperHud) and `game/sniper_view_draw.cpp` (`Draw`, `DrawRoundCamera`, `DrawClip`).
  - `Viewer.SceneView`/`DrawScene` in both frontends: the frame is drawn through `buildSniperCamera` while Kurt snipes, the mixer hears through the scope (`ScopeZoom`, the line of sight and its up, the listener at the scope's eye), the scripts' eye is the scope's, the rounds in flight (`SniperRounds.Visuals`) are drawn with the objects, and `KurtSprite` hides Kurt.
  - `Renderer.Insets.cs` -> the render seam: `Inset::scene` (InsetContent); begin/end record instead of flushing. Vulkan draws Scene insets (the round cameras) and Own insets (the clip) in their viewport and scissor with the depth cleared, in the direct, deferred and post frames (not in stereo: refused once). Citro3D draws Own insets the canvas's way (one matrix onto the rectangle) after the canvas, and refuses Scene insets.
  - Linux: `Input.AddWheel`/`ClearMouse` (the wheel zooms the scope and presses the item keys until the step uses them, `Input::wheelKeys`), and `SniperTest`'s `--sniper[=zoom,pitch]`, `--zoom=s`, `--sniper-fire`.
  - 3DS: the overlay's two full-screen images are cut into 63x63 pieces of every second texel (`SniperOverlay::Budget`, ~0.4 MiB of linear memory instead of 4 MiB); no round-camera insets (a watching camera's window is filled as empty); the clip is drawn. Zoom stays on the unbound zoom_in/zoom_out: the C# pad zooms on the d-pad's up/down, which this layout gives to sniper and use_item (logged once at boot).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. After #5 and #6 the sniper worked in logic but drew the follow camera and Kurt, so on device it was unusable.
- **Evidence:**
  - The rounds probe's new `hud` and `iris` modes (`tests/scripts/rounds_probe`; the C#'s overlay and renderer made without their constructors, the renderer's canvas lists recording `FillRect`/`DrawImage`) == `tick1 dump sniperhud|sniperiris`, byte for byte: `golden/L3_sniper_iris.txt` (the overlay alone, every quad), `golden/L8_sniper_hud_ship.txt` and `golden/L8_sniper_hud_kill.txt` (watching, hit, kill and miss cameras with their views, the clip's places and view). The probe's default mode still reproduces the three rounds goldens.
  - The goldens bite: DegreesToRadians as a reciprocal (both hud goldens), the iris closing at half speed (iris), the miss frame off by one (iris, kill). Not pinned: Vector3.Lerp fused vs unfused in `ClipPlace`'s scale, and `MathF.Round`'s halves to even for the gauge and percent (no step lands on a half).
  - Linux headless frames (lavapipe) against the oracle's `--sniper` at 640x480 on L3: the scope at 2 s (frame 120), 58 of 307200 pixels differ, all in the scene; a round camera watching at 1.77 s (`--sniper-fire`, frame 106), 376 differ. `--walk` series at 400x240 `--true-aspect` (the 3DS's canvas): package #5's harness walk (sniper, look down, turn right, zoom in, fire, leave) shows the scope, the look down, the zoom gauge to 59%, the miss/hit fills and Kurt back after leaving, but its turn faces a dark wall of HMO_1; `sniper@120-124;zoomin@200-240;fire@260-300;sniper@450-454` shows a round camera watching (frame 275) and then its fills (frame 330).
  - No emulator or hardware run (the parent runs Mandarine).
- **Commit:** this entry's commit.
- **Still open:** `docs/OPEN_ITEMS.md`, "Sniper mode's frontends and screen".

### Ledges: the grab, the hang and the climb (PORT_GAPS package 12)
- **What:** ported, operation for operation:
  - `Kurt.Ledge.cs` whole into the new `mdk_core/src/game/player_ledge.cpp`: `grabLedge` (GrabLedge, Kurt.Ledge.cs:52-74), `hangFrom` (HangFrom, :77-103) and `updateClimb` (UpdateClimb, :106-129), with the climb tables and `Wrap180`. The hang's yaw is `atan2f` (the oracle's MathF.Atan2) converted as .NET's RadiansToDegrees, pinned R6 as the slide's heading is.
  - Wired where `Kurt.Update` has them: `Current is Hang or HardLand` -> `UpdateSpecial` (Kurt.cs:190, after the sniper and slide steps of packages 5 and 8), `UpdateSpecial`'s Hang arm (Kurt.cs:598), and `GrabLedge(before, forward)` after the fall, `StayOnKeeper` and `UpdateTouched` (Kurt.cs:237), with `before` taken where the C# takes it (Kurt.cs:220).
  - `ArenaSpace.Probes.cs`'s `Edge` and `Free` (:35-44) as `ArenaSpace::edge` / `free`; `ArenaSpace::Floor` (the C#'s Surface) now carries the arena and triangle `floorCrossing` found. `Bsp.Edge` and `Bsp.Crossing` (Bsp.cs:368-423) as `Bsp::edge`. Each in a delimited block (packages 3 and 8 edited these files).
  - Solid objects: the C#'s grab is BSP-only (FloorCrossing, Edge, Free), so no solid object stops a grab here either.
  - `FollowCamera::climb()` (read-only, for the goldens). The camera's climb support was already the C#'s generic rise of the feet; it needed nothing.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Without it Kurt fell back from every wall top his jump reached, so ledges the levels expect him to climb (LEVEL4's MEAT_3, LEVEL6's OLYM_3 and others) were unreachable that way.
- **Evidence:**
  - The C# probe `tests/scripts/ledge_probe` and its twin `tick1 dump ledge` (Kurt's arena, state, feet, yaw, speeds, floor/chute, frame, climb ticks, hp, the camera's climb / air pitch / arena pitch, the voices) match byte for byte on four goldens: `L6_ledge_climb` (OLYM_3: a running jump at a 16-unit wall, hang at step 56, a 31-tick climb, standing at 120), `L4_ledge_climb` (MEAT_3, 17 units, the chain gun firing: the grab stops MULTIFIRE), `L4_ledge_short` (MEAT_3 from 1.5 before the wall: the hands stay short, no grab) and `L6_ledge_letgo` (the OLYM_3 jump with forward released before the fall: no grab). The ledges come from the probe's `scan`, which keeps to edges along +Y so the grab leaves Kurt at a yaw of exactly 0, where the LUT facing (kept: owner decision 2026-11-20) is exact.
  - The goldens bite: no forward test (L6_ledge_letgo), the climb moving forward instead of back (both climb goldens), no StopFiring (L4_ledge_climb), the grab not wired (both climb goldens), `free` inverted (both climb goldens), hands at 6.0 instead of 4.6 (both climb goldens and L4_ledge_short). Every existing golden still passes.
  - 3DS harness: the scan (`ledge_probe scan <level> <arena> any`, any edge and facing) found no ledge in any level's start arena, and `AT=` keeps the start arena, so there is no harness walk that shows a grab yet (`docs/OPEN_ITEMS.md`, "Ledges").
  - Gates: `make -C mdk_3ds`, `tests/formats`, the Linux build, `make -C tests/scripts test` and `tools/check.sh` (see the commit). No emulator or hardware run.
- **Commit:** this entry's commit.
- **Still open:** `docs/OPEN_ITEMS.md`, "Ledges: what the goldens cannot see".

### Package #9: the rides core and the XD2 (2026-11-20)
- **What:** `Scripts/Rides.cs` and the ride half of `Kurt/Kurt.Ride.cs`, ported operation for operation.
  - `mdk_core/src/scripts/rides.{h,cpp}`: `Rides` (Update, TryMount, MountWalker, UpdateWalker, Follow, Dismount, Lost, RideWalker, Hides, TakesHits, Driven), owned by `ScriptRuntime` as `rides_` in place of the fixed-null `ridesRidden_`/`ridesBoard_`; `Update` in `runTick` after `KurtTouchesGroups`, `Follow` after the tick loop, `Lost` first in `remove`, `TakesHits` in `hurtKurt`, `Hides` in the visibility pass. Opcode 171 now answers true for the XD2 Kurt rides.
  - `Player` (`game/player.{h,cpp}`): `walkMode` (Walk.Riding: no strafe, and the riding return after the walk move), `visible`, `rideKeys`, `rideWalker`, `jumpOff`, `getOffBoard`, `glide`, `updateGun`, and the C#'s `Ride` delegate as `Player::RideHook` with its branch in `update()` and `land()`'s soft landing.
  - `KurtSprite::draw` returns early while Kurt is hidden; both frontends draw the ridden XD2 (`Rides::driven()`) at its current transform, with Kurt.
  - Seams for #10 (snowboard) and #11 (XE bomber): `TryMount` recognises XSNOWB/XE/X_STRIKE and leaves Kurt off them; `Rides::board_`/`bomber_`, `RideHook`, `glide`, `getOffBoard` wait for them.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. LEVEL7's DANT_9 is played in the XD2: kill its driver, climb in from behind, walk it past the guards to their room, and its script lets you out (opcode 171 drives that script). Before this Kurt bumped into an empty XD2 forever; the board (#10) and the bomber (#11) build on this core.
- **Evidence:**
  - `tests/scripts/ride_probe` (C#) and `tick1 dump ride` (C++) match byte for byte on three goldens: `L7_ride_xd2` (700 steps: firing, he runs into the rideable XD2 and stays out; he lets go and is in, hidden, 171 true; DUMMY while steering, ALERT and the alarm while firing, jump and strafe ignored, a turn to 115.7; teleported beside the guards' rect he drives in, the script clears the flag 3.5 s later and he jumps out; the XD2 blows up and knocks him down), `L7_ride_lost` (two 30-point hits go to the XD2, the second kills it, Rides.Lost: 50 damage and the jump), `L7_ride_test` (Rides.RideWalker on the live XD2, steered at yaw 321 and turned, the flag cleared: out). Per step: Kurt's state, feet, yaw, speeds, walk mode, visibility, ride keys, gun, health, the ridden object, 171's answer, TakesHits, the alarm, Touched, the XD2 (place, yaw, flags, animation rate, health, script position), the follow camera (place, pitch) and the voices.
  - The goldens bite; each mutant is caught: mounting while firing (`L7_ride_xd2` at line 219), no Follow (all three), strafing in the XD2 (`L7_ride_xd2`), no 50 damage on Lost (`L7_ride_lost`), hits to Kurt while riding (`L7_ride_lost`).
  - The camera eases toward the arena's rest pitch in both trees: opcode 203's track pitch is fastAtan2 here and a ULP off (`docs/OPEN_ITEMS.md`, the rides section).
  - Prior-solution lookup: the Obsidian and Cognee MCP servers answered "Error POSTing to endpoint"; the vault on disk (`/mnt/nas/Vaults/port-docs`) has no note on the rides or the XD2. Pi knowledge is not in this session.
  - Gates: `make -C mdk_3ds`, `tests/formats`, the Linux build, `make -C tests/scripts test` and `tools/check.sh` (see the commit). No emulator or hardware run (the parent runs Mandarine).
- **Commit:** this entry's commit.
- **Still open:** `docs/OPEN_ITEMS.md`, "The rides: the core and the XD2".

### Package #10: the snowboard (2026-11-20)
- **What:** `Scripts/Snowboard.cs` whole and the board halves of `Scripts/Rides.cs` and `Kurt/Kurt.Ride.cs`, ported operation for operation on #9's rides core.
  - `mdk_core/src/scripts/snowboard.{h,cpp}`: `Snowboard` (Update, GetOff, Steer, Accelerate, SlopeSpeed, UpdatePitch/Ground, Jump, UpdateSounds, FollowPath, Turn, Place, Ram, Animate, JumpPivot, TurnInput) in the C#'s tick order; its trig is glibc's (`@vfp-exempt R6` pins: gameplay, once a step, bit for bit with MathF here), its path search keeps the C#'s loop (`@vfp-exempt T1,T2`).
  - `scripts/rides.{h,cpp}`: `MountBoard` (flags 0x80800 set / 0x800100 cleared, `leaveSniper`, the board's step as `Player::RideHook`), `Rides::board_` an owned Snowboard, Dismount's `GetOff`, the `board && health == 0` off-test, Lost without damage, TakesHits false. `ScriptRuntime::solidArenas()` now drops the second arena while Kurt rides (the "board drop" the package row named; the branch was written and unreachable).
  - Integration with #19 (landed in parallel with #9): `ScriptRuntime::canSnapshot` read #9's removed `ridesRidden_`; it reads `rides_.ridden()` now (the C#'s `Rides.Ridden == null`, ScriptRuntime.Snapshot.cs:25), so no save is taken on the board or in the XD2.
  - `CameraRoll::follow` (CameraRoll.cs:62, the view rolls toward the board's bank at 45 deg/s) through `Player::followCameraRoll`; `Player::muzzleOffset`'s K_SURF (-42, 12). The K_SURF/K_SURFJ pose and the camera pivot go through #9's `hasPose`/`poseName`/`cameraPivot`, which KurtSprite and the follow camera already read; both frontends already draw the ridden board with Kurt (`Rides::driven()`).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. LEVEL4's CMEAT_3 -> MEAT_4 -> CMEAT_4 -> MEAT_5 is ridden on the board, and its end box (script 147357) is how the level goes on; before this Kurt landed on the rideable board and stayed on foot.
- **Evidence:**
  - `tests/scripts/board_probe` (C#) and `tick1 dump board` (C++) match byte for byte on five goldens: `L4_board_ride` (700 steps: the mount at step 38 and the one-arena collision, faster, the carve left/right with its ramp and snap, +-30 and SKITURN, the strafe keys winning a tie, braking, a jump off a ledge with K_SURFJ held, the pivot dip, firing stopped in the air, SKILAND and the late landing's K_SURFJ 6-10, the K_SURF muzzle, a held jump key that does not re-jump), `L4_board_off` (the script's flag cleared: the board thrown at 1.1x with gravity 64, Kurt walking on with its speeds, two arenas again), `L4_board_lost` (the board killed under him: off, unhurt), `L4_board_dead` (killed on the board: GetOff), `L4_board_end` (6200 steps from halfway down CMEAT_3: MEAT_4, a jump over its lip, two XTGUN rams at 5 damage each, CMEAT_4, MEAT_5's end box letting him off at 6054, the thrown board dying on its first collision). Per printed step: Kurt (state, feet, yaw, speeds, floor, visible, pose, pivot, roll, gun, health), the ride (Ridden, OnBoard, TakesHits, Touched), the board (place, yaw, pitch, flags, path time/stop, velocity, gravity, friction, script, dead), the Snowboard's fields, the camera's height and pitch, the solid arenas, the voices.
  - The goldens bite; each mutant is caught: no board flags on mount (all five), no solid-arena drop (all five), the steer ramp x1.5 (`ride` line 131), the throw at 1.0x (`off`, `lost`, `dead`, `end`), no ram damage (`end`), a tie going to the turn keys (`ride` 221), no K_SURF muzzle (`ride` 397), Lost hurting on the board (`lost` 151), no off on death (`dead` 151), no SKILAND (`ride`, `end`), CameraRoll.Follow not holding the leveller (all five). `rintf` -> `roundf` (path_stop's ties) survives: no path time lands on .5 in them (OPEN_ITEMS).
  - Not printed: the camera's x/y (Kurt's facing is the LUT's: a 1/64 cell on 3 steps of 700) and the muzzle's random frame/jitter (the oracle's Random is unseeded); see OPEN_ITEMS.
  - No existing golden changed (`make -C tests/scripts test`: every case passes).
  - Prior-solution lookup: the Obsidian and Cognee MCP servers answered "Error POSTing to endpoint"; the vault on disk (`/mnt/nas/Vaults/port-docs`) has no note on the snowboard. Pi knowledge is not in this session.
  - Gates: `make -C mdk_3ds`, `tests/formats`, the Linux build, `make -C tests/scripts test` and `tools/check.sh`. No emulator or hardware run (the parent runs Mandarine).
- **Emulator check for the parent (not run here):** with #19's `ARENA=` (it teleports him into CMEAT_3 as the probe's tp does): `make -C mdk_3ds AUTOQUIT=60 FIXED=1 LEVEL=4 AT=420,4285,-570,90 ARENA=CMEAT_3 WALK='forward@60-120;turnleft@130-160;turnright@165-215;back@240-290;jump@300-306;fire@395-420' CAPTURE=200` -- Kurt dropped above CMEAT_3's board lands on it (~frame 38) and rides it down: K_SURF frames, the board under him, the view banking, SKI/SKITURN; frame 200 should show him carving right on the board.
- **Commit:** this entry's commit.
- **Still open:** `docs/OPEN_ITEMS.md`, "The snowboard".

### Package #11: the XE bomber (2026-11-20)
- **What:** `Scripts/Bomber.cs` whole, the bomber halves of `Rides.cs` and `Kurt.Ride.cs`, FollowCamera's `LookDown` and `Hud/BomberOverlay.cs`, ported operation for operation.
  - `mdk_core/src/scripts/bomber.{h,cpp}`: `Bomber` (Update, MoveCursor, CursorStep, RefillBombs, Drop, Aim, AimDirection, FallTime, FirstObject, PassDamage, Shown), Kurt's ride step through `Player::RideHook`.
  - `scripts/rides.{h,cpp}`: `mountBomber` (TryMount's XE / X_STRIKE), `hides`, `follow`'s and `dismount`'s bomber arms, `bomberRide()`.
  - `game/player.{h,cpp}`: `hasTopDownHeight`/`topDownHeight` (Kurt.TopDownHeight), cleared by `getOffBoard`. `game/follow_camera.{h,cpp}`: LookDown in `update`, a `blend(camera, player, ...)` overload, the top-down guard in `mouseLook`.
  - `game/bomber_overlay.{h,cpp}` (+ `bomber_overlay_mods.cpp`): BOMBTARG, CROSS and the count in the big font; `HudView` draws it first when `HudState::bomber` is set; both frontends fill it from `Rides::bomberRide()` and draw the flown XE at alpha 1 (the C#'s Carrier, see OPEN_ITEMS).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. L7's DANT_5 is crossed in the XE: shoot the comm device, board the flyer it calls, bomb the guards and generators below from the top-down view. Before this Kurt touched the XE and nothing happened.
- **Evidence:**
  - `tests/scripts/bomber_probe` (C#) and `tick1 dump bomber` (C++) match byte for byte on five goldens: `L7_bomber_mount` (firing refuses the mount, he lets go and is on, the view sinks 50 -> 0 and the XE hides, a hit passes from the XE to Kurt, the unlock), `L7_bomber_bombs` (the cursor on keys, strafe vs turn, the mouse only without keys, held fire drops once, ten bombs run out and refill, the bombs fall and blow up, the overlay's quads), `L7_bomber_target` (four bombs led onto the walking guard XG#3500 kill it, kills 1), `L7_bomber_walk` (no test hooks: Kurt shoots the comm device, walks into the landed XE and bombs), `L7_bomber_end` (the script ends the ride at 6336, Kurt drops and the XE shows). Columns: Kurt, the ride (view, lock, hide, cursor, speed, bombs, refill, fire held), the XE, LookDown's camera, the objects' count/health/kills, every bomb, the voices, the overlay's draw list (count, FNV hash, the quads every 10th step).
  - The goldens bite (`tick1 dump bomber` vs the goldens per mutant): no restart of the cursor's speed the other way (bombs), the hidden XE left solid (all), PassDamage not restoring the XE's 10000 (all), LookDown ignoring the sinking height (all), the cross not rounded (bombs). The miss branch's mutant survives: no drop misses in DANT_5 (OPEN_ITEMS).
  - Rounding, measured: the follow camera off the XE goes 1/64 apart once (step 640) through `fastSin`/`fastCos` and matches with libm swapped in; the goldens print `cam=follow` there and `up=facing` on the XE (OPEN_ITEMS, "The XE bomber").
  - The aim (`Bomber::aimDirection`) takes libm `sinf`/`cosf` under an `@vfp-exempt R6` pin, as `scope.cpp`'s sniper eye does: it sets where each bomb lands, and with `fastSin`/`fastCos` the bombs' velocities move a ULP (`L7_bomber_bombs` and `_target` then differ in the bombs' columns; the guard still dies). Once per fire press.
  - Rebase onto #19 (save/load): `ScriptRuntime::canSnapshot` read the pre-#9 `ridesRidden_`; it now reads `rides_.ridden()` (`scripts/script_snapshot.cpp`), the C#'s `Rides.Ridden == null`.
  - Prior-solution lookup: the Obsidian and Cognee MCP servers answered "Error POSTing to endpoint"; the vault on disk has no note on the bomber. Pi knowledge is not in this session.
  - Gates: `make -C mdk_3ds`, `tests/formats`, the Linux build, `make -C tests/scripts test` and `tools/check.sh` (see the commit). No emulator or hardware run (the parent runs Mandarine).
- **Commit:** this entry's commit.
- **Still open:** `docs/OPEN_ITEMS.md`, "The XE bomber".

### Package 17b: the fall before a level, its screen and its view
- **What:** the C#'s `Fall/FallScreen.cs`, `FallView.cs`, `FallModels.cs`, `FallGround.cs`, `FallPalette.cs` and `FallHud.cs`, ported to `mdk_core/src/fall/` and shown by both frontends.
  - `fall_screen.{h,cpp}` (FallScreen): FALL3D.BNI, FALL3D_n.MTI (index 0 see-through, as `TextureArchive.Load`), FALL3D.SNI decoded at open; the sim with the frontend's seed (the clock; 1 under a fixed step); its Sound event on 8 voices at most at full gain, WINDLOOP from the start and C_GRIND from the fall's start at `windVolume()`/`grindVolume()`; its Message event as a 3 s zoomed message; Esc/START skips; `next()` is FallScreen.Next: Landed stores the carry and is `Event::Play`, GameOver is `Event::Menu`.
  - `fall_view` (FallView: the camera straight down at 250 px focal, the background quads at 7000-6970 below it, the models, radar beam, trails, the HUD, the effects), `fall_models` (FallModels: the C#'s surfaces, batches and UVs; the rest poses built at load, Kurt and Bones written into one dynamic mesh each from their baked animations instead of 199+ cached meshes), `fall_ground` (FallGround), `fall_palette` (FallPalette), `fall_hud` (FallHud), `fall_layout` (FallView's statics and tables: RadarRing with .NET 10's fused Lerp, Orient, NearCamera, HazeBlend, the explosions' growth).
  - The palette's effects are DRAWN: the seam has no palette update (and the 3DS cannot re-expand its textures each flash), so the C#'s `(c k + (256 − k) 255) >> 8` is a white fill of alpha (256 − k)/256 over the frame and the red an additive fill.
  - The 3DS draws it the "lean" way (`FallViewOptions::lean`, `--fall-lean` on Linux): the track as PODn over the ground (no 1 MB re-expansion a frame), the haze as one half-resolution RGBA image on the canvas (a scene draw there takes neither the 600 x 1440 masks nor a material alpha), the radar and trails projected onto the canvas (the half-cover cut deletes their alpha in the scene), EXPLODE's 26 frames a texture each (3328 rows > 1024).
  - The flow: `GameFlow::skipUnported` stops at the Fall (the frontends show it); `play()` keeps the whole carry as `levelCarry()`, and the level's first Kurt takes it through `fall::carryIntoLevel` on both frontends (the pickups again without messages, then the health) instead of `setHealth`.
  - Linux: `menu_screens.cpp` runs the fall between the briefing (or the statistics) and the level; `--fall=N` starts there (the C#'s `--fall`); test aids `--skip-falls` (each fall skipped the C#'s Esc way before its first frame) and `--fall-chase` (the probe's chase steering). 3DS: `menu_screens_3ds.cpp` runs it with the circle pad, the D-pad and the movement actions steering, START skipping, the DSP path opened for the fall's bank and closed before the level's; `make AUTOQUIT=.. FALL=n` starts there.
  - Two Vulkan canvas bugs the fall's fills exposed, both against the C#'s Renderer: a canvas vertex carried the quad's colour as well as the material tint, so every translucent fill drew at alpha² (the C#'s canvas vertices are White, Renderer.cs AddQuad); and `CanvasQuad::additive` (the C#'s AddRect) was ignored. The pinned level-3 frame is unchanged by both.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. The fall decides the health each of LEVEL7/6/3/4/8 starts with and the pickups Kurt carries in; until now every fall was skipped ("flow: skipped Fall") and only the health of a skipped one reached the level.
- **Evidence:**
  - `tests/scripts/fall_probe` has a `view` mode: each step what the C#'s FallView makes of the sim (FallPalette.Set and its palette's hash, the intro's progress, FallGround.CentreRow / UpdateTrack with a hash of the rows it wrote / Visible / Crawler, the haze's alphas, the models' animations and frames, each missile's Orient by reflection, the pickups' yaw and chutes, the explosions' frame and scale, RadarRing's four rings, the fills). `golden/L6_fallview_chase.txt` and `L8_fallview_hard.txt` (1146 and 797 lines); `tick1 dump fallview` prints the same bytes.
  - The goldens bite, one mutation at a time, each failing both: the track's ramp at 0.7 a row; colour 0 always whitened; explosions growing 2.1x; HazeBlend[12] = 25; RadarRing's Lerp unfused (that one is how the fused form was found).
  - The skydive goldens are unchanged; `flow_tests`' skip-trail test now stops at the Fall and pins `levelCarry()` (64 health and two pickups through Play; a skipped fall's 100 and none; LEVEL5's 55 after the Gunter stream).
  - Frames against the C# app (`--fall=7`, 1280 x 960, lavapipe): the intro at 2 s is BYTE-IDENTICAL; 0.08 s into the fall (the whitening at k = 21) every probed pixel is within 1 (mean delta 0.28); 0.5 s in ("Avoid the RADAR!") mean delta 0.67, the rest the C#'s clock-seeded random. `docs/evidence/2026-11-20-fall/`.
  - `tests/scripts/fall_frontend_test.sh`: `--fall=7 --fall-chase` lands at 33 s and enters LEVEL7 at health 67 with SW_HOME, SW_GATT, SW_HOME in Kurt's inventory (slot 6:1, 16 homing missiles, the super chain gun's 200 on the HUD); New Game -> briefing -> fall -> Esc -> LEVEL7 at 100 with nothing; LEVEL8's fall the lean way. `level_chain_test.sh` and `menu_frontend_test.sh` pass `--skip-falls` and keep their frames.
  - 3DS: release and harness builds compile. No emulator run here (the parent's): `make -C mdk_3ds AUTOQUIT=90 FALL=7` (or `AUTOQUIT=90 MENU=Menu.Accept@2,Menu.Back@4,Menu.Accept@5`, New Game's path, which now reaches the fall before LEVEL7).
  - No opcode changes: `docs/OPCODE_COVERAGE.md` is unchanged.
- **Commit:** see `git log` (the commit that adds this entry).

### Package #20b: the statistics, the Score-O-matic's heads and the slideshow
- **What:** the screens between levels, ported operation for operation from `src/Mdk.Game/Menu/StatsScreen.cs`, `HeadsView.cs` and `Slideshow.cs`, and shown by both frontends.
  - `game/stats_screen.{h,cpp}` is StatsScreen whole: the intermission (L1_INTRM, fading in from white), the debriefing (L<n>_MAP; DEBTOP, DEB<n><result> by the town flags' bits 31-29, DEBBOT, typed), the Score-O-matic (five rows: wait, SNIPER and the row big, wait, count up with CGUN, RICO and ALDIE, slide to its place; then the head shots, one a second, XGHEAD1/2), the save prompt after it (#19's `SavePrompt`, now drawn: the level moves on and is offered under its number), and the next level's briefing; Esc skips, Fire or Jump held runs it all twice as fast. Its sounds are STATS.BNI's WAVs on its own `audio::SoundDevice` (the C#'s `_ui.Audio`), which the frontend updates after the frame (Game.Run). #20a's `Briefing` class is now its Briefing page (`StatsPages::Briefing`), so TELETYPE plays in the briefing too; `game/briefing.{h,cpp}` keeps the Typesetter.
  - `game/heads_view.{h,cpp}` is HeadsView: STATS.BNI's XGHEAD with STATS.MTI's textures through the page palette, at most 16, spinning at 157 degrees a second, one row or two. The C# draws them in a renderer inset; neither backend has an inset rectangle, so the camera's projection is remapped into the view's rectangle (identical on Linux, the identity on the 3DS's 600 x 360 canvas). The draw sets the camera, an unlit rig, no point lights and no glow quads every frame (AGENTS.md P2).
  - `game/slideshow.{h,cpp}` is Slideshow (MDKS_001-008.GIF, 5 s / 4 s / 2 s). The C# starts it at MDK12.FLC's end, which is #20c's VideoPlayer; until then it does not start, as in the C# without the video.
  - The flow: `GameFlow::skipUnported` stops at the Statistics (their package is 0 in the skip log); `skipScreen` keeps their arm.
  - Linux: `menu_screens` shows them (and the briefing) through StatsScreen; a level's end goes there ("flow: the statistics follow"); the C#'s test options `--stats=N --phase=1-4 --counts=... --towns=N --bloodyes/--nobloodno`, and `--skip-statistics` (the C#'s skip, for the level chain's tests). The sounds reach the SDL sink in a windowed run; a headless run keeps the muted device's accounting.
  - 3DS: `menu_screens_3ds` shows them; the keys are the menus' (any button, B skips, Fire/Jump held runs fast; the prompt: D-pad, A, B — A saves under the offered number); the sounds mix on the ARM11 into `audio_3ds`'s one ndsp channel, opened with the screen and closed with it (the DSP path binds a level's mixer and SNI bank).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#, and the un-cut of the menus and screens. Before this every level's end skipped the statistics ("flow: skipped Statistics (package #20 not ported)"), so the player never saw the level's counts, the debriefing, the before-level save prompt or the next briefing.
- **Evidence:**
  - `tests/scripts/menu_probe` gains the sections `stats-all7`, `stats-score4`, `stats-nogore6` and `slideshow`: the C#'s own StatsScreen through a headless Ui, driven by key schedules at 1/60 s with given counts, its audio device updated after each frame, its `new Random()` replaced by a scripted one, the canvas captured in the renderer's Overlay hook. Each frame prints the page's state (fades, typing, rows, slides, heads), the sounds started, stopped and ended, and the canvas's quads (count and FNV hash; the quads on a page's first frame). `golden/stats_{all7,score4,nogore6,slideshow}.txt` (3896, 2065, 1841 and 26 lines: LEVEL7 at normal speed with gore; LEVEL4 from the Score-O-matic with Escs, 20 heads and a save; LEVEL6 from the debriefing (DEB2FS by town bits 6), fast, without gore, the prompt refused; the slideshow's eight GIFs and its timing); `vm_tests dump-stats <section>` prints the same bytes (`PASS StatisticsMatchTheOracle`). The briefing's `golden/menu_briefing.txt` is unchanged and still matches through StatsScreen.
  - The goldens bite, one mutation at a time: the count-up rate 2 instead of 0.5, a ricochet 1 in 7, no TELETYPE, the rows' places unrounded and the closing prompt's frame drawing the page each fail all7, score4 and nogore6; the heads spinning at 158 degrees a second fails all7 and score4; town bits 6 read as "SS" fails nogore6; the first slide held 3 s fails slideshow.
  - Frames: the Linux headless Score-O-matic with its three spinning 3D heads (frame 300 of `--stats=7 --phase=1 --counts=57,31,9,4,12,20,3` with seventeen Escs), the LEVEL4 debriefing typing (frame 200, `--towns=5`) and the save prompt (frame 258) are BYTE-IDENTICAL (0 of 1 228 800 pixels) to the C# app's at 1280 x 960. The intermission's white fade-in (frame 15) differs by the Vulkan canvas's alpha-squared tint, which #17b fixed in the backend (max delta 64 = 0.25 x 255, exactly that bug's). Pairs (C# left, port right): `docs/evidence/2026-11-20-stats/*-pair.png`.
  - `tests/scripts/menu_frontend_test.sh` section 5: LEVEL3 ends, the statistics show, keys run them through, the prompt saves `4.sav`, LEVEL4 loads; `--stats` starts there. `level_chain_test.sh` runs with `--skip-statistics`. `flow_tests` pins the walk's stop.
  - 3DS: release and harness builds compile; no emulator run here (the parent's).
- **Commit:** this entry's commit.

### The C#-vs-C++ divergences, root-caused; the debris and effects bounces fixed
- **What:** each drift the packages recorded was measured to the first step, field and operation where the C++ stops matching the C#. The findings are in `docs/DIVERGENCES.md` (D1-D7), linked from `OPEN_ITEMS.md` and `PORT_GAPS.md`.
  - **Fixed (port bug, D5):** `Debris::move` and `Effects::move` scaled the bounce as `normal * (dot * 1.4)`. The C# does `(normal * dot) * 1.4`. That cost GUNT_2's explode one debris piece: it lived 10 steps longer than the C#'s, the divergence package 4/8 left open.
  - **Fixed (port bug, D5):** the pieces' orientation step now follows .NET 10's `Quaternion.Normalize(a * b)`: a Vector128 product and a pairwise dot. It is `scripts::quaternionMultiplyNormalize`.
  - **Resolved by package 8 (logic, D3/D7):** HMO_6's extra objects and the L3 fan-room drift. Without the fans' `FanSpark`, the runtime's RNG stream fell behind the C#'s, and HMO_6's turret fired an extra BOLT.
  - **Accepted rounding (owner direction, not changed):**
    - D1: Kurt's walk and aim. The trig table in `Player::facing()` is the ONLY cause.
    - D4: Gunter's yaw. He turns toward Kurt's LUT-drifted feet.
    - D2: L8's XG push. Root motion's `Vector3.Transform` is fused on .NET 10; a verified one-line `fmaf` fix is described, not landed.
    - D6: the stream's 45 pixels. A UV sits exactly on a texel row; the matrix grouping's rounding picks the row.
    - D5: the spin's `CreateFromYawPitchRoll`. It takes .NET's `Vector3.SinCos`, not libm.
  - Test support: the hazards probe and `tick1 dump hazards` take a `flying` token (FNV-1a of every piece's and effect's motion). New golden: `golden/L8_hazards_debris.txt`. `system_numerics_tests` gains the quaternion step.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. The owner doubted that the trig LUT caused the drifts several port agents had blamed on it without testing. The coordinator's re-scope: the LUT stays and rounding-only drift is accepted; logic divergences get fixed with goldens.
- **Evidence:**
  - D1 experiment (reverted): with `cosf/sinf` in `Player::facing()`, 7 walks of 600-900 steps on L3-L8 (`items_probe` vs `tick1 dump items`, feet/yaw/speeds as bits) and the sniper run at start yaws 37/123.5/250 on L3 and L7 all matched the C# with 0 differing lines. With the LUT they differ on 135-871 lines from the first running step (feet.y, 4 ULP).
  - D4: the cutscene probe at 8362320, with XGUNTAM traced. Gunter matches while Kurt stands or walks at yaw 0. He drifts 1 ULP once Kurt walks after a turn (282 trace lines in one 600-step run), and the drift goes to 0 with exact trig.
  - D2: the save probe at 5d1d4ab, with the XG traced. The first difference is XG #1004's `Push.x` at its 140th motion tick, during root motion. The `fmaf` rotation makes the scenario byte-identical in the export.
  - D3: at 5d1d4ab, `L3_save_fan`'s scenario is byte-identical at 200+30 and 1200+60 steps. With the fans' `setSpark` line commented out, the save has 10 objects where the C# has 9.
  - D5: per-piece and per-effect bit dumps of the GUNT_2 run. The first difference is a bounced piece's velocity at s=68, and the effects' at s=66. After the fix, every piece's centre, velocity and ticks and every effect's position, velocity and life match the C# in that run and in `L8_hazards_bang`, `L8_hazards_kill` and `L4_hazards_blast`. The quaternion step was measured against .NET 10 over 2000 random pairs: the old code was wrong on 1225, the new on 0.
  - D6: a fork's capture of the Linux build of 9de8765 against the oracle app (lavapipe, `DISPLAY=:99` in a private namespace). Nudging Kurt's v moves the count 45 -> 35/71.
  - The goldens bite:
    - the old debris bounce fails `L8_hazards_debris` at s=68;
    - the old effects bounce fails it at s=66;
    - the old quaternion step fails `system_numerics_tests` ("row 0 component 2 was 3EF50A3D, .NET 10 says 3EF50A3C").
  - Every existing golden is unchanged and passes.
  - Prior-solution lookup: the Obsidian and Cognee MCP calls failed ("Error POSTing to endpoint"). A read-only grep of `/mnt/nas/Vaults/port-docs` found no prior note on these drifts.

### Package 20c: the INTRO1A splash, MDK12.FLC behind the menu, the end movies, the loading screen
- **What:** the C#'s movie screens, ported operation for operation, on both frontends.
  - `game/intro_splash.{h,cpp}` ports `Menu/IntroSplash.cs`: OPTIONS.BNI's INTRO1A (two palettes, the run-length picture, `Unpack`), the five steps (black -1 s-> palette 1 -3 s-> -2 s-> palette 2 -3 s-> -1 s-> black), `Blend` (weight `MathF.Round(t * 256)`, half to even), any key skips.
  - `game/video_player.{h,cpp}` ports `Menu/VideoPlayer.cs`: Play (an FLC at the original's 34 ms a frame, the first frame at once), PlayMovie (an MVE at its frame time, sooner while its sound runs low), Hold, Brighten (`round(b * 255)` added, at most 255), ShowStill, Stop, Update's catch-up loop, Finish. The C#'s PalettedImage becomes the image's indices and shown palette with a version each; the frontend uploads what moved.
  - `game/end_movie.{h,cpp}` ports `Menu/EndMovie.cs`: MDKEND.FLC with FINISH.BNI's sounds by frame (DOGSHIP looped from 1, stopped at 188; DROP 129, FLYBY 133, EXPLODE1 186 and 196, ENDEXP 194), `Flash` (210-260, white at 233 held 1 s), then MDKBZK.MVE, then the menu; Back gives up.
  - `game/main_menu` gains the C# MainMenu's splash and video: `setMedia(options, data)`, the splash's frame taking the whole frame (its key is the splash's), StartVideo once per menu, `status()`; `splashFrame()` tells the frontend what to draw. Without `setMedia` the menu is #20a's (its goldens are unchanged).
  - `game/loading_screen.{h,cpp}` ports `Menu/LoadingScreen.cs` (LOAD_n.LBB at (200, 25), LOAD_MSG in FONTBIG in the LBB's palette centred at y 260, the bar and its FrameRect; `ScreenView.Fit.Height`). `game/screen_view` gains `layout(view, fitHeight)` (the C#'s `Layout(fit, size)`), a tinted image and a canvas fill.
  - `game/movie_view.{h,cpp}`: the GPU side shared by both frontends (MovieView: a player's picture; SplashView: the splash, by palette updates or by the 3DS's cross-fade).
  - The flow: `GameFlow::skipUnported` stops at the EndMovie, which both frontends now show; GameFinished goes to the end movies, then the menu with the splash. Both frontends draw the loading screen's one frame before each level loads (C# Play).
  - The renderer seam gains `mdk_render_update_paletted` (the C#'s SetIndices/SetPalette on one picture). Vulkan re-makes the index image and the palette image. The 3DS turns the texture into a STREAMED one: an RGB565 store, no mip chain, index 0 black, rewritten in place at the frame boundary from the indices and palette (`pica::streamTexelsRgb565`, host-tested), one streamed texture per boundary, the updates between boundaries collapsing into the newest (drop frames, never stall).
  - Linux: the C#'s `--menu` (the menu without the splash; the splash is the default, as the C#'s), `--splash`, `--end` (Start.EndMovie), and `--capture-loading=PATH` (the loading frame is not a game frame). 3DS: the splash at boot; harness `SPLASH=0` is the C#'s `--menu`; the end movies skip on B, START or A; the START menu's new last row MOVIES HALF RATE (`EnhancedToggles::movieHalfRate`, config `movieHalfRate`).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#, and the un-cut of the screens (row 20). Before this the game booted straight into a menu over MDKOPT, the end of the game ended the run ("game finished"), and nothing showed while a level loaded.
- **3DS cost and the fallback (the owner judges on hardware):** measured on the host (Ryzen 9 5900HX, -O2): an MDK12.FLC frame decodes in 11 us (mean; 322 us for the first, a whole BYTE_RUN) and converts to RGB565 in 198 us (600 x 360 texels). By the usual 50-60x host-to-Old-3DS ratio for integer code with L2 off, that is ~0.7 ms of decode (~20 ms once, at the first frame) and ~10-12 ms of conversion per movie frame, about 30 a second: it fits the menu's frame (nothing else runs) at the C#'s full rate, so full rate is the default. MOVIES HALF RATE uploads every second decoded frame (and always the last one) for the owner's A/B; the decode keeps the 34 ms clock, so the movie keeps its length. The splash costs nothing per frame on the 3DS: its two palettes' pictures are uploaded once each and cross-faded on the GPU with Blend's own weight, which is Blend's arithmetic (a palette blend is per-entry linear, so it commutes with the lookup) up to the framebuffer's rounding. Memory: MDK12.FLC is read whole (632 KB) and decoded a frame at a time into one buffer; the streamed store is 1 MB (1024 x 512 RGB565); the splash's two stores 2 MB, released when the menu closes.
- **Evidence:**
  - `tests/scripts/movie_probe` drives the C#'s own Flc/Mve decoders, IntroSplash, VideoPlayer, MainMenu, EndMovie and LoadingScreen through a real headless Ui at 1/60 s. `golden/movie_{decode,splash,menu,endmovie,loading}.txt` (528, 78, 1012, 849 and 12 lines); `vm_tests dump-movie <section>` prints the same bytes (`PASS MoviesMatchTheOracle`). decode: every frame of MDK12.FLC, pie.flc and shiny.flc (FNV-1a of the indices and the palette; the rewind); MDKEND.FLC and MDKBZK.MVE are absent from the GOG data and both sides say so. menu: 800 frames with no key (the splash's 10 s, then the video to its last frame) and a key that skips the splash. endmovie: the data's (the menu at once), and pie.flc in MDKEND.FLC's place for every frame extra (the sounds, the stop at 188, the flash, the 1 s hold), and Back.
  - The goldens bite, one mutation at a time: a 35 ms frame fails menu and endmovie; Blend's weight truncated fails splash and menu; the step clock carrying its excess fails menu; the splash ignoring keys fails menu; the loop's stop at 187 fails endmovie; a 0.5 s hold fails endmovie; Brighten one short fails endmovie; a DELTA_FLC skip off by one fails decode, menu and endmovie; the text at y 262 fails loading; Fit.Height as Fit.Inside fails loading.
  - Frames: the Linux headless splash at frames 140 and 300 (the logo; the cross-step between the two palettes) and the menu over MDK12.FLC at frames 40 and 240 are BYTE-IDENTICAL (0 pixels, max delta 0) to the C# app's (`--menu [--splash] --original --wait=..`) at 640 x 480. Pairs (C# left, port right) and the level-3 loading screen: `docs/evidence/2026-11-20-movies/`.
  - `tests/scripts/menu_frontend_test.sh` gains the splash (the key that skips it does not choose New Game), `--end` (the end movies, then the menu with the splash) and the loading screen before `--level=3`; its menu runs pass `--menu`, as the C#'s own tests do. `pica_matrix_tests` pins `streamTexelsRgb565` (each texel at its tile slot, index 0 black, the padding untouched). `lighting_tests` pins the new toggle row and its config line.
  - The 3DS release build compiles; no emulator run here (the parent's).
- **Emulator checks for the parent (not run here):** the splash at boot: `make -C mdk_3ds AUTOQUIT=30` (no LEVEL=) -- the INTRO1A logo fading in, the publisher text at ~5 s, then MDK12.FLC behind the menu; `CAPTURE=300` is mid cross-fade. The menu's video alone: `make AUTOQUIT=20 SPLASH=0 CAPTURE=40`. The end movies: `make AUTOQUIT=40 FIXED=1 LEVEL=5 AT=465,-6,-2263,0 EVENT=81` -- "game: finished; the flow shows EndMovie", "flow: the end movies (end movies: done)", then the menu with the splash. The loading screen: any `LEVEL=` run shows LOAD_n's picture, "Loading" and the bar while the level loads ("flow: the loading screen of level N").
- **Integration with #20b (the slideshow):** `MainMenu` now owns #20b's `Slideshow` and starts it from the player's Finished (`video_.setFinished(&MainMenu::videoFinished, this)`, the C#'s `_video.Finished += _slideshow.Start`), keeping the video's last frame as image 0; its Update runs after the video's, a key resets it, its image is shown on the player (`showSlide`, the C#'s Next -> ShowStill) and the bare first slide hides the items (status "main menu: slideshow"). No C# probe runs the menu long enough to print it, so `movie_tests`' `checkSlideshowStart` pins it against Slideshow.cs's rules (end -> image 0 -> 5 s -> MDKS_001 on the player without the items -> a key gives way to MDKS_002 and chooses nothing -> past the last slide, the last frame again); removing the hook fails it (five checks).
- **Commit:** this entry's commit.

### Every package integrated; smoke pass; main fast-forwarded
- **What:**
  - An integrator agent landed ten finished packages as a linear series ending at c9b7292e, in order: #18b stream screen, #7 sniper view, #12 ledges, #9 rides, #10 snowboard, #11 bomber, #17b fall screen, #20b statistics, the drift fixes, #20c movies.
  - It fixed three interaction bugs on the way:
    - On the 3DS, the scope camera overrode the air strike's camera.
    - The rides package's `canSnapshot` fix wasn't in its commit.
    - On Linux, the statistics screen re-read typed text that the cheats had already taken.
  - It also wired the cross-package hooks: the scope's strike-target check, and the slideshow starting from the menu video's end.
  - The working branch was fast-forwarded to c9b7292e. Then, after the smoke pass, local `main` was fast-forwarded to c9b7292e. That was a clean fast-forward: main was an ancestor, 93 commits behind. Nothing was pushed.
- **Why:**
  - The owner's "do 1 - 4" plan: drain the queue, run the gates and a smoke pass, fast-forward main locally, keep working on the experimental branch.
  - The owner's direction to port all gameplay first.
- **Evidence:**
  - All five gates passed on every combined tree the integrator built.
  - The smoke pass and every per-package emulator check are in `docs/evidence/2026-11-21-mandarine-pass.md`. Two checks there were inconclusive, because their walk scripts were tuned in the C# and the 3DS's accepted trig rounding shifts the aim: the bullet-hole shot and the bomber mount. They go to the playthrough pass, with new harness shortcuts.
- **Commit:** this entry. Main points at c9b7292e.
- **Next:** the leftovers (the cutscene save check, the save prompt after the level-8 stream, the 3DS slideshow stall, harness shortcuts), then level-by-level playthroughs in Mandarine, then the hardware session at the end once ../forsaken is done.

### The Linux-binary suites refuse a stale binary
- **What:** a new suite step, `tests/scripts/linux_binary_fresh_test.sh`, runs before the Linux-binary suites in `make -C tests/scripts test`. It fails, naming the rebuild command, when any `mdk_core/src` or `mdk_linux/src` source is newer than `build-linux/mdk`. With no binary it skips, as those suites do.
- **Why:** those suites run `build-linux/mdk` as it is on disk, and nothing rebuilds it. A stale binary reports the current tree's checks with an old program: an unknown new flag reads as "the run exited 1", and every log expectation after it fails. That happened three times on 2026-11-20:
  - the walk-harness merge;
  - the stream screen's chain;
  - the checkpoint commit 2029db50, where the suite went red at a tree that is green with a fresh build.
- **Evidence:**
  - Passes on a fresh build.
  - With `mdk_linux/src/main.cpp` touched, it fails and names the file and `cmake --build build-linux -j8`.
  - After the rebuild it passes.
  - The suite at 2029db50, rebuilt, is green (exit 0).
- **Commit:** this entry.

### Leftovers (2026-11-20): no save while a cutscene runs
- **What:** `ScriptRuntime::canSnapshot` (`mdk_core/src/scripts/script_snapshot.cpp`) gains the C#'s `Cutscene == 0` term. It is now `ScriptRuntime.Snapshot.cs:24-26` term for term: no cutscene, the level not over, no EndLevel, no air strike out, not riding, Kurt alive, in an arena. Package #19 had left the term out because #13's cutscenes were not in yet; they are.
  - Test support: the cutscene probe and `tick1 dump cutscene` take a `snap` token that adds a `can=` column (`runtime.CanSnapshot()`). Without the token the lines are as before, so the existing `L*_cut_*` goldens are unchanged (re-run against the probe: identical).
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. Without the term, F2 on Linux or the 3DS pause menu's save during Gunter's, the dog's or a boss's cutscene wrote a save the C# refuses (Kurt frozen and hidden, the cutscene's camera mid-shot).
- **Evidence:** `golden/L5_cut_snapshot.txt` (`cutscene_probe 5 110 at:465:-6:-2263:0,ev:40:61,ev:100:53,show:36,snap`): `can=True` before Gunter's cutscene, `False` on each of its 60 steps, `True` once 53 ends it; `tick1` prints the same bytes (`PASS L5_cut_snapshot`). The golden bites: without the term, steps 40-99 read `can=True` and the case fails at s=40.
- **Commit:** this entry's commit.

### Leftovers (2026-11-20): the save prompt after the LEVEL8 stream
- **What:** the C#'s SavePromptScreen (`Flow/Game.cs:670-694`), shown by both frontends where they skipped it.
  - `game/save_prompt_screen.{h,cpp}`: `SavePromptScreen` (open: `_state.Save(SaveKind.LevelStart)` offered under `LevelFlow.SaveName(level)`, "6"; frame: the prompt's Update, then `Closed ? Event.Play : Event.None`; draw) and `drawSavePrompt`, SavePrompt.Draw on black in FONTBIG. `StatsScreen::drawPrompt` now calls the same function, so the two prompts share one drawing (#20b's, unchanged).
  - `GameFlow::skipUnported` stops at `Screen::SavePrompt` (shown, package 0); `skipScreen` keeps its Esc arm (Event.Play), as `tests/scripts/flow_probe` closes it.
  - Linux (`menu_screens.cpp`, `main.cpp`): the prompt is a front screen after the Gunter stream (menu keys and typing, as the statistics' prompt), then LEVEL5; `--skip-save-prompt` takes the Esc arm before its first frame (a test aid, as `--skip-statistics`). 3DS (`menu_screens_3ds.cpp`, `main_3ds.cpp`): the same screen; D-pad, A (yes, then save under "6": no keyboard), B (no). A harness `MENU=...Menu.Back@t` closes it.
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#. After LEVEL8 the game now offers the save the original offers before LEVEL5, instead of going straight on.
- **Evidence:**
  - `level_chain_test.sh`: arms 1-3 pass `--skip-save-prompt` (the chain's line is now `flow: skipped SavePrompt (--skip-save-prompt)`; its frame numbers are unchanged); new arm 4 runs `--level=8 --event=1 --press=Menu.Accept@8.5,Menu.Accept@9`: the prompt opens after the Gunter stream (health 63) offering "6" at 8.15 s, Yes, Enter, `Saved game 6: level 5`, `6.sav` is the C#'s light save (`"type":3,"level":5,"health":100`), and LEVEL5 (MUSE_1) loads.
  - `flow_tests`: LEVEL8's walk now stops at the SavePrompt with one screen skipped (the stream), LEVEL5 already entered, and the prompt's Esc is Play.
  - A 640x480 headless capture of the prompt (Save Game? / Yes / No, "Yes" grown) looks as the statistics' prompt does.
  - The goldens bite: with `skipUnported` skipping the prompt again, `flow_tests` fails ("LEVEL8 stops at the save prompt") and level_chain arm 4 fails (no prompt line, no 6.sav).
  - 3DS release build compiles; no emulator run here (the parent's).
- **Emulator check for the parent:** `make -C mdk_3ds AUTOQUIT=120 LEVEL=8 EVENT=1 FIXED=1` -- the level ends at 1 s, the Gunter stream plays (~31 s), then "flow: the save prompt before level 5 (offering "6")" and the prompt on black; with `MENU=Menu.Accept@1,Menu.Accept@2` (the menus' clock starts at the prompt) it logs "flow: the save prompt closes ... (saved game 6)" and LEVEL5 loads; `sdmc:/3ds/mdk/saves/6.sav` appears.
- **Commit:** this entry's commit.

### Leftovers (2026-11-20): the 3DS menu's slideshow and video off the main thread
- **What:** the owner's rule (no main-thread stalls) for the main menu's two mid-screen loads on the 3DS.
  - `game/async_read.h`: `AsyncRead`, a frontend's file reader lent to a screen (request by tag with optional work run on the reader's thread, poll by tag, cancel). `Slideshow::setReader` / `VideoPlayer::setReader` / `MainMenu::setReader`.
  - `Slideshow`: with a reader, start() asks for MDKS_001 only; each update takes at most one arrived slide and asks for the next, in Load's order with its stop; an image whose successor is not here stays up (what is resident shows). The decode runs on the reader's thread (`formats::Gif::decodePacked`, a packed block; `fromPacked` on the main thread is a copy). A read still out is cancelled with the slideshow.
  - `VideoPlayer::play`: with a reader, MDK12.FLC is asked for and started by the update it arrives in (the C#'s Play then Update); MDKOPT shows until then; retried while the reader is full; cancelled by stop() or the player's end. EndMovie's player has no reader (unchanged).
  - 3DS: `AsyncFileReader` gains `kChannelFile`, `requestFile` (with the work step), `pollTag`, `discard` (a read in progress is freed by the worker when it ends) and `running`; render.h's `mdk_render_has_file_reader` / `read_file_async` / `poll_file_read` / `cancel_file_read` (the desktop and the format tests' stubs answer false); `menu_screens_3ds.cpp` lends it to the main menu and logs the slide load's start and end.
  - Without a reader (Linux, the host goldens) both read at once, as the C#: `golden/movie_*.txt` and `stats_slideshow` are unchanged.
- **Why:** the owner's rule (no main-thread stalls; decode off-thread). The 3DS read and decoded the eight MDKS_*.GIF (~1.7 MiB decoded) in the one frame the video ended -- by the host measurement (1.4-2.1 ms a slide, ~14 ms all) ~0.7-1 s on an Old 3DS -- and read MDK12.FLC (632 KB) in the frame the splash ended.
- **Evidence:** `movie_tests`' checkLentReader (a fake reader, 3 polls of latency, its work run as the thread would): MDK12.FLC asked for, not read, nothing shown until it lands, then it plays; at the video's end no slide read or decoded; at most one slide a frame; the C#'s slides byte for byte in Load's order (against a Slideshow loaded at once); every decode done as the reader's work; all in before the first is due; on a slow card the video's last frame stays past 5 s and slide 1 shows the frame it arrives; reads still out are cancelled with the slideshow and the player. Bites: the slideshow loading at once fails 4 checks; showing an image whose successor is missing fails 1; the FLC read at once fails 4; the decode left on the main thread fails 4.
- **Found and not changed** (see OPEN_ITEMS): the front screens' `loadAssets` (MDKFONT.FTI, OPTIONS.BNI, STATS.BNI: ~2.7 MB) at each entry, and the statistics', fall's and end movie's loads at their screens' open -- transitions, not stalls inside a running screen; the statistics' one picture per page.
- **Emulator check for the parent:** `make -C mdk_3ds AUTOQUIT=60 SPLASH=0` (no LEVEL=): the menu over MDK12.FLC (~20 s), then the log's "menu: slides loading off the main thread at frame N (0 loaded)" and, a few frames later, "menu: slides loaded at frame M (8 loaded)"; the first slide shows 5 s after the video's end, without the items (CAPTURE= at ~frame (video end + 320)).
- **Commit:** this entry's commit.

### Leftovers (2026-11-20): harness shortcuts for the set pieces (GIVE=, RIDE=, AIM=)
- **What:** test aids that start Kurt at a set piece, for the parent's emulator playthroughs. `game/harness_aids.{h,cpp}`, shared by both frontends; the first level's only, as the C#'s test options.
  - GIVE=SW_BONES[,...] (Linux `--give`): the pickups collected at spawn (`Kurt::collect`, the items probe's `give:`).
  - RIDE=XE|XD2|XD|XSNOWB|X_STRIKE (Linux `--ride`): from 1 s on, Kurt mounted on the nearest live one of the model in his arena through the ported Rides code -- new `Rides::mount`, TryMount's dispatch for one object without the touch scan: a walker by RideWalker (the C#'s `--ride`, RideTest.Start), the board and a bomber once rideable. In DANT_5 an XE not rideable yet is called first, as the C#'s RideTest.StepBomber calls it (DANT_5 group 16 hit by the chain gun); it lands and is mounted ~9 s later. Gives up (logged) after 30 s.
  - AIM=yaw,pitch (Linux `--aim`): Kurt's yaw at spawn, and the scope's yaw and pitch the first step he snipes (entering the scope resets its pitch), so a shot does not depend on turns rounded through the trig table.
  - 3DS: `MDK_HW_GIVE/RIDE/AIM` (`mdk_3ds/Makefile`'s harness section, with the four set pieces' command lines), compiled only under AUTOQUIT; `build_cia.sh` refuses GIVE/RIDE/AIM in the environment and the ELF literal "main: harness aids". Linux: the strike scene's start and end are logged ("strike: the scene plays at frame N").
- **Why:** the owner's 2026-11-20 direction to port all gameplay from the C#: the parent checks the set pieces (the bomber, the XD2, the air strike, the bullet holes) in Mandarine, and reaching them by walking costs minutes and depends on LUT-rounded turns.
- **Evidence:** `tests/scripts/harness_aids_test.sh` (in `make -C tests/scripts test`): the XD2 mounted at 1.02 s and walked; the XE called, landed and mounted (XE_9000 in DANT_5); Bones given and the scope aimed at yaw 0 pitch 1.25 -- the shot plays the strike scene (without --give the same shot does not); the scope aimed at XGUNTAM exactly (`golden/L8_holes_guntam.txt`'s first aim). With `Rides::mount` refusing everything the XD2 and XE arms fail (3 checks). `linux_arg_parse_test.sh` refuses a ride that is no ride, an aim without a pitch or past the scope's 50 degrees, and an empty pickup name, and accepts the three together. A 3DS harness build with GIVE, RIDE and AIM compiles and carries the literal; the release ELF does not. Linux captures (scratch): the bomber's top-down view with the bomb count at 8 after two drops, the XD2 walking, X_STRIKB full screen, the scope on XGUNTAM.
- **3DS lines for the parent** (`make -C mdk_3ds clean` first; FIXED=1 so WALK frame f is step f):
  - the bomber: `make -C mdk_3ds AUTOQUIT=90 LEVEL=7 AT=100,2320,-60,90 ARENA=DANT_5 RIDE=XE FIXED=1 WALK='fire@800-802;turnright@820-840;fire@840-842;forward@850-865;fire@866-868'` -- "harness: RIDE=XE: none rideable yet; called ...", "mounted XE_9000 in DANT_5 ..., 9.88 s in", the top-down view, bombs from frame 800.
  - the XD2: `make -C mdk_3ds AUTOQUIT=60 LEVEL=7 AT=45,4868,-25,90 ARENA=DANT_9 RIDE=XD2 FIXED=1 WALK='forward@120-200;turnleft@200-230;forward@230-280'`.
  - the air strike: `make -C mdk_3ds AUTOQUIT=60 LEVEL=5 AT=250,121,-1622,0 GIVE=SW_BONES AIM=0,1.25 FIXED=1 WALK='sniper@20-22;fire@80-82'` -- X_STRIKB full screen from frame ~81.
  - the bullet holes: `make -C mdk_3ds AUTOQUIT=60 LEVEL=8 AT=20,3360,-360,0 ARENA=GUNT_10 AIM=123.80164,-26.158365 FIXED=1 WALK='sniper@150-152;fire@190-200'` -- BHOLE stamped on XGUNTAM's body.
- **Commit:** this entry's commit.

### Hardware session (2026-11-21): the PROFILE=1 build compiles again (Kurt's held draws in the arena table)
- **What:** the owner handed the Old 3DS appliance back for the end-of-project hardware session. Its first OG profile build (`make -C mdk_3ds AUTOQUIT=90 LEVEL=3 PROFILE=1`) did not compile: `main_3ds.cpp` read `KurtSprite::StreamStats::standIns`, which E12 (e8c49e4e) replaced with the hold (`holds`, `holdMisses`). The arena-entry table's `kSI` column now counts Kurt's held draws (`holds + holdMisses`: draws whose wanted frame was still being read); `HarnessArenaSample::kurtStandIns` is renamed `kurtHolds` and the table's legend says "Kurt held draws".
- **Why:** every OG profile of the session needs this build; and the gates build the release and harness variants but never `PROFILE=1`, so the merge's bit-rot went unseen for a day. (Open: a compile-only gate for the PROFILE/CAPTURE variants.)
- **Evidence:** `make -C mdk_3ds AUTOQUIT=90 LEVEL=3 PROFILE=1` builds; the profile runs that followed came back FRESH on old3ds-lan167 (CFGU model 0, 268 MHz, L2 off, stereo on). All five gates green.

### Level-by-level emulator playthrough (2026-11-21, Sonnet pass)
- **What:** walked levels 3, 4, 8, 5, 6 and 7 in Mandarine, arena by arena (start arena plus the arenas that matter, entered with `AT=`/`ARENA=` at points read from each level's DTI), the ledge grab, the chain's transitions (stream, statistics, save prompt, fall, level end, game end -> menu) and the menu slideshow. One bug found and fixed: `mdk_3ds/tools/stage_romfs.sh` never staged `MISC/FLIC/`, so the 3DS main menu had no MDK12.FLC video and the slideshow (which starts when the video ends) never ran; it now stages `misc/flic/mdk12.flc`. One scene stays inconclusive (the GUNT_10 bullet-hole shot).
- **Why:** the owner's direction to finish testing in the emulator before the end-of-project hardware session, now that every C# system is ported.
- **Evidence:** `docs/evidence/2026-11-21-mandarine-pass.md`, section "Level-by-level playthrough (Sonnet pass)" (a table per level with the exact commands). The ledge grab ends at the C# golden's feet (-1638.6,239.0,-653.3). The chain runs reach every screen between levels. The menu run after the fix shows the slides over the menu (`/tmp/kilo/mdk-play-menu3.png`). The game's chain order is the C#'s 7, 6, 3, 4, 8, 5.
- **Commit:** this entry's commit.

### Hardware session (2026-11-21): the baseline, E11/E14 on the console, and a MONO=1 harness switch
- **What:** step 1 is the Old-3DS baseline of levels 3/4/8/5/6/7, with a capture of level 3. Step 2 is E11 (baked light) and E14 (workers on core 1), each replayed onto the tip on a throwaway branch and profiled. New: `make -C mdk_3ds AUTOQUIT=90 MONO=1`, which draws one eye whatever the 3D slider says (`03_frame.inc` passes slider 0 to `pica::eyePlan`; the profile line reports `stereo=off(MONO=1, slider ignored)`). It is harness-only, like DRAWDEDUPE=0.
- **Why:** the owner's end-of-project hardware session (full test, profile, the parked A/Bs, then optimisation). Step 2 showed the frame's 13–16 ms `end` span is the per-eye command replay, CPU work that stereo doubles. The appliance's slider is up and nobody is there to move it, so the stereo cost needs a build switch.
- **Evidence:** `docs/evidence/2026-11-21-hardware-session.md` steps 1–2:
  - all runs FRESH;
  - baseline steady means 35.6/16.7/42.5/33.5/22.3/26.9 ms;
  - E11 looks the same on hardware (mean diff 0.31) but moves the frame by −1.4 to +0.9 ms, inside the run-to-run spread, so it stays parked;
  - E14 runs on core 1 (cores 2 and 3 refused on the Old 3DS) with no frame gain at idle.
  - A MONO=1 PROFILE build compiles; all five gates are green.
- **Commit:** this entry's commit.

### Hardware session (2026-11-21): hw_cycle.sh read a good capture as missing (SIGPIPE under pipefail)
- **What:** `hw_cycle.sh`'s capture check now uses `grep -qF ... <<< "$SESSION"` instead of `printf '%s' "$SESSION" | grep -qF ...`. `hw_cycle_selftest.sh` gains a case, `capbig`: the screenshot line early in a session larger than a pipe buffer. The selftest now runs 19 cases.
- **Why:** step 3's level 4 capture was written (`screenshot: wrote sdmc:/3ds/mdk/hwcap.bmp.log`) but read as CAPTURE MISSING.
  - grep -q exits at its first match. printf, still writing the 48 KB session, dies of SIGPIPE, and under `set -o pipefail` the `!` takes the failed pipeline as "no match".
  - It is the same trap the script already documents for the payload check (line ~77).
  - Step 3 also closed two playthrough items on hardware. The slideshow log lines print (the agent read a 25-line tail). GUNT_7 and DANT_7 are dark in the game itself: the Linux original and enhanced looks match the 3DS.
- **Evidence:**
  - The selftest is 19 PASS / 0 FAIL.
  - The non-vacuity run, with the parent script as HW_CYCLE_UNDER_TEST, fails `capbig` (expected rc 0, got 1). It also failed "a timed-out run kept nothing to read afterwards" once; that case passes on the fixed script and has nothing to do with this change, so it is a timing flake to watch.
  - Captures and the Linux comparisons are in `docs/evidence/2026-11-21-hardware-session.md` step 3.
  - All five gates are green.
- **Commit:** this entry's commit.

### Owner play test (2026-11-21): the scope zooms on X/B; hw_cycle pulls beside its --out
- **What:**
  - `defaultControlBindings` gives zoom_in=X and zoom_out=B.
  - The new `input3dsScopeButtons` runs in main after the poll, only while `player.sniping()`. There, forward/back read only buttons NOT also bound to a zoom key, so X zooms instead of tilting (the circle pad already tilts the scope).
  - `input_3ds_tests` covers the new defaults and the scope rule, including that controls.ini's own zoom buttons keep forward's tilt.
  - `hw_cycle.sh`'s pull file is `$OUT.pull` instead of the fixed `/tmp/mdk-hw-cycle.pull`.
- **Why:**
  - The owner's first play of the release build on their New 3DS: "when in sniper mode X and B should zoom in and out (as the analogue stick can move the camera around)".
  - The pull path: a selftest running at the same time as a console run made the console run read the fake console's log (hardware evidence step 4).
- **Evidence:** the input tests (the digital-map table now expects X and B to also press zoom in/out), the 19-case hw_cycle selftest, and all five gates green.
- **Owner's console:** their `sdmc:/3ds/mdk/controls.ini` was written by an older build and says `zoom_in=none zoom_out=none`, which overrides the new defaults. Edit those two lines to `X` and `B`, or delete the file so the next run writes the defaults.
- **Commit:** this entry's commit.

### PAUSE AND HANDOFF (2026-11-21): what is left
The owner paused the session (weekly usage) to hand the project on. State at this entry's commit: everything above is committed. Local `main` = debef918 (fast-forwarded today), no push.

**1. The arena-entry STUTTER: the top priority, owner-reported.** From the owner's first play test: "really really bad stuttering ... clearly loading textures in and out of RAM ... there should be a cache and thrashing should not be occurring." Not yet measured or fixed. What is known:
- **Three layers can stall or thrash on an arena entry:**
  - (a) `mdk_core/src/game/arena_stream.{h,cpp}`: ONE MTO arena's texture pixels are resident. A switch frees the old arena first, then streams 32 KiB a frame. A drawn arena whose stream isn't done is finished at once, blocking (counted as a stall).
  - (b) GPU-texture LRU eviction (`mdk_3ds/src/render/c3d/04_textures.inc` `evictTextures`). An evicted texture is remade from its source on the next draw.
  - (c) The HD replacements (04_textures.inc "THE HD STREAM"): `kHdBudgetBytes` = 6 MiB (`01_types.inc:122`), largest 341 KiB, so more than ~17 large replacements in view churn.
- **All budgets were sized for the Old 3DS (64 MiB).** The owner plays on a New 3DS (124 MiB for homebrew, main heap capped by the 96 MiB OS_HEAP_AREA). These are linear FCRAM budgets, not VRAM: both models have the same 6 MB VRAM, and the textures here live in linear memory. So the New 3DS can afford far larger, never-thrashing caches; the Old 3DS still needs bounded ones.
- **Owner's ideas:** a cache that never thrashes, async loading, show small mips while the 512x512s load. Owner rules: no main-thread stalls (async I/O, decode off-thread, time-budgeted uploads, show a resident fallback), memory over texture precision, performance over accuracy, both console models must work.
- **Method:** measure FIRST on the appliance with the arena-entry table. The level 7 route over two doorways (09c8ed80): `make -C mdk_3ds AUTOQUIT=90 LEVEL=7 FIXED=1 PROFILE=1 WALK='forward+turbo@60-260;turnright@270-307;forward+turbo@320-552;turnleft@562-599;forward+turbo@612-720;turnleft@730-770;forward+turbo@785-990;turnright@1000-1035;forward+turbo@1050-1300'`, then `hw_cycle.sh --profile`. Run it with HD on and with `TOGGLES=enableHdTextures=0`. Find the layer, then design: e.g. budgets from free memory at boot, keep the corridor pair's arenas resident across a doorway, prefetch the neighbour from the scripts' second-arena/opcode-223 signal, never block on an HD copy.
- **Partial work:** an agent started on this and was stopped by the pause. It left UNCOMMITTED, UNVERIFIED instrumentation edits in `.claude/worktrees/agent-aa9c0555e90e42ef9` (Makefile, main_3ds.cpp, harness_3ds.{h,cpp}, 01_types.inc). Read them or discard them; nothing depends on them.

**2. Ship the zoom fix to the owner.** Build a release `.3dsx` and upload it to the owner's New 3DS (ftpd-pro :5000; its DHCP address moves, it was 192.168.4.90 today; list the SD to confirm) at `sdmc:/3ds/mdk.3dsx`, and fix their controls.ini as above.

**3. Performance (hardware evidence steps 1–4).**
- Old-3DS steady frames at spawn, stereo on: L3 35.6, L4 16.7, L8 42.5, L5 33.5, L6 22.3, L7 26.9 ms.
- On level 8, stereo (−9 ms), lighting (−7.6) and sky shadows (−5) are the costs. With everything off it is still 2 vblanks, CPU-bound: sim ~6.5 ms and draw queueing ~7.4 ms. The `end` span is the per-eye command REPLAY (CPU), not GPU wait.
- **Next:** profile the replay and the draw queueing (the dedupe counters in the profile log); level 5 combat runs the script runtime at ~2.2 ms per step and 4–5 steps per frame. The owner decides which toggles stay on the Old 3DS by default, from step 4's table.
- **E11 (baked light)** `exp/hw-e11-rebased` 81832d85: it looks the same on hardware but saves no frame time. Parked.
- **E14 (workers on core 1)** `exp/hw-e14-rebased` 15a50cf6: no audio starvation (dspdropped 0, restarts 0) and no frame gain at idle. It meets the owner's merge condition; the owner decides.

**4. Still open from the port.**
- The bullet holes on level 8's GUNT_10 turret: inconclusive on every platform (the AIM shortcut's pitch is the suspect; compare a C# viewer frame).
- Owner decisions: noclip "down" button, the sniper round-camera insets on the 3DS, and the boss intros aiming at the origin (needs the original EXE in Ghidra).
- The ends of levels 6 and 7, and doors/lifts/pickups, were only covered by teleports in the emulator playthrough; play them on hardware.
- A compile-only gate for the harness variants (PROFILE, CAPTURE, MONO): `PROFILE=1` bit-rotted unseen for a day.
- The frontend refactor (main_3ds.cpp sprawl) waits until after the performance work.
- CIA packaging and testing come last.

**5. Worktrees and branches from today** (all local, under `.claude/worktrees/`): `hw-session` (detached at dca4a031, used by the console runs), `hw-e11`, `hw-e14`, `agent-a929628fc005c0d8f` (the playthrough, merged), `agent-aa9c0555e90e42ef9` (stopped stutter work). The console runs' raw logs are in the session scratchpad (`scratchpad/hw/`), which a reboot clears. The numbers that matter are copied into `docs/evidence/2026-11-21-hardware-session.md`.

### ARENA-ENTRY STUTTER — root cause and fix (2026-11-22)

**Root cause (measured, not inferred).** The ~1.7 s stutter on arena entry is
`mdk::enhancedLighting()` running on the arena-change frame in
`main_3ds.cpp`. It re-walks the sky panorama — 1804x360 = 649,440 pixels,
three `powf` each (~1.95 M powf) — every time the arena changes. The HD-on
profile (`/tmp/kilo/hw-l7-hdon2.log`) shows `light: arena CDANT_1` /
`light: arena DANT_2` landing immediately before `STALL 1736 ms at frame 224`
and the frame-1137 stall; the arena walks (544–1266 triangles) are negligible
by probe. A host probe put the rebuild at 14 ms on x86 — the powf is what does
not scale to the ARM11.

**Fix (`a98e7c4b`).** `level_light.cpp` now builds the 256 linear palette
colours once per palette (keyed on the palette's own bytes) and the panorama
loop indexes that table directly. Bit-identical by construction (same powf,
same inputs, memoized): the probe's rig bits match to the bit, the
`EnhancedLightingMatchesTheOracle` test passes, and the pinned L3_f1 capture
is byte-identical to the reference golden (`cpp=58615fc8`).

**Also this batch.** `fde6f026` UNLOCK= harness aid (frees locked doors on a
schedule; the corridor route needs it); `42ee7a22` the make/import tick spans
become profile-build-only (review finding: an SVC per texture make does not
belong in the shipped path). Independent adversarial review (deepseek vs qwen
builder) raised the per-pixel-memcmp defect that the first cut had — the
validation is hoisted out of the pixel loop per its finding.

**Pending.** Hardware verification: the profile payload (LEVEL=7 FIXED=1
PROFILE=1 AT=0,380,15,90 UNLOCK=200 HDROMFS=1, 131 MB, chainload verified) is
built and staged in the worktree; the console is with the forsaken agent by
owner instruction 2026-11-22. When it frees: `hw_cycle.sh --profile` and
confirm no `STALL` at frames 223/1137 and the change-frame draw is tens of ms.
The HD-off comparison run is still owed too.

### ORIG PACK UNCOMPRESSED (2026-11-24): the packed-original import was the LZ decode

**What.** `arena_etc1_convert.py` encodes the orig pack with `tex3ds -z none`
(SETTINGS gains `z=none`, so an existing LZ pack is re-encoded, not kept).
PROFILE builds time each packed-original read (`packread`) beside the existing
`texmake` import time.

**Why.** The mid-tunnel 300-400 ms frames were several packed originals made
synchronously on one frame. Measured A/B on the Old 3DS (same route, same ETC
blocks byte for byte): import 690 ms (LZ) vs 37 ms (none) for 39 makes; p99
61.9 -> 55.5 ms; frames > 33.3 ms 157 -> 133. RomFS +16 MiB (.3dsx 161.7 MB).
Evidence: `docs/evidence/2026-11-24-orig-pack-uncompressed.txt`.

**Still open.** The RomFS read (11-27 ms a make) is still on the main thread:
the next increment moves it to the AsyncFileReader (request at door intent,
publish at the frame boundary under a budget, completion after the frustum
cull only as a last resort).

**Known pre-existing defect.** `make -C tests/scripts test` fails on the
committed HEAD `f1083ef3` as well: `c3d_frame` adjudicates only 148 of 157
mutation arms (nine index-expansion / 16-bit-store arms whose mutations no
longer apply or are no longer caught). Not caused by this batch; not yet fixed.

### PACKED ORIGINALS OFF THE FRAME (2026-11-24): async reads, requests ahead, object warm; menu video

**What.** Packed originals are request-then-publish on the AsyncFileReader
(new orig channel, rank-ordered worker, a slot kept for Kurt/menus); imports
at the frame boundary under a budget; a draw-time make only after the frustum
cull, as a last resort. Requests ahead: script-hidden arena batches, a re-ask
of evicted ones for the drawn pair, and an object warm over every model the
level can spawn. Hints never evict and answer from the name index only. The
menu's streamed pictures no longer finish a discarded palette expansion.

**Why.** After the uncompressed pack, every in-play hitch frame was a
synchronous RomFS read (11-27 ms each) on the frame a texture was first
drawn; the profile's paths named them (arena surfaces, then objects).

**Evidence.** `docs/evidence/2026-11-24-async-packed-originals.txt`: Old 3DS
L7 walk, in-play texture reads 30 -> 0 after the level-start frame; frames
549 (148 ms) and 771 (87 ms) no longer hitch; p99 55.5 -> 52.8-53.9. Menu
first frame 554.8 -> 269.0 ms, reopen 392.5 -> 102.1 ms. Independent Opus
review, three rounds, final COMPLETE.

**Still open.** Level-start frame (392 ms: the starting room's reads; finish
them on the load screen); music reads in the simulation (up to 75 ms);
menu background/font atlases' whole-image expansion steps; with an HD pack
installed the object warm answers nothing (name index is skipped).

### EXPANSION FILTER + MIP CHAIN SLICED (2026-11-24): no whole-image step

**What.** The chunked expansion's stage 1 (pica::prepareForFiltering) and
stage 2 (pica::buildMipChain) advance a row of tiles at a time across pump
steps (FilterCursor, kChunkFilterTexels = 16384); the whole-image functions
are the step functions with an unlimited budget (one implementation).

**Why.** Non-packed large textures (sky 1024x360/780x360, font atlases,
menu background, the 64x704 corridor strip) ran each stage over the whole
padded image in one step: 74-211 ms frames after level start and in the menu.

**Evidence.** Bit-identical: a new PicaMatrix test compares the sliced walk
at budgets 1/300/16384/100000 against the whole-image result and an
independent per-texel oracle over 13 sizes x 3 patterns (non-vacuous: three
deliberate breaks each turned it red); HEAD vs new over 33 cases hash-equal.
Old 3DS L7 walk (.git/hw-logs/2026-11-24-slice1.log): frame 17 211 -> <50 ms,
worst of frames 2-30 211 -> 68 ms; p99 52.9. Gates green; c3d_frame 148/157
and main_3ds_flow unchanged from HEAD (pre-existing).

**Still open.** 50-68 ms `begin` frames 18-29 (three 16384-texel steps a
frame; the mip steps cost more per texel than the row steps) -- tunable.

### MUSIC PREFETCH OFF THE FRAME (2026-11-24): reader-thread reads, sliced decode

**What.** SoundBank's prefetch reads go through the AsyncFileReader (new
kChannelMusic, one original-sized step per request; kSlots 5, the streams
test only their own HD+orig slots against kStreamSlots); the decode is sliced
on the main thread (kDecodeStepSamples 32768/frame) straight from the read
bytes (Wav::locate, pcmToSamples). A track wanted before it lands still falls
back to a counted read+decode. The 60-frame release/re-prefetch runs in every
build (it was under log3dsPeriodic()) and keeps the bubble's track.

**Why.** Each prefetch step read on the main thread (11-17 ms a frame through
the corridor crossing) and the last step decoded the whole track (74.9 ms at
frame 799).

**Evidence.** Old 3DS L7 walk (.git/hw-logs/2026-11-24-music1.log, music2.log):
the crossing's music span 11-17 ms + 74.9 ms -> 0.1 ms, worst main-thread step
1.7 ms; TRACK9/TRACK11 arrive in 8 reader reads + 16 slices; p99 52.9 ->
49.9 ms. Host: audio_stream tests (every level 3-8 track sliced == whole;
reader path non-vacuous). Independent Opus review COMPLETE; M1 (stream slot
math), M2 (bubble track kept), L1 (no heapProbe on track-in) fixed.

**Still open.** Crossing frames 59-77 ms: the sliced door build (`sync`
15-20 ms) and the effects warm (17-19 ms); frames 783 (end span 80 ms) and
796 (116 ms, spans small) are not yet attributed.

### MEASURED AND REVERTED (2026-11-24): chunk threshold 32768 -> 4096

Frame 650 of the L7 walk (129 ms, fx 82 ms) is the first explosion's effect
sprites made whole in the effects draw: `texmake 32x960 expand 42.7 ms`, `16x480
expand 11.0 ms` -- the 32x960 strip (30720 texels) is under both the backend's
kChunkMinTexels and the effects warm's 32768 cut. Lowering both to 4096 removed
frame 650's spike but made the corridor crossing worse (frames 793-799 59-77 ->
85-114 ms; >33.3 ms 161 -> 182; p99 49.9 -> 52.2; texture-make total 990 ->
1415 ms): far more textures went through the sliced pump. Reverted
(.git/hw-logs/2026-11-24-fx1.log). Also measured: skipping the content hash for
>1024 textures did not move frame 650 (the hash was not its cost) -- reverted.
Next candidates: effect sprites in the orig pack (the lookup is Lit-only today),
or a warm-only path for mid-size sprites.

Also attributed: the 80-121 ms `end` spans at frames 764/784/804/814 and the
86-93 ms frames at 299/599 are the PROFILE build's census and 300-frame
loggers (they sit on `census`/`drawcounts`/`meshupd` lines), not the game.

### FIRST EXPLOSION (2026-11-24): effect sprites take their packed originals

**What.** A Sprite surface asks the same replacement lookup a Lit draw would
and keeps only a packed-original answer (HD/decoded replacements stay
Lit-only, as the C# MaterialResolver.Replace rule; a Sprite miss marks
nothing). The effects warm asks the pack for every warmed sprite as a hint
(shared requestPackedSurface with the object warm). With no HD pack, the
lookup skips the content hash for a texture over 1024 on either axis -- the
orig pack never holds one, and hashing EXPLODE's 128x3328 strip is ~100 ms.

**Why.** Frame 650 of the L7 walk (the first explosion): `texmake 32x960
expand 42.7 ms` + `16x480 expand 11.0 ms` (SL_MED/SL_SMA, both in the pack)
in the effects draw. Letting Sprites ask the pack first moved the cost into
the objects draw (obj 105.5 ms: the hash of EXPLODE's strip), which the
>1024 rule removes.

**Evidence.** Old 3DS L7 walk (.git/hw-logs/2026-11-24-sprite1.log,
sprite2.log): frame 650 129.3 ms -> no longer a spike; p99 49.9 -> 46.6 ms;
>33.3 ms 161 -> 136; steady 18.43 -> 18.33 ms; texture-make total 990 ->
814 ms. Host: two surface-cache tests and EffectsWarmAsksEverySprite (five
mutations each turned a test red). Gates green; pinned frames unchanged.

### CORRIDOR CROSSING (2026-11-24): the door build's depth step and the effects warm's glow

**Attributed first.** The crossing's 50-68 ms frames (793-799 of the L7 walk)
were the sliced build of the bubble's DANT_2 view (`viewMs` 18-22 ms every
frame) plus the effects warm. A host probe of ArenaSceneBuilder's steps (every
step type ~0.15 ms on x86, 91% of DANT_2's build in DepthLayersBuilder) and
callgrind (a third of it in malloc/free) named the depth layers' overlap test:
four std::vector allocations and a software-divide `%` per corner, per pair of
triangles. A new PROFILE-only `flowrow:` table (rows kept in memory, said at
exit: no SD line on the frames being measured) splits the warm by role and
showed the effects warm's cost was the sprite's glow measurement (ask and start
both ~0 ms): SL_BIG 64x1920 11.3 ms, TRAIL 4.9 ms.

**Kept (measured on the Old 3DS, model 0, 268 MHz, L2 off, stereo; logs in
.git/hw-logs/2026-11-24-cross{A,B,D}.log; baseline sprite2):**

- A. overlap()/clipBy() in fixed storage (two 24-corner buffers, ping-pong; the
  bound is the loop's: a clip at most doubles, three clips) and the wrap as a
  compare, not `%`. Bit-identical: depth layers and full scenes of every arena
  of levels 3-8 hash-equal before/after (host). Sync per step 18-22 -> 3.9-6.8 ms;
  frames 793-798 sum 414 -> 282 ms; p99 46.6 -> 44.3.
- B. Step budgets: 1200 -> 600 triangles a loop step; a collected depth triangle
  counts two units of the 600 (measured ~twice an overlap test). Every sync step
  now 3.3-5.9 ms (the mesh step 8.4); DANT_2 14 steps (was 11), DANT_5 41 (was
  37); the sync guarantee still fired once (level start, as before). p99 42.7;
  steady 18.25; 3+-vblank frames 54 -> 49.
- C+D. effectsGlowOf: a 256-entry linear table (the same powf of the same input,
  once per run, not 768 per sprite) and a texel histogram (four interleaved, so
  a run of one index does not serialise on one counter) instead of per-texel
  float sums. Glow share identical and colour within 7.9e-5 of the old sums over
  all 7692 (level texture, arena palette) pairs of levels 3-8. SL_BIG's warm step
  11.3 -> 8.2 (C) -> 4.1 ms (D); frame 1's effects warm 11.3 -> under the 8 ms row
  threshold.

**Result (crossD vs sprite2):** crossing frames 793-806 without an SD log line
now 30-34 ms (were 50-68); 792 65.4 -> 47.3 (a PROFILE `texmake` line in it);
the 796/797 50-66 ms frames carry the existing PROFILE `objwarm` line (the
X_STRIKB parse itself is 5-6 ms). p99 46.6 -> 43.0; steady 18.33 -> 18.23;
3+-vblank frames 55 -> 47; frame 1 263.4 -> 244.7; door activation 771 52.8 ->
43.6; texture-make total 814 -> 822 ms (unchanged work). The >33.3 count
(136 -> 139) is dominated by frames at 33.3-33.9 ms (two vblanks plus jitter;
sprite1/sprite2 on identical code read 154/136), so it is not the comparison.

**Measured, not needed:** the warm's makes (`start`, startExpansion's
malloc+zero-fill) and its pack asks were ~0 ms in every row, so neither the
zero-fill nor a per-frame warm cap was changed.

**Still open:** the activation frame 791 (draw 44 ms, the second arena's first
draw); the mesh step (8.4 ms at frame 801); the object warm's per-model parse
of a CMI model (X_STRIKB 5-6 ms).

### SCRIPT TICKS ATTRIBUTED (2026-11-24): the slow steps were XG's animation bakes

**What.** A PROFILE-only tick probe in ScriptRuntime (script_runtime.h
`probeClock`/`probeRows`): with a clock set, each 1/30 s tick is split into its
parts (remember, head, triggers, Kurt's side, systems, objects, controllers),
the slowest object is named with its script and motion halves, its opcode count
and its slowest opcode (ScriptVm times each opcode), and spawns are counted with
the slowest one's model lookup. The slowest 40 ticks are kept in fixed storage
and main_3ds.cpp says them as `scripttick:` lines at the level's teardown (no SD
line in the measured frames). Null clock (every other build, every test) costs
one pointer test a tick, an object and a spawn. The Linux frontend reproduced
the same five slow ticks headless (`--fixed-step --level=7 --walk=... --unlock=...`,
x86 ratio ~130-190x); that host wiring was a throwaway and is not in the tree.

**Measured (Old 3DS model 0, 268 MHz, L2 off, stereo; L7 FIXED walk;
.git/hw-logs/2026-11-24-script1.log):** frames 493/621/665/691 were XG's
OBJECT MOTION (13.5/18.6/12.6/56.5 ms of 15.8/21.4/17.2/60.6 ms ticks): the
footing sweep's poseBounds -> pose_parts() baking a whole CMI animation at its
first use (CMI_bf029 22 frames, CMI_b3351 33, CMI_b0a19 18, CMI_e028d 101; 23
parts, 135 vertices). The bake's cost was ~2300 frame-part vectors made, copied
twice and freed for the 101-frame one, not the arithmetic. Frame 649 is three
XF explosions (XF's set_health 0 -> kill -> explode 6.5 ms, the first one
parsing XFD's debris model); frame 433 is the XG spawn's model parse (4.7 ms of a
6.1 ms spawn opcode). Probe overhead: none measurable (script3 p99 39.6 with it,
script4 39.9 without, same code).

### POSE BAKE ONE FRAME AT A TIME (2026-11-24): kept

**What.** ModelAnimation's tracks decode into one buffer per part
(`DecodedTrack`) and resume where they stopped (`beginTracks`/`decodeTo`/
`bakeFrame`); bake() is every bakeFrame in order. scripts/pose_cache.cpp keeps
per (model, animation) the tracks and a frameCount-sized frame table, and makes
a frame (decoding only as far as it) the first time pose_parts() asks for it;
the tracks are dropped once every frame is built. The C# bakes the whole
animation at first use; the frames are the same bytes.

**Attempts (hardware A/B against script1, same probe build):**
- v1, whole decode into flat buffers at first use, frames made on demand
  (script2): 691 60.6 -> 12.1 ms (motion 56.5 -> 8.0, the decode), 493 15.8 ->
  4.5, 621 21.4 -> 5.8, 665 17.2 -> 6.3; p99 46.5 -> 41.8; >33.3 147 -> 139.
  Superseded by v2 (the remaining 8 ms was decoding 101 frames nobody needed).
- v2, the decode resumes per frame (script3): 691 4.7 ms (motion 0.77), 493
  3.25, 621 3.7, 665 5.3; frame-692 spike (91.4 ms) gone; p99 46.5 -> 39.6;
  >33.3 147 -> 135; mean 18.645 -> 18.570.

**Result without the probe (script4 vs sim2, both no-probe builds):** p99 42.7
-> 39.9; >33.3 145 -> 135; mean 18.611 -> 18.559; scriptstep >10 ms lines
493/621/649/665/691 -> 649 only; the 107 ms frame 692 gone. (script1-4 also
carry the coordinator's mdk_render_mark_canvas change; sim2 does not. The clean
A/B is script1 -> script3.)

**Parity.** Old whole bake vs new bake, every arena animation x every arena
model of levels 3-8: 9128 pairs, 470,531 frames, 0 differing (a scratch build of
the pre-change model_animation.cpp beside the new one; three mutations of the new
decoder turned it red: 294 / 721 / 125 pairs). New test
PoseCacheBuildsEachFrameAsTheWholeBake (tests/formats): 721 animated pairs asked
0,1,3,2,last then last..0 against bake(), reference stability, clamps; red under
a shifted-frame mutation (33969 failures), an early track drop (36906) and a
clamp change (683). StreamedArenasBakeExactlyAsTheWholeFile still 721 pairs.
tests/scripts: vm_tests "All VM unit tests match the oracle", tick1 "All cases
match the oracle", level_chain/harness_aids/stream_screen/fall/menu PASS;
c3d_frame 148/157 and main_3ds_flow's 50 FAIL lines identical to the baseline.

**Still open (measured, not changed):** frame 649's explosions (12.4 ms: three
explode() calls, the first parsing XFD); first-spawn model parses (XG 4.7 ms at
433, SW_KEY/SW_CHUTE/SW_H25 0.5-0.7 ms) -- prewarming them would keep every CMI
model resident, which object_view.cpp's warm deliberately does not; findModel
copies the parsed Model into its cache (~10% of a parse on the host) -- a move
would be too small to measure.

### MENU CANVAS PICTURES MADE ONCE (2026-11-24): the splash-to-menu double expansion

**What.** New seam `mdk_render_mark_canvas(texture)`: FontView's atlas and
loadPalettedImage's screen pictures say at creation that they are canvas
textures, so the 3DS backend pins them RGBA8 before their expansion picks a
store. PROFILE builds log each large index texture's creator
(`texcreate WxH frame N caller 0x..`, named with addr2line on mdk.elf).

**Why.** The menu's big font atlas (1024x256) and MDKOPT background (600x360)
were expanded at startup into the 16-bit store, then re-expanded RGBA8 by the
first canvas draw's pin (06_draw.inc) -- on the splash-to-menu frames
(front 556-557, 85/97 ms). Callers named by addr2line: FontView::load,
loadPalettedImage, movie_view's makeImage.

**Evidence.** Old 3DS no-LEVEL menu run (.git/hw-logs/2026-11-24-menu4.log):
the transition no longer re-expands either picture (only the video's
600x360 starts there); the startup expansions finish sooner (frames 25/33/46
vs 35/67/75: no 16-bit pack stage); menu p99 44.8 -> 33.5 ms. Still open: one
96 ms frame at the transition (front 569) -- the video picture's create still
starts a chunked expansion (a ~2.8 MB malloc and zero-fill) that
update_paletted drops a call later, plus the first video frame.

### MENU VIDEO PICTURE CREATED STREAMED (2026-11-24); deferral experiment reverted

**What.** New seam `mdk_render_create_streamed_texture`: movie_view's
makeImage (the menu video, the splash's two pictures) creates its picture
already streamed, so the 3DS backend never starts the chunked expansion that
update_paletted then dropped (a ~2.8 MB RGBA8 chain allocated and zeroed).
Vulkan and the test stubs forward to create_index_texture.

**Evidence.** Old 3DS no-LEVEL menu (.git/hw-logs/2026-11-24-menu6.log): the
splash-to-menu frame 96.1 -> 78.4 ms; only the atlases and MDKOPT expand.
Tried first and REVERTED (menu5): deferring every large creation's start to
the next frame boundary -- transition 79.0 ms but front frame 1 275 -> 332 ms
(the startup pictures' starts moved out of load into the first frame).

### TWO HALF-DEAD SOURCE GATES REPAIRED (2026-11-24): c3d_frame and main_3ds_flow

**What.** Tests only (`tests/scripts/c3d_frame_test.sh`,
`tests/scripts/main_3ds_flow_test.sh`); no product source changed.

*c3d_frame* failed with "only 148 of 157 arms adjudicated red". Already red
before 2026-11-24: the 2026-11-21 and 2026-11-24 renderer rewrites (the
expansion split into `expandIndexRows`, the chunked expansion and its own
store chooser, the `if (!prepacked)` pack, `mdk_render_mark_canvas`) moved the
text the arms searched for.
- Re-anchored to today's text, each still the defect its review named:
  index straight-through (review-6 F1), RGBA row memcpy (review-6 F1),
  index rows-not-tiles (batch 173), index red/blue swap (review-7 F2), and
  the 16-bit pack after the level-0 upload.
- The two padding-fill arms (review-12 F1) needed a fix to the check as well
  as to the arm. `expandIndices` writes no texel itself now: it zeroes the
  buffer and calls `expandIndexRows`. The bypass scan counted only the helper
  call as a texel write, so a wipe after that call, or inside a loop of row
  calls, was ACCEPTED. Measured: with the arms re-anchored and the check
  unchanged, both arms were green. Two check fixes:
  - a call of a function in the file that fills texels through the helper
    (`helper_writers`) now counts as a texel write;
  - the scan that follows an expansion's delegated callee was a consuming
    regex, so it never followed the callee in `if (expandIndexRows(...))`. It
    is now a lookbehind.
- "The store ignores the texture16 toggle" and "...the canvas pin" were
  accepted because they hit the first occurrence of the chooser's argument
  line. That is now the chunked expansion's chooser
  (`advanceExpansionSteps` stage 3), and the check never read it. The fixes:
  - both arms are pointed back at `makeTextureNow`'s chooser;
  - the check now also reads the chunked chooser: toggle, `keepRgba8`, the
    buffer it then packs, and the pack store being `texture.expandFormat`;
  - four arms put those defects into the chunked path.
- The canvas check also reads `mdk_render_mark_canvas` now (it must write
  `keepRgba8 = true` and `stale = true`). Two new arms drop each write.

*main_3ds_flow* printed about 50 FAILs. Two were real check failures. The
other ~48 were cascades: every arm reported the first already-red check
instead of the one it is cut for.
- `arenas-follow-the-scripts`: its `stream.update` half was **retired**.
  ArenaStream was removed by design in 4fea3380 (2026-11-22, the owner's
  redesign). The check now pins frameDrawn -> `arenaViews.sync(...,
  *frameDrawn, bubbleHints)` -> begin_frame -> `arenaViews.draw(*frameDrawn)`.
  The arm "views synced before the stream is stepped" is **retired** for the
  same reason and replaced by two arms that compile: the sync moved inside the
  frame, and the sync on a second list.
- `music-follows-kurts-arena`: a **stale anchor**. "Prefetch after
  stream.update" became "after arenaViews.sync". The keep list grew a fourth
  entry, the bubble's track (review M2), so `keep[3]`/`releaseMusicExcept(keep,
  3)` became "keep[N] and the release is handed the same N". The arm "the
  loading arena's track is released under Kurt" is re-anchored.
- No real product defect was found in either suite.

*A stale c3d probe was also re-anchored.* "A brace inside a comment does not
truncate the resolved body" (review-8 F3) had stopped changing anything.
Nobody saw it, because the gate exits on its arm count before it runs the
probes. Its comment now sits right before the first texel slot, in
`expandIndexRows`.

**Why.** `make -C tests/scripts test` stopped at c3d_frame, so every suite
after it went unrun. A gate that prints FAIL on correct code teaches people to
skip it. Non-vacuity (each arm turns its own named check red) is what the
gates exist for.

**Evidence.**
- c3d_frame: PASS, 163 arms red, probes green.
- main_3ds_flow: PASS, 22 checks, 64 arms, 24 probes.
- Each repaired or new arm was run on its own and turns its named check red.
- With the writer-call rule switched off, both padding arms are accepted, so
  the rule is load-bearing.
- Every changed or new mutant (15 c3d, 3 flow) and both parents pass a
  `-fsyntax-only` compile with the 3DS flags (devkitARM).
- `make -C tests/scripts test` gets past c3d_frame and main_3ds_flow. It
  then stopped at LinuxBinaryFresh, because `build-linux/mdk` predated
  0ee82043's render.h change. After `cmake --build build-linux`, every later
  suite passed when run on its own, and tick1 passed 518 cases with 0 fails.
- `make -C tests/formats -j4 test`: 200575 checks, 0 failures.
- `bash tools/check.sh`: ALL GATES PASSED.

**Commit:** none. The task said not to commit.

### HD TEXTURES: NO SD FOR A COVERED SURFACE, AND NO POP-IN (2026-11-24/25)
**Owner's words.** "the point was to fix the hitching with the HD texture set";
"these are fucking ETC1 and ETC1A4 and we should NOT be loading the SD textures
AT ALL when HD is turned on"; "yeah I dont want surface pop in"; then (asleep)
"work autonomously using whatever's fable's suggestions come back as".
**What (branch fix/3ds-hd-only, one commit per change):**
- a5c1109f probe: `hdrule:` line per level (hashes, HD answers made from SD,
  SD copies of covered textures, late/blank HD draws).
- c99b8e69 the HD rule: the orig pack's byname.txt rows carry each texture's
  content key in their file names; the HD pack's files carry the same keys, so
  (palette, name) -> HD file is joined by string at level load -- no hash on
  the console, no pack rebuild. A covered pair is made from its two files
  (mdk_render_create_compressed_file's hdPath, C3dTexture::hdOnly): HD on
  reads only the HD file, HD off only the packed original. Sprites take HD too.
- 5604dd1e the reader thread decompresses the HD .t3x (LZ11) into the
  uncompressed layout; the boundary import is a copy (was 1-94 ms each).
- 929ac555 / 786a7783 probes (lateness, margin) and `HDFLIP=` harness aid.
- 5de2dae5 budget follows free linear (superseded by the set, kept).
- aa6ecd04 first view settled on the loading screen (superseded by the set).
- 877c9057 SurfaceCache::createPacked no longer overwrites (leaks) a pair's
  existing texture.
- b767bb75 THE LEVEL'S RESIDENT SET (the Fable review's design): every HD file
  the level's rows name, sized exactly, tier 512 / 256 (levels over 256 dropped
  by the reader's rewrite) by arithmetic against free linear less a 7 MiB play
  reserve; pinned; the loading screen holds (applet loop served) until it is
  resident; the same hold when the toggle comes back on.
- 6df40918 per-file caps (tier 256/128 when 256 does not fit: level 8),
  the old level's copies freed before the next set is chosen, harness gate line.
- f8fb72d4 bullet-hole stamps skipped on HD-covered surfaces while HD is on
  (VISIBLE CHANGE, counted `stampsSkipped`, owner may revisit).
- ed7c09fa no name index -> HD refused loudly (never hashed).
- b79e0b17 tools/hd_name_coverage.py: HD keys no name row reaches.
- 000b9522 toggling HD back on gives the HD-only textures' originals back
  once the set is resident (linear before the next toggle 1.86 -> 3.02 MB) and
  holds for the HUD's copies too; the hold ends after 1 s without progress.
- 35095fcf probe `linkedAfterSd` (HUD pictures made SD at load, then linked).
- 2546e97d with a set resident, linked copies (HUD, Kurt's non-pack frames)
  are not starved by the per-surface budget gate (toggle-on HUD lateness
  2-5 frames -> 0).
**Evidence (Old 3DS old3ds-lan167, model 0, 268 MHz, L2 off, stereo; PROFILE;
romfs HD pack via HDROMFS=1; logs in this worktree's git dir hw-logs/):**

| L7 walk (DANT_1->CDANT_1) | p99 ms | >33.3 | steady mean | late | blank | covered SD | hashes | lin min |
|---|---|---|---|---|---|---|---|---|
| base ea8cd744 | 60.7 | 212 | 19.11 | -- | -- | -- | -- | 29 KB |
| probe a5c1109f | 55.9 | 193 | 19.13 | 31 | 0 | 20 (+38 answered SD) | 46 (1081 ms) | 29 KB |
| HD rule c99b8e69 | 49.9 | 155 | 18.42 | 19 | 279 | 0 | 0 | 2.5 MB |
| + unpack 5604dd1e | 42.8 | 144 | 18.36 | 19 | 436 | 0 | 0 | 2.5 MB |
| + settle aa6ecd04 | 38.6 | 138 | 18.28 | 2 | 0 | 0 | 0 | 2.7 MB |
| + set b767bb75 | 38.6 | 134 | 18.19 | 0 | 0 | 0 | 0 | 2.0 MB |
| tip 2546e97d | 39.7 | 138 | 18.29 | 0 | 0 | 0 | 0 | 2.0 MB |

Tip: `hdrule: gate PASS`, hold 6.1 s for 143 files (4.18 MB at cap 256), no
HD read in play, linkedAfterSd 12 (the HUD's pictures, made SD at load, never
drawn SD). Live toggle (HDFLIP=1500,2100,2700,3300 on the tip): no frame over
50 ms at the off flips; each on flip holds 5.95-5.98 s (157 files) and then
late 0, blank 0, gate PASS; no leak (linear free identical at each off flip,
2.09 MB).

Worst in-play frame: 596 ms (frame 807: the second arena's surfaces hashed in
the view sync) -> gone; the remaining 90-120 ms frames at 764/784/804/814/844
and every x99 are the PROFILE build's census/logger lines (`end` span).
Set runs: L7 tier 256, 143 files 4.18 MB, hold 6.2 s; L8 tier 256/128, 281
files 5.16 MB (103 at 128), hold 13.0 s, gate PASS, p99 52.0 (53.1 streamed),
lin min 1.30 MB; L3 tier 256, 163 files 4.77 MB, hold 5.8 s, gate PASS, p99
59.2, lin min 2.72 MB. HD imports in play: 0 on all three.
**Where SD still loads with HD on (and why):** animated (stacked) textures --
the pack resamples their strips, squeezing frames (0 met on these routes);
name-index misses, expanded never hashed (L7: SL_BIG and the >1024 strips,
which have no orig/HD file either; the coverage tool lists the 10 HD files no
row reaches: EXPLODE, M_COMM x2, O3_BLAST/CORR/FLR1, XCARPIL/XCARTURR/XCA_BELL/
XPIT); the HUD/canvas pictures (~19 a level: made and content-hashed at level
load, cold, never drawn SD because their HD copies settle in the hold); Kurt
(kurt.pak's original frames, owner 2026-11-19); Original-shaded sky/glass (the
PC never replaces them).
**Player build** (no harness, reads sdmc:/3ds/mdk/hd): this worktree's git
dir `hw-logs/play-2546e97d.3dsx` (md5 1c1bed06066e7b9df7318fcd032e832a).
**Suites at the tip (2546e97d):** `cmake --build build-linux`; `tools/check.sh` ALL
GATES PASSED; `make -C tests/formats -j4 test` 200610 checks, 0 failures;
`make -C tests/scripts test` exit 0 (C3dFrame 64 checks, 167 arms; Main3dsFlow
22 checks, 64 arms).
**Unverified:** the owner's SD-card pack (all runs read romfs:/hd; the
appliance's card has no pack and the loop cannot write it) -- the hold time
grows with SD latency, play does not read HD at all; the New 3DS (more linear
heap would raise the tier; heap split not moved); levels 4-6; the toggle hold
in the real pause menu (HDFLIP drives the same code path).
**Not done from the review:** the HUD name-to-key table (needs a host
exporter for the BNI sprites per level palette); extending the exporter to
model archives (the 10 misses); removing the per-surface streaming code (it is
the fallback when a set does not fit and serves the legacy HUD/Kurt copies).

## 2026-11-24 -- cleanup of main, step 1: prune evidence, frames and progress logs

- **What:** removed tracked `.progress-log/`, `docs/frames/` and `docs/evidence/`
  (tracked files 5,360 -> 1,551), keeping the seven evidence files the completion
  ledger cites. Removed `mdk_3ds/tools/hud_panel_compare.py`, whose only inputs
  were pruned PNGs. Retired the one-frame-per-commit rule in
  `gates_batch_integrity.py`.
- **Why:** owner direction, 2026-11-24: an immaculate main; the harness and its
  history live on branch `harness/3ds-profiling` (ea8cd744).
- **Evidence:** `tools/check.sh` ALL GATES PASSED; `make -C tests/scripts test`
  exit 0; gate self-test PASS.

## 2026-11-25 -- the immaculate main on the HD-only tree (branch cleanup/immaculate-hd)

- **Owner's words:** "I want master to look absolutely immaculate without a bunch
  of ifdefs"; the harness to its own branch; split the ~4,500-line main_3ds.cpp;
  "make sure that you dont disturb the work that we have already done" (a new
  branch, from fix/3ds-hd-only 76826339, the owner-tested build plus the HD set).
- **What (one commit per step):**
  - 42590c8e the evidence/frames/progress-log prune (8357fcc6, cherry-picked).
  - 4b5fee8c every harness `#if` in mdk_3ds/src resolved as a release build
    sees it (4916462f's script on the new tree): 136 conditionals, 2,025 lines;
    the release ELF and every object byte-identical to 76826339's.
  - 930508e1 the harness leaves: harness_3ds.{h,cpp} and its calls, the
    Makefile's harness section, HDROMFS staging, hw_cycle.sh + self-test,
    compare_linux.sh, kDrawDedupe, kDspAudio (the statistics screen keeps its
    software sink -- it was never a DSP-failure fallback), log3dsPeriodic and
    every line it gated, the census, the 3DS BMP capture, the HD probes and
    the hdrule lines (render_c3d_stats.h is now render_c3d_hd_set.h, the set's
    load summary). Four warnings fixed. Tests updated (c3d_frame dedupe check,
    ndsp_sink's main-ledger part, main_3ds_flow's respawn check); AGENTS.md P10
    says where the harness lives; ledger row 3ds.harness-hooks cites a note.
  - a497ae0a dead HD streaming: the HD pack's content-hash lookup (unreachable:
    the HD pack is refused without a name index). The per-surface stream stays
    (HUD pictures, Kurt's HD frames, a set that does not fit); spec section 4
    marked superseded for the set's textures.
  - efedb848, 4b8669ae main_3ds.cpp split, pure moves: 4,268 -> 2,904 lines;
    config_3ds, packs_3ds, level_load_3ds, platform/clock_3ds.h,
    platform/heap_probe_3ds. The frame loop stays inline (40-odd shared locals).
- **Evidence:**
  - Release build (clean, `make -C mdk_3ds`): zero compiler warnings. Player
    build: `.git/worktrees/cleanup-hd/hw-logs/play-4b8669ae.3dsx` (md5
    e74c4b6074c23da6c0e6ae4fb76fb4bb; ELF 043c5cb8dfc57c8f20162005776c91a8),
    no harness literal in the ELF.
  - At 4b8669ae: tools/check.sh ALL GATES PASSED (gates_frames ran: PASS);
    tests/formats 200610 checks, 0 failures; all 19 tests/scripts suites pass
    (c3d_frame 64 checks / 167 arms / 29 probes).
  - Hardware (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on; branch
    throwaway/cleanup-hd-hw 7d86f347 = 4b8669ae + fix/3ds-hd-only's harness;
    `AUTOQUIT=90 PROFILE=1 FIXED=1 HDROMFS=1 TOGGLES=enableHdTextures=1`; logs in
    `.git/worktrees/cleanup-hd/hw-logs/`):

    | run | frames | mean ms | p50 | p95 | p99 | >33.3 | HD gate |
    |---|---|---|---|---|---|---|---|
    | L7 walk, fix/3ds-hd-only final | 4858 | 18.52 | 16.8 | 29.1 | 39.7 | 138 | PASS |
    | L7 walk, this branch | 4998 | 18.00 | 16.8 | 25.6 | 33.8 | 102 | PASS |
    | L8 walk, fix/3ds-hd-only final | 2955 | 30.45 | 28.6 | 42.6 | 52.0 | 266 | PASS |
    | L8 walk, this branch | 3084 | 29.18 | 28.6 | 32.7 | 41.8 | 93 | PASS |

    L7: set tier 256, 143/143 resident, 4.18 MB, hold 6.05 s. L8: tier
    256/128, 281/281 resident, 5.16 MB, hold 12.1 s. The throwaway's PROFILE
    build has no per-frame span ticks and no arena-entry table, so its frames
    carry less instrumentation than the reference's.
- **Not verified:** the player build itself on a console or in Mandarine (the
  hardware runs are its code plus the harness); the frame-loop split (not done).
- **Commit:** see `git log cleanup/immaculate-hd`.

## 2026-11-25 -- 3DS render/CPU optimisations, one commit each (branch perf/3ds-render-opts)

- **Owner's words:** level 1's wide open arenas, many distant enemies barely
  visible, "the frame rate tanks in spots; facing a wall still chugs". Target the
  Old 3DS; one feature per commit so each can be dropped and profiled. Approved
  list: a shared pixel-size helper, the script interpreter's copies, a frustum cull
  for debris/effects, debris and enemies of 2 px or less not drawn, mono in the
  scope, the scope frame's hidden fill. NOT built (owner): occlusion/BSP culling,
  tick-rate LOD, closed-form debris catch-up.
- **Base:** cleanup/immaculate-hd be83d1dc. Measurements on throwaway branches
  (never on the perf branch): `throwaway/render-opts-hw` (7d86f347's harness +
  spans, GPU time `C3D_GetDrawingTime`, draw sub-spans, scope-frame histograms, a
  level-1 census, AT=/ARENA=), `-s` / `-s1` (+ the script commits), `-final`
  (+ every perf commit). Prior-solution lookup: Obsidian searched (the 2026-11-19
  perf-pass note: decide on steady mean + vblank spread); Cognee `recall` timed out
  (300 s, recorded); pi-knowledge not in this session.

### The commits (each droppable; effect measured on the console)

| commit | what | measured effect (Old 3DS) | verdict |
|---|---|---|---|
| 00297b61 | `projectedPixelSize` / `sphereNearDepth` (camera_builder): px = size * max(P00*W/2, P11*H/2) / zNear, FLT_MAX at the near plane | helper only; layer_tests pin formula, axis, resolution, zoom, near guard | keep (the culls use it) |
| 61638733 | the VM reads each opcode by pointer from the decoder's cache (flat 8192-slot table by pc, then the std::map) instead of deep-copying the Instruction | scripts per 1/60 step **1.43 -> 0.82 ms** (DANT_5, s1-wall5 vs b0-wall5); sim p95 5.1 -> 3.5 ms | **keep -- the biggest CPU win** |
| 38912530 | runTick's object snapshot and partBounds' vectors reused | 0.82 -> 0.76 ms/step on top (s-wall5) | within noise of one run; drop if you want fewer lines |
| 26ee9e50 | debris pieces and sprite effects frustum-culled before they are built (3DS only; Linux untouched) | walk+fire route: effects build 0.66 (b0) vs 0.71 ms (with the cull, debris px off): **no measurable gain** -- the pieces were on screen | within noise; keep only as the base the next commit edits (or drop both) |
| aab20290 | debris of <= 2 px not drawn (TINY DEBRIS, default 2) | same route: effects build **0.71 -> 0.50 ms**, cpu busy p95 16.1 -> 15.5 ms; GPU unchanged (12.47 / 12.44) | small; keep (default 2 px) |
| 583a5ef0 | enemies of <= 2 px not drawn (TINY ENEMIES, default 2), hysteresis 2 / 2.5, current zoom, one decision for both eyes, draw only; never projectiles (XG_MISS, XG_BOMB1), never bosses (XB* family -- XB1 is DANT_10's boss, max health 9000 -- XGUNTA, the health bar's object) | **no enemy was ever <= 2.5 px in any measured spot** (census: smallest 3.0 px XF on the start route, 9.5 px XGEN / 19.6 px XG in DANT_5). Its cost after moving the test behind the frustum cull: cpu 10.22 (on) vs 10.48 ms (off), noise. A first version that measured every enemy before the frustum cull cost ~0.4-0.8 ms and was rewritten | gain unproven here; harmless at 0 cost -- drop unless you see dot-sized enemies |
| 3700feb5 | the scope in 2D (SCOPE IN 2D, default **off**: changes the look) -- gfxSet3D(false) while scoped, renderer plans eyes only while gfxIs3D() | scope frames: **GPU 21.75 -> 10.51 ms**, cpu busy 13.31 -> 10.03 ms; 3-vblank frames 62 -> 12 per 90 s | the biggest scope win; your call on the look |
| 41006e69 | the scene scissored to the scope's 600x360 window (SCOPE CLIP, default **on**): new seam `mdk_render_set_scene_window`, Vulkan no-op | scope frames: GPU **21.75 -> 20.62 ms** (-5%); 3-vblank frames 62 -> 34 | small but free; keep. Same picture: identical by construction (the frame is opaque outside the window; scissor grown 2 px) and checked side by side in Mandarine (`cap-clip1/0`, the only 37 differing px are a moving marker) |

### Before/after on the console (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, HD set on 143/143)

Config every run: `TOGGLES=enableHdTextures=1;texture16=1;kurtCompressed=1;cap30Fps=1;enableHaze=1;enableFiltering=1;enableMipmaps=1;enableSkyShadows=1`
over the console's config (lights, mirrors, glow, lighting, edge smoothing on).
`AUTOQUIT=90 PROFILE=1 LEVEL=7 HDROMFS=1 FIXED=1` (one 1/60 step a frame, so the
same frame is the same scene in both builds). DANT_5 spot: `AT=100,2320,-60,90
ARENA=DANT_5` (yaw 270 = "wall"). Logs: `.git/worktrees/render-opts/hw-logs/2026-11-25-*.log`.

| scenario | build | steady mean ms | 3 / 4+ vblank frames | cpu busy mean (p95) ms | scripts ms/step | GPU mean (p95) ms |
|---|---|---|---|---|---|---|
| DANT_5 open, standing | b0 (base) | 33.71 | 6 / 16 | 11.62 (14.5) | 1.44 | 15.42 (17.7) |
| | scripts | 33.72 | 8 / 16 | 10.28 (11.9) | 0.73 | 15.09 (17.4) |
| | final, enemies off | 33.69 | 6 / 15 | 10.48 (12.2) | 0.74 | 15.19 (17.4) |
| | final (all defaults) | 33.70 | 8 / 12 | 10.22 (12.2) | 0.73 | 15.00 (17.4) |
| DANT_5 facing yaw 270 | b0 | 33.62 | 5 / 9 | 7.53 (10.4) | 1.43 | 13.54 (15.8) |
| | decoder only | 33.59 | 5 / 9 | 7.03 (9.0) | 0.82 | 13.63 (15.7) |
| | scripts | 33.62 | 6 / 8 | 6.67 (8.1) | 0.76 | 13.49 (15.7) |
| DANT_5 scope (scope frames only) | b0 | 34.57 | 71 / 15 | 14.13 (16.7) | 1.62 | 21.81 (24.0) |
| | final, clip off | 34.41 | 62 / 13 | 13.31 (14.9) | 0.91 | 21.75 (23.9) |
| | final (clip on) | 33.97 | 34 / 10 | 13.32 (14.9) | 0.92 | 20.62 (22.7) |
| | final + scope in 2D | 33.70 | 12 / 11 | 10.03 (11.4) | 0.90 | 10.51 (11.7) |
| start route walk + fire (debris) | b0 | 33.52 | 10 / 3 | 10.18 (17.0) | 0.91 | 12.46 (14.6) |
| | final, debris px off | 33.50 | 9 / 2 | 9.80 (16.1) | 0.70 | 12.47 (14.6) |
| | final (debris 2 px) | 33.54 | 8 / 5 | 9.55 (15.5) | 0.70 | 12.44 (14.5) |
| start route walk | b0 | 33.54 | 8 / 5 | 8.63 (12.9) | 0.63 | 12.29 (14.3) |
| | final | 33.52 | 7 / 4 | 8.37 (12.1) | 0.42 | 12.29 (14.3) |

(~2,600 frames each; "cpu busy" = sim + draw build + C3D_FrameEnd + audio per
frame, the GPU's own `C3D_GetDrawingTime`. One run per cell: differences under
~0.3 ms CPU / ~0.3 ms GPU are noise.)

### Findings

- **At these spots the Old 3DS already holds the 30 fps cap**: CPU busy 7-14 ms
  and GPU 12-22 ms against a 33.3 ms frame; 98-99% of frames are 2 vblanks. So no
  optimisation moves the frame-period percentiles here; they buy headroom (CPU
  -1.3 ms in the open arena, -0.9 ms on the wall; GPU -11 ms in the scope with
  2D). The spot where the owner's frame rate tanks was not found by these walks:
  the next step is the owner's own route with the free-play PROFILE build.
- **Facing a wall** (DANT_5 yaw 270): GPU 13.5 ms vs 15.4 ms looking across the
  arena, and 13.1 ms in the start room. The GPU's time is mostly per-pixel cost
  of the full screen (stereo, 2x1 supersample, lighting, haze, shadows), not hidden
  geometry. The CPU part at the wall was the scripts (1.43 ms per step, two steps
  a frame in real time) -- that is what the decoder commit cut.
- **Census (every 30th frame):** enemies by full bounding-sphere diameter at
  400x240: none <= 2.5 px anywhere measured; debris on the walk+fire route: of
  ~30-55 in-frustum pieces, 10-35 at <= 2 px per sample.
- **Occlusion/BSP culling -- design note, not built.** Today: per-eye batch
  frustum cull (06_draw.inc) and the object/effects culls; the original drew BSP
  painter order. Expected gain: bounded by the geometry behind walls, which the
  numbers above put at <= ~2 ms GPU (open view 15.4 ms vs wall 13.5 ms includes
  everything that is not hidden too) and ~0.1-0.2 ms CPU (the arena draw build is
  0.13-0.17 ms a frame). A portal/arena-graph cull (draw only arenas reachable
  through visible connector openings, the DTI connections the runtime already
  has) would be the cheapest form: CPU ~0.1 ms a frame, no new data. Not worth
  building while the frame is capped at 30 with 11+ ms of GPU slack; revisit only
  if a measured spot is GPU-bound above 33 ms.
- **Defaults chosen:** TINY DEBRIS 2 px, TINY ENEMIES 2 px, SCOPE IN 2D off,
  SCOPE CLIP on. Existing config.ini files keep working (a missing key keeps its
  default; tests pin it). Linux/Vulkan: no behaviour change (the culls are set
  only by the 3DS frontend; the scene-window seam is a no-op there).
- **Not changed:** gameplay, RNG streams (all culls are draw-side; script goldens
  identical), CPU culls are not gated by console model (they cost nothing on the
  New 3DS either); resolution enters only through projectedPixelSize.

### Evidence

- Emulator (Mandarine r1.2.1 md5 0d2adab6..., `DISPLAY=:99`, one instance,
  `mdk_3ds/tools/emurun.sh --seed-sdmc` with the HD pack on the SD and
  `enableLighting=0`): the cleaned player build `play-4b8669ae.3dsx` and the final
  `play-41006e69.3dsx` both boot splash -> menu -> briefing -> fall -> level 1
  (A presses by xdotool on :99), HD set 155/155 resident, 0 given up, the level
  drawn (`hw-logs/2026-11-25-emu-smoke-play-*.log`). The emulator's heap is 100 MB
  (not the console's 64 MB) and it has no geometry shader: it checks boot and
  loading, not memory or speed. emurun's frame counter reads 0 on a player build
  (no frame lines): expected.
- tools/check.sh ALL GATES PASSED; tests/formats 200652 checks, 0 failures;
  tests/scripts all suites (c3d_frame included) exit 0; clean release build
  `make -C mdk_3ds` zero compiler warnings, no harness strings in the ELF.
- Player build: `.git/worktrees/render-opts/hw-logs/play-41006e69.3dsx` (md5
  56b65f34953f62022e39326daa9f2bac, ELF 2de8c9a4b0654702ec101a0eac328f5b).
- **Not verified:** the player build itself on the console (the hardware runs are
  its code plus the harness; the boss exclusion list was added to the enemy cull
  after the hardware runs, so XB*/XGUNTA are never hidden -- none were in the
  measured spots); scope in 2D on a real 3D panel by eye (the frame times are
  measured, the look is not); the owner's own slow spot.
- **Commit:** see `git log perf/3ds-render-opts`.

## 2026-11-25 -- the dead HD attach step is removed (branch cleanup/dead-hd-attach)

- **What:** `SurfaceCache::surfaceId` no longer attaches an HD copy to a
  palette-expanded texture (`mdk_render_replace_compressed` when the lookup
  answered a `compressedPath` without `compressedOriginal`). Gone with it: the
  `SourceStats::hdAnsweredSd` counter (read only by tests; the `hdrule:` line
  that printed it left main with the harness) and the `compressedOriginal` flag,
  which meant nothing once the branch was gone (every `compressedPath` is a
  packed original). Tests: `surfaceCacheHandsACompressedReplacementToItsSeam` and
  the HD-upscale Sprite block of `surfaceCacheKeepsHdAndDecodedReplacementsLitOnly`
  removed (they covered only the removed step); the `hdAnsweredSd` checks
  dropped; the requestPacked "other answer makes nothing" block and the
  named-Sprite-miss block now use a decoded image (the live non-packed answer)
  with the same checks against `mdk_render_replace_colour`.
- **Kept:** `mdk_render_replace_compressed` itself (Kurt's HD frames), the rgba
  colour replacements (PC/Linux), the packed-original and HD-pair creation, the
  per-surface HD streaming, toggle give-back, the door bubble and arena loading.
- **Why:** owner, 2026-11-25: "Remove the dead attach step, its counter and the
  tests that only cover it. This shouldn't change anything you see." The only
  `compressedPath` producers (`mdk_3ds/src/packs_3ds.cpp`, name index and orig
  pack by content) both set `compressedOriginal`; `mdk_linux` sets only rgba.
- **Evidence:** tools/check.sh ALL GATES PASSED; tests/formats 200630 checks,
  0 failures (22 fewer: the removed checks); tests/scripts all suites exit 0
  (c3d_frame included); Linux build compiles; clean release `make -C mdk_3ds`
  with zero compiler warnings. Mandarine r1.2.1 (md5 0d2adab6), `DISPLAY=:99`,
  `emurun.sh --seed-sdmc` (HD pack, enableLighting=0), A presses by xdotool:
  menu -> briefing -> fall -> level 7, HD set 155/155 resident, 0 given up, main
  loop entered (`hw-logs/2026-11-25-emu-smoke-dead-attach.log`). Not run on the
  console (the owner tests it).
- **Commit:** this one.

## 2026-11-25 -- the levels' music as DSP-ADPCM, committed (branch perf/3ds-memory)

- **Owner's words:** stream the music as DSP-ADPCM from the vini1264 high-quality
  soundtrack mod (`../mdk_soundtrack`, drop-in SNI archives); the .dsp files are
  COMMITTED (copyright risk raised and accepted), in their own commit, with the
  conversion script; 32 kHz mono, a good resampler, loudness matched to the
  originals; the build needs no download and no `../mdk_soundtrack`.
- **What:** `mdk_3ds/music/levelN/<name>.dsp` (48 tracks, 67,996,303 bytes) and
  `mdk_3ds/music/CONVERT_REPORT.txt` (per track: source format, loudness, gain,
  peak, size, sha256 prefix); `mdk_3ds/tools/music_dsp_convert.py` (run with
  `python3 -I`: ffmpeg soxr resample at 28 bits to 32 kHz, mono = the mean of the
  channels, EBU R128 loudness matched to the GOG entry, a lookahead limiter
  (alimiter, 5/50 ms, delay-compensated) where gain alone would clip, then the
  vendored encoder); `mdk_3ds/tools/dspadpcm/` (gc-dspadpcm-encode, MIT, from
  ../t2k's vendor copy, unchanged).
- **Which tracks:** the music-flagged entries (SNI flag 2) the level's CMI names,
  plus CORRIDOR (LEVELnS.SNI): exactly what LevelMusic can play. Never converted:
  level 4's SONG_ACTIVE/MEDIUM/LIGHT, AMB1-3 and GOLD (music-flagged, named by no
  CMI, never played). The soundtrack's three extra tracks are ASKED FOR by the
  game today -- AMB_DRIP and H9WATER by LEVEL3.CMI's table, TRACK12 by
  LEVEL7.CMI's -- and are silent with the GOG archives (the bank misses them); they
  are converted and will play. MISC/OPTIONS.BNI in the mod (13.97 MB vs 1.16 MB)
  is the front-end archive; see the music-stream entry for what the 3DS plays.
- **Loudness:** gains -2.9 to +8.0 dB; 19 replaced tracks needed the limiter to
  reach the original's loudness (the 8-bit originals are squashed flat: MUSIC1
  -14.8 LUFS vs the mod's -22.5); the extra tracks take the median gain (+3.4 dB).
  Unchanged originals get no gain (L3 H3 and L6 CORRIDOR clip 2 / 3,284 samples
  the resampler pushed past full scale, as a 16-bit output clips them).
- **Commit:** this one.

## 2026-11-25 -- the 3DS streams its music as DSP-ADPCM (branch perf/3ds-memory)

- **Owner's words:** stream the music as DSP-ADPCM; behaviour indistinguishable
  from now ("do it exactly how the game does it"): LevelMusic untouched, the same
  fades, swap and loop, a new track from its beginning with no delay, the same
  pause/menu behaviour, relative volume matched, Linux unaffected; adapt T2K's
  player (small ndsp buffers, worker thread, two streams for the crossfade); no
  dropout on SD stalls or arena loads; R1, stack limits, clean teardown,
  HOME/sleep safe; remove the whole-track decode path that becomes unused.
- **What:**
  - `mdk_core/src/audio/dsp_adpcm.{h,cpp}`: the .dsp header and the predictor
    history carried across wave buffers (T2K's openDsp/adpcmAdvance, Forsaken's
    "broken record" fix), host-tested.
  - `SoundBank::addStreamedMusic` / `getMusic`; `SoundMixer::launch` asks
    getMusic for the MUSIC bus only. A registered track answers with the file's
    geometry and a sample-less stand-in: never read out of LEVELnO.SNI, never
    decoded, never prefetched. The archives' volume/loop flags are kept; an extra
    soundtrack track plays looping at volume 0 like every retail music entry. A
    frontend that registers nothing (Linux) is unchanged. LevelMusic unchanged.
  - `audio_dsp_3ds.cpp`: the music channels (ndsp 23 and 22, the crossfade pair)
    stream ADPCM from `romfs:/music/levelN/<name>.dsp`: 6 wave buffers x 768
    frames (0.336 s) per channel = two seconds queued (72 KiB linear, was 128 KiB
    of PCM16 for 0.74 s); the worker alone opens/reads/closes the files and reads
    OUTSIDE the lock (the main thread posts start/stop/mix requests and signals);
    loop = reopen at the end (Forsaken's romfs EOF latch), whole-track loop as the
    game does (flag 1; the WAV cue chunks were never read). Two PRIMES: the loading
    arena's and the door bubble's nearest track are opened and their first two
    seconds read ahead by the worker (`audioDspPrimeMusic`, from the frame's old
    prefetch hints), so a start copies the prime and reads nothing. The drained-
    channel restart (Forsaken's trap) stays and is counted and logged as an
    UNDERRUN. R1 at the worker entry; 16 KiB stack, no recursion, small locals;
    aptHook parks ndsp calls while suspended; close joins the worker, then closes
    the files. Music lines: `music: <name> on chN: primed|NOT primed (ms)`,
    `music: <new> for <arena> (was, fading)`, `music: prime <name> for <arena>`.
  - Removed (now unused on the 3DS): the bank's music prefetch/step/decode use in
    main_3ds.cpp, `releaseMusicExcept` use, the lent music reader
    (`musicRead*`, render.h's `mdk_render_*_music_*` seam on all backends, the
    file thread's `kChannelMusic`; its reserved slot stays a spare so the texture
    streams' share is unchanged). `audioDspOpen()` no longer takes a bank. The
    bank's decoded budget 6 -> 4 MiB (effects only). The core prefetch itself
    stays: the Linux frontend uses it.
  - `stage_romfs.sh` links `mdk_3ds/music` into `romfs:/music`.
- **Not converted / not played:** MISC/OPTIONS.BNI's MAINSONG (the menu song; the
  mod's is 13.6 MB of 44.1 kHz stereo) is not played by this port on any target
  (main_menu.cpp: "MAINSONG/OPTSONG are not ported"), so it is not converted.
- **RomFS:** the music adds 64 MB; the GOG LEVELnO.SNI archives stay staged (the
  bank still answers script-visible metadata and corridor geometry from them;
  a script may play an O-archive entry as an effect), so the original music
  samples ship twice in the .3dsx: about 23 MB. Not stripped.
- **Evidence:** see the hardware entry of this branch.
- **Commit:** this one.

## 2026-11-25 -- no mip chain for textures only drawn Original-shaded (branch perf/3ds-memory)

- **Owner's words:** "No mip chains for textures never drawn with mipmaps (sky
  slices, canvas fonts/pictures): pixel-identical output required."
- **Why it is pixel-identical:** 06_draw.inc lets the sampler descend a chain only
  for a draw whose shading is not Original (`mipped`), and writes `maxLevel = 0`
  otherwise; the sky's slices and every canvas draw (fonts, pictures, HUD) are
  Original-shaded. Level 0 is the same bytes with or without a chain
  (pica::buildMipChain writes below level 0 only; the 16-bit store is chosen from
  level 0's alpha), so the sampled texels are the same.
- **What:** `C3dTexture::noMips`; makeTexture and the chunked expansion build no
  chain for it. Set by a new seam `mdk_render_mark_unmipped` (render.h; no-op on
  Linux and in the test stubs), called for each sky slice in buildSky3ds; by
  `mdk_render_mark_canvas` (font atlases, screen pictures: said at creation, so
  their first make has none); and by the first canvas draw's RGBA8 pin (from the
  texture's next make on; no extra re-make is forced for it). Compressed
  (.t3x) and streamed pictures are untouched.
- **Saving:** a third of each such texture's level-0 bytes (the sky's two
  slices on level 3, the menu/HUD atlases and pictures); measured in the
  hardware entry of this branch.
- **Evidence:** c3d_frame 64 checks / 167 arms / 29 probes; hardware in the
  branch's hardware entry.
- **Commit:** this one.

## 2026-11-25 -- the linear heap 24 -> 28 MiB (branch perf/3ds-memory)

- **Owner's words:** "I dont want to drop from 256x256 for OG 3DS. We shouldnt have
  to." Move freed main memory to the linear heap on the Old 3DS with an explicit
  margin above the measured in-play peak; keep the New 3DS split correct.
- **Measured first (base 4d9264f3 walk, hw-logs/base-walk-report.md):** main cap
  40.02 MB; highest main use in play over levels 3-8 30.63 MB (level 8), at load
  29.48 MB (level 4); level 8's HD set at 256 is 8,538,976 B against 5,178,112 B
  of room above the 7 MiB play reserve (12,518,144 B free at the decision): short
  3.36 MB, so 103 files went to 128.
- **What:** `kLinearHeapBytes` 24 -> 28 MiB. Old 3DS (65,200,128 B after the
  image): linear 29,360,128, main 35,840,000 -- 5.2 MB above the highest in-play
  main use measured (and that figure still had music decoded in main, which the
  DSP-ADPCM stream removed). New 3DS (124 MiB, dump 41's region): main 95.04 MiB
  (inside the 96 MiB area; the cap no longer binds there), linear 28 MiB (was
  27.04). Not more on the New 3DS: a larger linear heap puts levels 3/6/7 on the
  512 tier (a visual and GPU-cost change needing an owner A/B). heap_split
  tests updated (the Old 3DS boot-log figures, the boundaries at 28 MiB).
- **Evidence:** see the branch's hardware entry.
- **Commit:** this one.

## 2026-11-25 -- the music primes are kept across starts (branch perf/3ds-memory)

- **Why:** the first hardware walk of the DSP-ADPCM stream (level 8,
  `hw-logs/2026-11-25-fw-8.log`) showed a primed track used up by its start: going
  back through the same door (GUNT_2's DUNE_M2) found no prime and read the track's
  start on the worker first (105 ms late), because the door bubble hints a track
  once per change of its arena.
- **What:** a prime closes its file once read and keeps its bytes and the place
  they end (header, sample, predictor history); a start copies the bytes and opens
  its own file at that place. So a hinted track stays primed until two other
  wishes replace it. The music log names each start's channel and whether it was
  primed (the start's own serial, not the newest request's) and each underrun's
  channel and track.
- **Commit:** this one.

## 2026-11-25 -- Kurt's level animations in kurt.pak; no HD lookup for Kurt (branch perf/3ds-memory)

- **Owner's words:** "yes do all 3" (an Opus review's three items, relayed). This
  is item 1: the base walk's only gate FAILs (hw-logs/base-walk-report.md: late
  25 on level 6, late 8 on level 4) were Kurt's level animations -- K_SLIP,
  K_SLIDE, K_FSLIDE (level 6), K_SURF (level 4) -- made as 16-bit index textures
  with a 128 px HD copy streamed per frame, drawn SD until it landed.
- **Review claims verified:** the level animations were added after
  loadKurtFrames3ds (so no kurt.pak copy could be attached); the exporter read
  TRAVSPRT.BNI only; the lookup prefers a level copy (`pack->find(name, level)`).
- **What:**
  - `kurt_frames_export.cpp` also exports KurtSprite's kLevelAnimations from the
    level's SNI archives (TRAVERSE.SNI, LEVELnS.SNI, LEVELnO.SNI, the later one
    winning, as SoundBank::animation does), through the level's palette, so the
    converter packs them (original resolution, >256 fitted to 256, as every
    frame). kurt.pak: 408 -> 455 frames, 1,196,849 -> 1,295,281 bytes (+98 KB
    of romfs); they stream and rotate in the existing sprite budget, not pinned.
  - main_3ds.cpp: loadKurtFrames3ds runs after the level-animation loop;
    `kurtSprite.setMods(&hdPack)` is gone (the 3DS asks the HD pack for no Kurt
    frame; the owner's SD pack keeps its K_* files, unused -- no re-upload).
  - KurtSprite::prefetchNext reads ahead the level animations that are no state
    (K_SURF, K_SURFJ) after the states' (Linux has no pack: no change there).
  - HD spec 3.1/3.2/4 say so.
- **Not in this commit:** the toggle-on re-request of "Kurt's non-pack frames"
  (04_textures.inc) also serves the HUD's pictures; it goes with item 3.
- **Evidence:** vm_tests, main_3ds_flow pass; hardware in the branch's walk.
- **Commit:** this one.

## 2026-11-25 -- HD back on frees the originals before the set is read (branch perf/3ds-memory)

- **Owner's words:** "yes do all 3" (item 2): the HD off->on dip, 269,952 bytes
  of linear free on level 8 right after the hold (base walk).
- **Cause (verified):** the HD-off stretch makes the HD-only textures' packed
  originals; on toggle-on the boundary pass freed each only once its pinned copy
  was resident (04_textures.inc), and during the menu's hold no frame begins, so
  `gpuPending` stayed set and none went until the whole set had been read on top
  of them.
- **What:** in `mdk_render_set_enhanced_toggles`, HD going back on between frames
  with a set pinned: wait for the GPU (`gxCmdQueueWait(nullptr, -1)`: libctru
  2.7.0's implementation ignores the queue argument and waits on the running GX
  queue -- the wait C3D_FrameBegin does -- read off libctru.a's gxqueue.o), then
  free every HD-only texture's original whose pinned copy is not given up
  (`freeHdOnlyOriginals`, shared with the boundary pass). A copy that fails later
  leaves its texture to the packed original, read again like any evicted one.
  The toggle-on peak is not counted into the tier decision.
- **Evidence:** c3d_frame passes; hardware: the walk's toggle-on lines.
- **Commit:** this one.

## 2026-11-25 -- the HUD's and the bomber's HD pictures are their only copy with HD on (branch perf/3ds-memory)

- **Owner's words:** "yes do all 3" (item 3). Rule: with HD on, covered pictures
  load ONLY the HD file -- no standard read or expansion, no pop-in (resident
  before the loading screen ends); HD off and the live toggle still work; Linux
  unchanged.
- **Review claims verified:** hud_view.cpp's loadImage and PICKUPS frames, and
  bomber_overlay(_mods).cpp's BOMBTARG/CROSS, created the index texture (made at
  once by createIndexTexture: makeTexture or the chunked expansion) and THEN linked
  the HD file (`mdk_render_replace_image_compressed`), so the standard copy was
  expanded and kept beside the HD one for the level. No other caller links a
  canvas picture to the HD pack (menu screens, fonts, the sniper screen have
  none).
- **What:**
  - New seam `mdk_render_create_hd_image(w, h, indices, palette, hdPath)`
    (render.h): on the 3DS an index texture linked to its HD copy and HD-only --
    nothing is made at creation; with HD on the copy is the picture (06_draw.inc's
    HD-only path, the indices never expanded); with HD off the first draw makes it
    from the indices kept. Linux and the test stubs: the index texture (no
    compressed pack there; Linux's rgba replacement path is unchanged).
  - `mdk_render_pin_hd_set` pins every such picture's copy with the level's set,
    so the loading screen holds for it and the toggle brings it back; the
    toggle-on re-request of "other linked copies" (HUD, Kurt's non-pack frames)
    is gone -- the pictures are pinned and Kurt has no HD copy (item 1).
  - hud_view.cpp: SC_STAT, SKULL, SNIP_TXT and the PICKUPS frames resolve their
    HD file first and use the seam; bomber_overlay: `BomberOverlay::hdPaths`
    (in the mods file, so the goldens' binary still links the overlay without
    ModImages) resolves BOMBTARG_0/CROSS_0 and `load` takes them.
  - HD spec 3.1/3.2/4 updated.
- **Evidence:** host suites; hardware: the walk's covered-standard census.
- **Commit:** this one.

## 2026-11-25 -- the HD replace seams that nothing reaches are removed (branch perf/3ds-memory)

- **Why:** after items 1 and 3 no caller can reach `mdk_render_replace_compressed`
  (its only caller, KurtSprite's compressed-mods branch, needs `setMods` with the
  3DS's compressed pack, which main_3ds.cpp no longer does; the desktop's mods are
  never compressed) or `mdk_render_replace_image_compressed` (no caller left).
- **What:** both seams out of render.h, the 3DS backend, the Vulkan stubs and the
  test stubs; KurtSprite keeps its decoded-mod path (Linux) and its `hdSkipped`
  count; mods_tests' "never attached to an HD copy" checks counted calls to the
  removed seam and go with it (the same tests still check no index texture and
  one pending file id).
- **Per-surface HD streaming is still reachable**, so it stays: a level whose set
  does not fit (`DOES NOT FIT: streamed per surface`), and the HUD/bomber pictures
  in that case (pinned only with a set). Nothing else of it is provably dead.
- **Commit:** this one.

## 2026-11-25 -- the music reads a track's short last frame (branch perf/3ds-memory)

- **Found on the console** (`hw-logs/2026-11-25-fw-8.log`, the walk of the DSP-ADPCM
  stream): `music: UNDERRUN on ch23 (CORRIDOR): ... every buffer back, at sample
  86016 of 92308`. Every committed .dsp is 1-7 bytes shorter than whole frames:
  gc-dspadpcm-encode writes the last frame only as far as its samples need. The
  reader asked for whole frames, the last read came back short and was treated as
  a failure, and the track could neither finish nor loop: the channel drained,
  restarted, read nothing again, and went silent for the rest of the level.
  (The earlier commit's underrun line, which now says why and where, is what
  showed it.)
- **What:** the stream knows the file's data size (`ftell`, as T2K does) and its
  byte position; the last read takes what the file holds and zero-fills the rest
  of that frame (never played: the buffer's sample count stops at the track's
  length); loop, seek and prime adoption keep the byte position.
- **Commit:** this one.

## 2026-11-25 -- eight seconds of music queued per stream (branch perf/3ds-memory)

- **Owner's words:** "we shouldnt be so stingy with memory that we arent holding
  an adequate buffer for the music and sounds."
- **What:** 24 ADPCM wave buffers per music channel (8.06 s at 32 kHz, was 6 /
  2.0 s): 294,912 bytes of linear memory for both streams (was 73,728; +221 KB).
  A start still queues two seconds at once (6 primed buffers, or read on the
  worker) and the worker tops the queue up six buffers a pass; the primes stay
  two seconds (73,728 bytes of main memory for both).
- **Why that size:** measured on the Old 3DS walks, the slowest music buffer read
  148 ms, an unprimed start 105-145 ms; the longest stretch the game itself is not
  drawing is the HD set's toggle-on hold, 12.1 s on level 8, during which the
  worker kept reading. Eight seconds is fifty times the slowest read.
- **The underrun the walk showed was not a buffer size**: it was the short last
  frame (the commit before this one). The hardware entry gives the counts.
- **Commit:** this one.

## 2026-11-25 -- perf/3ds-memory on the Old 3DS: the walk, before and after

- **Base walk (4d9264f3) and final walk (4bf1744c)**, every level 3-8 through door
  crossings, one level transition (7 -> 6), the HD off/on toggle, the scope:
  `.git/worktrees/memory/hw-logs/base-walk-report.md` (both tables), logs
  `2026-11-25-bw-*` and `2026-11-25-fw-*`. Console old3ds-lan167 (CFGU model 0,
  268 MHz, L2 off, stereo on), owner config, HD on, harness on throwaway branches
  only (removed afterwards; logs kept).
- **Results:** level 8's whole HD set resident at 256 (was 103 files at 128);
  levels 4 and 5 now on the 512 tier (fits); every level gate PASS (the base's
  level 4/6 late HD draws are gone), 0 standard copies beside an HD copy; linear
  after HD back on 2.40 MB on level 8 (was 0.27); main cap 35.82 MB against an
  in-play peak of 30.41 MB (level 4); music 0 underruns, 0 missing, effects 0
  evictions/misses; frame means within +-0.3 ms of the base.
- **Found on the console and fixed on the way:** the encoder's short last frame
  (music went silent at a track's end), primes used up by one start.
- **Host and builds:** tools/check.sh ALL GATES PASSED (gates_frames PASS);
  tests/formats 200624 checks, 0 failures; tests/scripts all suites pass; clean
  `make -C mdk_3ds` zero compiler warnings, no harness strings in the ELF.
  Mandarine r1.2.1 (md5 0d2adab6) on DISPLAY=:99, one instance, `emurun.sh
  --seed-sdmc` (HD pack, enableLighting=0), A by xdotool: menu -> briefing -> fall
  -> level 7, HD set 169/169 resident, music started, main loop
  (`hw-logs/2026-11-25-emu-smoke-play-4bf1744c.log`).
- **Player build:** `.git/worktrees/memory/hw-logs/play-<hash>.3dsx` / `.elf`.
- **Commit:** this one (ledger only).

## 2026-11-25 -- the object pass skips `dead`, not isRemoved's scan (branch perf/3ds-removed-scan)

- **What:** `main_3ds.cpp`'s object pass (and `mdk_linux/src/main.cpp`'s twin)
  tests `obj.dead` instead of `runtime->isRemoved(&obj)`. isRemoved walks
  `removed_` (every object removed so far this level) once per visible slot per
  presentation, so the cost grows with play. One token per frontend, no new
  state; the gate `main_3ds_flow_test.sh` check 14 accepts either skip.
- **Why it is the same skip:** remove() is the only writer of `dead = true` in a
  running level and sets it as it appends to `removed_` (spawns and box spawns
  start `dead = false`; the deque only grows, so a removed pointer never aliases
  a live slot). The other writer is a save's `"Dead"` field, on a fresh runtime;
  neither the port (script_snapshot.cpp, `!dead` filter) nor the C#
  (ScriptRuntime.Snapshot.cs:45) saves a dead object, so it is false in every
  real save -- and a hand-made `"Dead": true` would draw nothing either way,
  because ObjectView::addObject returns on `obj.dead`. Gameplay callers of
  isRemoved are unchanged (not measured here).
- **Cost measured on the host** (Linux build with temporary counters, removed
  before the commit; `--headless --god --fixed-step`, walk
  `forward+fire` 2 min, 7200 frames): removed objects and pointer comparisons
  per presentation at the end -- L3 217 / 51k, L5 749 / 575k, L7 66 / 5k,
  L8 400 / 167k. `dead == isRemoved` held on all 4.4M visible-slot queries.
  The 3DS build's isRemoved loop is 6 instructions a pointer (ldr, add, cmp,
  beq, cmp, bne; disassembled from this branch's mdk.elf); at about 6 cycles
  each pointer L5's 575k is ~3.5M cycles, ~13 ms at 268 MHz, and L8's 167k
  ~4 ms (estimates from instruction counts, not a console measurement). Payoff bar: over 0.3 ms (1% of a 30 Hz frame) -- crossed after
  about a minute of play on L3, L5 and L8.
- **Test:** vm_tests `FrontendDeadSkipMatchesIsRemoved` (an attached chute
  removed first, a repeated removal; every slot's dead == isRemoved; a dead
  object not in `removed_` draws nothing, a live one draws).
- **Evidence:** `make -C tests/scripts test` all suites pass (the new vm test
  included; main_3ds_flow 22 checks / 64 arms red); `tools/check.sh` ALL GATES
  PASSED, gates_frames PASS on this branch's Linux build (pinned frames
  unchanged); clean `make -C mdk_3ds`, no compiler warnings, no harness strings.
  Player build: `.git/worktrees/perf-removed-scan/hw-logs/play-removed-scan.3dsx`
  (md5 8b8acd5ddb1e607c94876660fdc31d9c) / `.elf` (88a288c7b8c668357e8cebab3773f185).
- **Not verified:** a console timing of the gain; Mandarine was not run (the
  emulator slot was held by other projects' instances all session).
- **Lines:** +4/-1 main_3ds.cpp (3 comment), +2/-1 Linux main.cpp, +50 vm test,
  +6/-3 gate. No new state.
## 2026-11-25 -- the New 3DS asks for 804 MHz + L2 (branch perf/3ds-n3ds-speedup)

- **What:** `main_3ds.cpp`, after the log opens and before gfxInitDefault:
  `APT_CheckNew3DS`, and on a New 3DS `osSetSpeedupEnable(true)`; one boot line,
  `main: New 3DS, 804 MHz + L2 requested` or `main: Old 3DS, 268 MHz (no speedup
  to request)`. 14 lines (6 of them comment), one local bool, no new state. The Old 3DS makes no
  ptm:sysm call.
- **Why:** nothing in the game asked for the fast mode. A .3dsx launch carries a
  descriptor with the 804 MHz / L2 bits clear, and `mdk_3ds/cia/mdk.rsf` asks
  `CpuSpeed: 268MHz`, `EnableL2Cache: false`, so the owner's New 3DS has been
  running MDK at the Old clock. Sibling ports on the same console do the same
  call (`../forsaken` main_3ds.cpp, `../t2k` applyNew3dsSpeedup).
- **libctru 2.7.0, read from the linked `libctru.a`:** `osSetSpeedupEnable`
  stores `__ctru_speedup` and calls `PTMSYSM_ConfigureNew3DSCPU(3)` through a
  transient ptm:sysm session (nothing if the session cannot open);
  `aptWaitForWakeUp` calls `__ctru_speedup_config` (three call sites), so the
  request is re-applied after HOME / applet returns without a hook of ours.
  `mdk.rsf` already lists `ptm:sysm`; it is left at 268 MHz / L2 off: the run-time
  request covers both packages, and changing the exheader would be a second,
  separately tested variant.
- **Timing code:** the frame clock (`clock_3ds.h`), the stream clock, the
  texture-upload budget and the audio timers all divide `svcGetSystemTick` by
  `SYSCLOCK_ARM11`; the tick keeps its 268 MHz rate at 804 MHz (libctru's own
  time base, and t2k's game clock does the same with the speedup on). No
  cycle-counted busy loop exists in `mdk_3ds/src`; the waits are
  `svcSleepThread`. Worker priorities and cores are untouched.
- **Owner check (New 3DS, cannot be done here):** start MDK, get into a level,
  open Rosalina (L + D-pad Down + Select) -> **New 3DS menu** while MDK runs. It
  names the action each entry would take: "Set clock rate to 268MHz" and
  "Disable L2 cache" mean the game is at 804 MHz with L2 on; "...to 804MHz" /
  "Enable L2 cache" mean it is not. Close Rosalina without choosing. Repeat after
  a HOME-menu round trip and after closing/opening the lid. `sdmc:/3ds/mdk/mdk.log`
  should say `main: New 3DS, 804 MHz + L2 requested`. The game must run at the
  same speed as before (a 3x-fast game would mean the tick rate moved).
- **Not verified:** the actual clock (no console here; the appliance is the Old
  3DS and is in use elsewhere); the lid-sleep path (libctru re-applies on
  wake-up from HOME/applets; sleep is the owner's check above); the frame-time
  gain.
- **Evidence:** clean `make -C mdk_3ds` (devkitARM, libctru 2.7.0) with no
  compiler warnings; the ELF links `osSetSpeedupEnable`, `__ctru_speedup_config`,
  `APT_CheckNew3DS`; no harness strings. Player build:
  `.git/worktrees/perf-n3ds-speedup/hw-logs/play-n3ds-speedup.3dsx`
  (md5 162a3f3723fa5eab986a77484e6d7c61) / `.elf` (477add5cd2373d6a4b62cfdd474dbf0e).
  `make -C tests/scripts test` all suites pass; `tools/check.sh` ALL GATES PASSED
  (gates_frames PASS, smdh SKIP: no .cia). Mandarine NOT run: the machine's
  emulator slot was held by other projects' instances for the whole session (the
  one-instance rule), so there is no emulator boot of this build.
## 2026-11-25 -- a debris piece's culling radius is measured once, not every frame (branch perf/3ds-effects-caches)

- **Owner's direction:** two caches from the outside review's ticket D
  (`.git/mdk-review/mdk_3ds_stereo_performance_spec.md`): the debris culling radius and
  the final halo tint, each kept only if it is expected to save about 0.3 ms per
  presented frame on the Old 3DS in a debris storm ("I didnt want to implement a bunch
  of shit that adds complexity without payoff"). Nothing else from ticket D.
- **What:** `Debris::Piece::reach` (debris.h), -1 until measured, put back to -1 by
  `Piece::reset` (every `take()`, so a reused pool slot starts unmeasured).
  `EffectsView::build` measures it at the piece's first culled build with the same loop
  (corner order, `mathMax`, the squared length, `sqrtf`) and reads it after that. The
  corners are written only where a piece is made (shatter, break-up, spark, all after
  `take()`), so the radius cannot go stale. A NaN radius stays NaN and stays cached
  (`NaN < 0` is false); 0 is a valid radius. The culls' margin, near-plane rule, zoom and
  thresholds are untouched, as are the float flags. 18 lines of game code (+13 -8);
  +4 bytes a piece on the 3DS (`sizeof(Piece)` 140 -> 144, measured with devkitARM),
  2,400 bytes over the 600-piece pool; effects_view.o text +12 bytes.
- **Why, measured first:** the storm (L8_hazards_debris: up to 361 pieces, 5,064 corners)
  spent, before this change, 2.0 ns a corner (27 ns a piece) on the radius on the host
  (Ryzen, -O2, `MDK_FX_BENCH`). On the ARM11 the loop (devkitARM 15.2 -O2 disassembly) is
  three loads, a dependent vmul/vmla/vmla chain and two vcmp+vmrs+branch pairs (mathMax's
  NaN test and compare) per corner, with nothing to overlap between corners: an
  ESTIMATE of 35-55 cycles a corner, 0.66-1.04 ms per presented frame at the storm's
  peak at 268 MHz (the host time times the ledger's 50-60x integer ratio gives 0.51-0.61
  ms, its 130-190x whole-tick ratio 1.3-1.9 ms). It is at or above 0.3 ms for 116-140 of
  the run's 400 steps (about two seconds of storm); ~0 ms with no debris. What is left a
  piece is one load, compare and branch. Host build before/after (all six cameras,
  mean over the run, three interleaved runs on a loaded machine): 31.8-39.4 -> 30.0-30.6 us.
  Estimates, not a console measurement: the hardware appliance was with another agent.
- **The halo tint cache was measured and NOT built:** three `powf` a glowing sprite cost
  4 ns a call on the host; devkitARM's `powf` (libm armv6k/fpu, the optimized-routines
  double-precision one) is ~80 instructions with a ~110-cycle chain of dependent f64
  VFP operations, ~150 cycles a call: at the storm's 96 glowing sprites 0.16 ms per
  presented frame (0.11 ms at the backend's 64), 0.06-0.22 ms by the host ratios. Under
  the 0.3 ms bar, so dropped.
- **Evidence:** `tick1 dump effects` / golden `tests/scripts/golden/L8_effects_storm.txt`
  (new, in the `tick1` suite): the storm with six cameras every step (the 3DS culls at
  the default and widest stereo margin, a 6-degree zoom, an eye inside the cloud through
  the near plane, a frustum edge through the cloud, no cull), every vertex, draw and halo
  hashed as bits. The golden was written by the build BEFORE the cache and matches after
  it byte for byte; the only added line is `reach checked=48813 differ=0` (every measured
  radius against the old loop, as bits, every step). It covers 17 pool slots reused with
  another shape, zero-size and NaN-size sparks, halos measured late (pixels away at the
  entry's making), a cleared view, and the other arenas' palettes (identical on level 8).
  Non-vacuity: without the reset in `Piece::reset` it fails at s=100.
## 2026-11-25 -- the main menu's songs as DSP-ADPCM (branch perf/3ds-memory)

- **Owner's words (relayed):** the title screen needs its music -- MAINSONG on the main
  menu, OPTSONG under the options -- behaving exactly as the game does; the soundtrack
  mod where it replaces them, 32 kHz mono .dsp, committed, same converter and loudness.
- **Verified first:** the C++ port never played either song (4d9264f3's main_menu.h
  and menu_items.h list them as not ported; no frontend plays a menu song). The owner's
  memory of title music is the C# build's, not this port's.
- **What:** `music_dsp_convert.py` also converts the front end's two songs into
  `mdk_3ds/music/menu/`: MAINSONG from MISC/OPTIONS.BNI (the soundtrack's 77.5 s
  44.1 kHz stereo replaces the GOG 39 s 22 kHz 8-bit; loudness matched to the GOG
  song, +6.9 dB through the limiter, 1,416,613 bytes) and OPTSONG from MISC/MDKSOUND.SNI
  (the soundtrack has none: the original's 3 s loop, no gain, 55,099 bytes). The
  levels' median gain ignores the menu, so every level track is byte-identical
  (re-run checked: no level .dsp changed); CONVERT_REPORT's rows now name the folder.
- **Commit:** this one.

## 2026-11-25 -- the 3DS main menu plays MAINSONG, and OPTSONG under its options (branch perf/3ds-memory)

- **Owner (relayed):** no music at the title screen on play-08f80f9c; play the two
  songs exactly as the game does.
- **Behaviour, from the C# (9708e8d6^: Menu/MainMenu.cs, Menu/MenuItems.cs,
  Flow/Game.cs):** MAINSONG starts when the main menu opens (under the INTRO1A
  splash too), loops forever on the music bus at full gain; the options stop it and
  start OPTSONG once (it plays on across the options' own pages); going back stops
  OPTSONG and starts MAINSONG again from its beginning; any screen change stops
  everything (Game.Show's StopAll), so the briefing, the fall and the level start
  silent of it, and the menu reached again (from a level, a death, the statistics)
  starts MAINSONG afresh. Volumes are the settings' master and music bus gains,
  applied every frame so the Audio page is heard at once.
- **What:** mdk_core: `MainMenu::song()` / `songStarts()` and MenuItems'
  `optionsSong()` (the C#'s two _songVoice fields as state; menu_tests pin the
  sequence: open, options, an options page and back, back to main, the quit page,
  opening on the options). 3DS: menu_screens_3ds.cpp opens the DSP path with the menu
  screen -- a bank that knows only romfs:/music/menu's two streamed tracks, a mixer,
  the binder's music channels -- plays the song the menu names, and closes it (worker
  joined, buffers freed) when the flow leaves the menu, before the next screen opens
  its own audio. `audioDspMusicRegisterFolder`; the folder is forgotten at close.
  OPEN_ITEMS updated.
- **Not done:** the Linux frontend's menu stays silent (it has no streamed-music path;
  the core state is there for it); OPTSONG under the in-level pause menu's options (the
  C# PauseMenu shares MenuItems, so the original's pause options played it too);
  SND_PUSH and OPTBUTT (out of scope); the movies' sound (not wired on either target).
- **Evidence:** menu_tests; tests/formats, tests/scripts pass. Hardware
  (old3ds-lan167, throwaway harness pressing keys, `hw-logs/2026-11-25-mm.log.partial`):
  menu -> `music: MAINSONG on ch23` -> options -> `OPTSONG` -> an options page and back
  (no restart) -> back -> `MAINSONG` again -> New Game -> briefing, fall (menu audio
  closed) -> level 7 `TRACK11 on ch23` -> MAIN MENU -> `MAINSONG` again.
- **Commit:** this one.

## 2026-11-25 -- the door-crossing hitch: SD log lines off the main thread; music and file workers off its core (branch perf/3ds-memory)

- **Owner (relayed):** "very slight hitching again between areas" on 08f80f9c (New 3DS,
  HD on), not on 4d9264f3; "I want that kind of stuff on the second core".
- **Root cause, measured** (old3ds-lan167, 268 MHz, L2 off, stereo on; level 8, a
  teleport-and-walk route through 12 arena changes, 6 of them walked corridor doors;
  throwaway harness timing each slow frame's spans and its SD log lines):
  - bisect 4d9264f3..08f80f9c: the extra time arrives with 71e4f946 (music streaming);
    the 840 corridor entry is 140-155 ms on every build from it on (5 runs) against
    94-127 ms on 4d9264f3 (3 runs);
  - every log line is `fflush`ed to SD by its caller and costs it 10-20 ms; a door
    crossing writes 3-5 lines: 21-46 ms of the entry frame on 4d9264f3, 44-93 ms on
    08f80f9c, which adds `music: X for Y` (inside the simulation step: +10 ms sim on
    every crossing) and the prime line, while its worker's reads share the card;
  - not the cause: the 512 tier / 28 MiB linear (LINEAR24 run unchanged), the music
    worker's CPU (MUSICOFF, MUSICTRICKLE, a lower-priority worker, deferring primes
    250 ms: none removed it), MIPMAPS (4d9264f3 with MIPMAPS off still 90-144 ms).
- **What:** `log3dsPrintf` queues the line (16 KiB) for a writer thread that writes and
  flushes at once (a full queue is written by the caller; close joins and drains).
  `side_core_3ds.h` picks a worker's core: 2 on a New 3DS, the one system-core slot
  (APT_SetAppCpuTimeLimit) on an Old 3DS for the music worker, else today's default
  core; every threadCreate retries on core -2 if refused. The music worker takes the
  system core (Old) / core 2 (New); the file reader and the log writer take core 2 on
  a New 3DS and stay on core 0 below main on an Old one (one app thread fits on core 1).
- **Evidence** (corridor entry frames, ms; 33 = no frame over 45 ms):
  4d9264f3 94/90/60 at 840/1130/1430 (MIPMAPS on), 144/136 (off); 08f80f9c 151/90/57,
  180/124 (off); this branch 33 at all six crossings in 6 runs: MIPMAPS on x2, off x2,
  music worker back on core 0 (log thread only), system-core share 10%. 0 music
  underruns in every run. Frames over 45 ms per 90 s run: 91 (4d9264f3, spike lines
  only) -> 29-33.
- **No measured gain from the core moves on the Old 3DS walk:** the log writer alone
  gives the same frames as all three changes (both 33 at every crossing; mean CPU busy
  7.29 vs 7.33 ms). They are separate commits so they can be dropped.
  System-core share: 10% and 30% measured the same, so 10%.
- **Not verified:** a New 3DS on hardware (core 2: Mandarine, an emulated New 3DS,
  ran all three threads there, menu and MAINSONG fine, `hw-logs/emu-smoke-a2aed4ff.txt`);
  the CIA (cia/mdk.rsf AffinityMask 1, CanAccessCore2 true: the fallback covers a
  refusal); HOME and lid sleep with a system-core thread (no remote HOME on the
  appliance).
- **Doorway texture work off main (assessed, not done):** with the log moved, no
  corridor entry reached 45 ms with MIPMAPS on or off on this walk, so moving the
  original expansion and mip-chain build off main would buy nothing measurable on the
  Old 3DS; it would need the expansion state (source, palette, chain buffer) handed to
  a worker, cancelled on eviction, and a wait when a draw needs it now. On an Old 3DS
  the only free slot (core 1, 10-30%) is too small for it.
- **Commits:** c93b2ede (log writer), 411bdc95 (music worker core), a2aed4ff (file
  reader core), this one (10% share, ledger).
## 2026-11-25 -- cleanup/split-large-files: the oversized sources split along their seams

- **Why (all entries below):** the owner asked for the files over 1500 lines to be
  split so they can be read at a glance (AGENTS.md section 10, plain flat code). Pure
  code movement: no behaviour change, no renames, no new abstractions. Where the
  pieces share file-static state (anonymous-namespace helpers, `static` functions)
  they become `.inc` fragments of the SAME translation unit, in the original order
  -- the renderer_c3d.cpp / renderer_vk.cpp precedent -- so the object code can be
  checked byte for byte instead of argued.

### c3d/06_draw.inc (1758 lines) split into five fragments
- **What:** `06_draw.inc` (561: the combiner stages, haze, prepareDraw),
  `06_draw_submit.inc` (540: drawRecorded, the diagnostic triangle), `06_glow.inc`
  (336: the glow bloom pass), `06_queue.inc` (221: coalescing, prepareQueue,
  replayQueue), `06_glow_billboards.inc` (116). renderer_c3d.cpp includes them in
  the original order. Comments that named a moved function by file now name its
  new file.
- **Evidence:** `renderer_c3d.o` built with the 3DS release flags is byte-identical
  to main's (md5 7eed41db, whole object and disassembly); tests/scripts
  c3d_frame_test.sh passes (it expands `c3d/*.inc` like the compiler).
- **Commit:** this one.

### c3d/03_frame.inc (2184 lines) split into six fragments
- **What:** `03_frame_state.inc` (516: the render debug switches, the deferred-texture
  settle, the forward declarations, the GPU state setters and their dedupe,
  bindProgram), `03_eye.inc` (285: installEye, edge smoothing),
  `03_shadow_probe.inc` (314: the GPU read-back and the sun shadow's ramp/native
  tests), `03_frame.inc` (423: the dedupe's log line, mdk_render_begin_frame),
  `03_shadows.inc` (539: the frame's light, the shadow map and caster pass),
  `03_toggles.inc` (127: haze, the HD-only originals, the toggles' setter, the 30 fps
  cap). Same include order as the original file; function-specific comment
  references follow their function.
- **Evidence:** `renderer_c3d.o` (3DS release flags) byte-identical to main's (md5
  7eed41db); c3d_frame_test.sh passes.
- **Commit:** this one.

### c3d/04_textures.inc (1888 lines) split into five fragments
- **What:** `04_textures.inc` (421: eviction, slots, the expansion helpers, the
  compressed and streamed imports), `04_expansion.inc` (266: the chunked
  expansion), `04_make.inc` (396: the orig pack's reads, the HD rule,
  makeTextureNow), `04_hd_stream.inc` (532: the HD stream), `04_streams.inc` (289:
  the orig pack's pump, the loading screen's settle, the resident HD set).
- **Evidence:** `renderer_c3d.o` byte-identical to main's (md5 7eed41db);
  c3d_frame_test.sh passes. renderer_c3d.cpp is still one translation unit, so
  nothing about inlining, static state or initialisation order can have moved.
- **Commit:** this one.

### mdk_linux vk_context.cpp (1826 lines) split into a .cpp and three fragments
- **What:** `vk_context.cpp` (510: the helpers, instance, surface, device,
  teardown, swapchain re-creation) and `vk_context/01_swapchain.inc` (607, pasted
  inside the anonymous namespace as before), `02_eye_targets.inc` (221),
  `03_frame.inc` (510: passes, beginFrame, endFrame, submitFrame).
  tests/scripts/linux_refusal_report_test.sh now expands `vk_context/*.inc` the way
  it already expanded `c3d/` and `vulkan/`, so it reads the same text as before.
- **Evidence:** `vk_context.cpp.o` (CMake RelWithDebInfo flags) identical to
  main's after stripping debug info; linux_refusal_report_test.sh PASS (23
  checks, 78 arms red, 7 probes green). Negative control: with the old include
  regex the test FAILS ("endFrame is not in the file", mutation arms inert), so
  the regex change is what keeps its coverage, not a loosening.
- **Commit:** this one.

### game/player.cpp (1794 lines) split into a .cpp and four fragments
- **What:** `player.cpp` (628: constants, helpers, update, turning, items, firing,
  muzzle) and `player_state.inc` (449), `player_vertical.inc` (257),
  `player_platforms.inc` (267), `player_slide.inc` (225), included at the bottom
  in the original order. The @vfp-exempt R6 pins (carry, slide heading x2) moved
  with their functions. player_ledge.cpp and player_sniper.cpp untouched.
- **Evidence:** player.o byte-identical on the 3DS (md5 fab37454); debug-stripped
  objects identical for the Linux build and tests/scripts.
- **Commit:** this one.

### scripts/script_runtime.cpp (5858 lines) split into a .cpp and nine fragments
- **What:** `script_runtime.cpp` (787: helpers, construction, update, doorway geometry)
  plus `script_runtime_{tick,arenas,motion,world,ai,objects,events,squads,combat}.inc`
  (359-889 lines each), listed in the .cpp's header and included at its bottom
  in the original order. Every helper stays file-local; the 17 @vfp-exempt pins
  moved with their code.
- **Evidence:** script_runtime.o byte-identical on the 3DS (md5 15f70338);
  debug-stripped objects identical for Linux and tests/scripts. Negative control:
  swapping two of the includes gives a different object (9e59d7c4), so the
  comparison does see a reorder.
- **Commit:** this one.

### formats/glb.cpp (1732 lines) split into a .cpp and two fragments
- **What:** `glb.cpp` (587: constants, matrices, pack, Glb::read, Glb::write),
  `glb_json.inc` (574: the JSON value, parser and writer) and `glb_reader.inc` (589: the
  glTF Reader class), both pasted inside the anonymous namespace where they stood.
- **Evidence:** glb.o byte-identical on the 3DS (md5 24f31e48); debug-stripped
  objects identical for Linux, tests/scripts and tests/formats.
- **Commit:** this one.

### Not split: main_3ds.cpp, mdk_linux main.cpp, scripts/script_vm.cpp
- **Why:** each is big because of ONE function, and the brief allows extracting a
  function only where that is provably behaviour-preserving. `main()` in
  main_3ds.cpp is lines 175-2898 of 2898 (the level loop alone 1427-2798, with
  ~100 locals and [&] lambdas it shares); `main()` in mdk_linux/src/main.cpp is
  371-3161 of 3161; `ScriptVm::execute` is 567-2490 of 2493 (one opcode switch,
  261 case labels). Moving the few hundred lines around them would not bring
  any of the three near the target, and cutting a function body across files
  with mid-function #includes would be provably identical but harder to read.
  Left for a deliberate refactor (a state struct for the frontends, opcode
  groups for the VM), which is not code movement.
- **Commit:** this one (ledger only, with the last split).

### cleanup/split-large-files rebased onto main f2490d62 (the hitch fix and title music)
- **What:** the seven split commits replayed onto f2490d62; main had not touched
  any split file, so only this ledger conflicted (both sides kept). The pre-rebase
  branch is kept as `cleanup/split-large-files-on-08f80f9c`. No new split: no file
  main changed crosses 1500 lines (main_3ds.cpp 2916, Linux main.cpp 3162 -- both
  left whole as before; audio_dsp_3ds.cpp 1288, menu_screens_3ds.cpp 660).
- **Evidence:** clean 3DS release builds, same devkitARM, of main (detached
  worktree) and of this branch: mdk.elf md5 20748e39 for both, equal to the
  coordinator's reference play-main-f2490d62.elf; all 177 objects byte-identical,
  no path-dependent difference. Clean Linux build and 3DS build 0 compiler
  warnings; tests/scripts `make test` passes (C3dFrame, LinuxRefusalReport and
  the rest; the frame gate's oracle-pixel fidelity arms SKIP, no reference on
  disk); tests/formats 200624 checks, 0 failures; tools/check.sh ALL GATES PASSED
  (gates_frames PASS on the Linux build, gates_smdh SKIP: no .cia).
- **Commit:** this one (ledger only).

## 2026-11-25

### A packed animated strip draws one frame, not the whole strip (spec ticket B, first part)
- **What:** `compressedUv` (06_draw.inc), used by the prepare and by the
  pending-at-submit path (06_draw_submit.inc), now takes the draw and returns its
  frame's slice of the texture's rectangle through the new pure helper
  `pica::compressedFrameUv` (scaleY = (bottom - top) / frames, offsetY = top +
  frame * scaleY). A one-frame texture (Kurt's packed frames, every still packed
  texture) keeps the rectangle bit for bit, whatever frame a draw names. HD copies,
  indexed textures, the filter (an animated draw stays NEAREST) and the mip rule
  (an animated draw stays at level 0) are untouched. No new state; +28 lines in
  pica_matrix.{h,cpp}, +4 net in the two .inc files, +100 test lines.
- **Why:** owner-approved fix. Before, every frame of a packed strip drew the
  whole strip squashed into one quad: SL_MED (32x960 in 32x1024) sent
  (scaleY, offsetY) = (-0.9375, 1) for frames 0, 1 and 29; now (-0.03125; 1,
  0.96875, 0.09375). Affected: the effect sprites that are in the orig pack --
  TRAIL (the debris smoke, 64x64x11), SL_MED, SL_SMA, BUBB, BUBB_POP, PULSE,
  SB_MED, SB_SMA, M_COMM, BONEFLC -- and any arena surface with frameCount > 1,
  which the arena draws at frame 0 as the C# does. The over-1024 strips
  (EXPLODE, SL_BIG, FIRE) are not packed and are not touched here (later item).
- **Frames cannot alias:** the effects/object submissions' consecutive-draw
  shortcut caches only the texture id (the frame is set per draw); the backend's
  coalescing compares the uv words, which now differ per frame (a pending record
  too: its prepare-time uv is the frame's slice of the default rectangle); both
  eyes replay the one prepared record, and the pending path recomputes from the
  same draw->frame in each eye.
- **Evidence:**
  - Host: `testTheCompressedStripFrame` (tests/scripts pica_matrix_tests) samples
    numbered synthetic strips (SL_MED and TRAIL geometry) under NEAREST through
    the helper: every pixel of a 1:1 quad reads its own frame and row (orientation),
    edge samples and minified/magnified quads stay in the frame. With the helper
    forced to the old whole-rectangle answer it fails 68 checks; with the fix 0.
  - Hardware, old3ds-lan167 (Old 3DS), throwaway/anim-frame-hw (main + harness +
    SPRITES=1, a stream of TRAIL and slime drops in front of Kurt, LEVEL=3,
    AUTOQUIT=90), atmctl stereo screenshots mid-run, both cycles FRESH: before,
    TRAIL reads as stacked horizontal yellow/grey bars and the drop as a striped
    blob ("lines through the smoke"); after, round puffs and a solid drop.
    Captures in .git/worktrees/anim-frame/hw-logs/hw-ab.
  - tests/formats 200624 checks 0 failures; tests/scripts make test; tools/check.sh
    ALL GATES PASSED (smdh, frames SKIP); player .3dsx 0 compiler warnings.
- **Not verified:** the ETC1A4 colour of frames whose height is not a multiple of
  4 (BUBB 31, BUBB_POP 30, M_COMM 129) can mix two frames inside one 4x4 block --
  a codec property of the existing pack, not sampling; no Mandarine run (the
  machine's one emulator slot was taken).
- **Commit:** this one.

### The owner's "lines through the smoke": this bug, not screen-door
- **Finding:** the debris smoke is TRAIL (64x64 x 11 frames, 11 ticks, spawned
  by one debris piece in four). Its strip (64x704 -> 64x1024) is in the orig pack
  as ETC1A4, so it drew all 11 frames squashed into one quad: ~11 thin horizontal
  slivers with the background between them. The art itself is solid (0.17%
  isolated texels, no dither). The C# drew sprites at Pass.DoubleSided, which is
  not blended (Renderer.cs blends only Blended/Overlay): an index-0 cut-out with
  depth write, the original's colour key -- so the hard edges are authentic, and
  there is no screen-door transparency anywhere. Blending is unchanged (not asked).
- **Evidence:** decoded frames and the simulated squash in
  .git/worktrees/anim-frame/hw-logs (TRAIL_frames.png, TRAIL_correct_vs_bug.png);
  the hardware before/after above.
- **Commit:** this one (the fix above).

## 2026-11-26

### Linux enhanced mode: an animated texture's colour layers are one frame each (EXPLODE segfault)
- **What:** `getColourView` (mdk_linux/src/render/vulkan/09_colour.inc) built the
  enhanced colour texture's array layers from the index texture's FULL stacked
  height: `colourChain(indices, w, h, frames)` treats `h` as one frame, so it read
  `frames` times past the indices and every layer was the strip from frame f down.
  It now uses `height / frames` (the C#'s `SizeOf`, Renderer.Colours.cs, removed in
  9708e8d6) for the chain and the image, and refuses (the original pipeline draws
  it) a texture whose rows are not whole frames, the C#'s `CanExpand`. +11 lines
  net, no new state.
- **Why:** the census agent's segfault. Reproduced here: `MDK_DATA_DIR=MDK mdk
  --headless --level=5 --at=250,121,-1622,0 --give=SW_BONES --aim=0,1.25
  --walk='sniper@20-22;fire@80-82' --enhanced --fixed-step --seed 1 --frames 900
  --capture-frame=600` -- the parent build (fix-arena-entry-stutter, same 09_colour)
  dies with SIGSEGV after frame 390, gdb: `colourExpand (count=425984)` <-
  `colourChain (width=128, frames=26)` <- `getColourView (frames=26)` <-
  `drawEnhanced` (EXPLODE 128x3328). The fixed build runs to frame 600 and writes
  its capture. Every other animated texture (TRAIL, SL_MED, ...) was drawn from
  wrong layers in --enhanced before this (the shader samples layer = frame with uv
  over one frame, enhanced.frag:161); they read past the indices by less and did
  not fault.
- **Evidence:** the two runs above; tools/check.sh gates_frames PASS on the built
  Linux binary; tests/formats 200624 checks 0 failures; tests/scripts make test.
- **Commit:** this one.

### The animated strips over 1024 drawn on the 3DS as pages (spec ticket B, second part)
- **What:** EXPLODE (128x128 x 26 = 128x3328), FIRE (64x73 x 36 = 64x2628) and
  SL_BIG (64x64 x 30 = 64x1920) -- the only strips over the PICA's 1024 in levels
  3-8 (exporter census: 104 + 48 + 104 arena rows, ONE content key each, so one
  file each for every palette) -- were refused by the orig-pack build and by the
  backend's size guard, so the explosion, the fire and the wound slime were never
  drawn. Now:
  - `arena_etc1_convert.py` writes such a strip as PAGES of whole frames,
    `<name>@<key>.p<k>.t3x`, 1024 / frame height frames a page (EXPLODE 8+8+8+2,
    FIRE 14+14+8, SL_BIG 16+14), ETC1A4, NO mip chain (an animated draw is held at
    level 0). The manifest/byname rows are the strip's own, so the name index finds
    it as before.
  - `mdk_render_create_compressed_file` takes the frame count (render.h; the
    Linux and test stubs follow). In the 3DS backend a height over 1024 makes a
    STRIP id that only lists its page ids (createStrip, 05_resources.inc); each
    page is an ordinary packed original, read on the reader thread and imported at
    a frame boundary, asked for when the warm asks for the strip. A page already
    made for another palette is the same file and is SHARED (one copy a level), and
    pages live in the level scope.
  - `mdk_render_draw_mesh` sends each draw of a strip to its frame's page before
    it is queued (pica::stripPage: page, frame in page, frames in page), so the
    prepare, both eyes' submits, the coalescing and the pending path all see an
    ordinary packed strip; a826ee43's compressedFrameUv picks the frame.
  - New state: `C3dTexture::pages` + `framesPerPage`. Lines added: 152 C++ (05_resources
    74, pica_matrix 34, 06_queue 19, 01_types 8; the rest signature/comments; 18
    removed), 51 test, Python +78/-27.
- **Not changed:** every texture at or under 1024, the HD rule (an animated
  texture still takes no HD copy, so the owner's SD pack is not involved and nothing
  has to be re-uploaded: the orig pack is in the RomFS with the binary), filter/mip
  policy, blending (sprites stay DoubleSided cut-outs, the C#'s).
- **Evidence (host):**
  - `testTheStripPages` (tests/scripts pica_matrix_tests): every frame of the three
    geometries lands on its page/frame, and every pixel centre of a 1:1 quad drawn
    through that page's rectangle under NEAREST reads exactly that strip frame and
    row (page boundaries 7/8, 15/16, 23/24, 13/14, 27/28 included); out-of-range
    frames clamp.
  - `arena_etc1_convert.py --check`: every page's ETC1A4 alpha is the colour key
    texel for texel at the top-left. hw-logs/strip_frames_ref_vs_pages.png: the
    indexed expansion beside the page's encoded frame for EXPLODE 0,1,7,8,15,16,23,
    24,25, SL_BIG 0,1,15,16,29, FIRE 0,1,13,14,27,28,35 -- same order, orientation
    and alpha silhouette; mean RGB error 2-10/255 (the existing ETC look).
  - tests/formats 200624 checks 0 failures; tests/scripts make test PASS;
    tools/check.sh all gates PASS (smdh SKIP, no .cia; frames PASS on the Linux
    build). A read-only review agent over the diff found no serious issue.
- **Evidence (hardware, old3ds-lan167, Old 3DS 268 MHz L2 off, stereo on,
  throwaway/restore-strips-hw{,-before}, LEVEL=8 (in-game level 5) PROFILE=1
  AUTOQUIT=90, BLAST=20: an explosion every 20 steps in front of Kurt -- left,
  centre, right; near and far -- plus a wound on the nearest object; HD on with
  the level's HD set from romfs:/hd (HDROMFS=1, the owner's config; tier 256, 295
  copies resident), every cycle FRESH):**

  | | before (a826ee43) | after | delta |
  |---|---|---|---|
  | linear free, min in play (sampled /15 steps) | 3246 KiB | 2702 KiB | -544 KiB (= EXPLODE 416 + SL_BIG 128) |
  | linear free at loop entry | 6942080 | 6516096 | -416 KiB (EXPLODE warmed at load) |
  | main free (cap - used), min | 10770 KiB | 10756 KiB | -14 KiB |
  | strip draws sent to a page | 0 | 9249 | |
  | textures evicted / main-thread pack reads / failures | 0 / 0 / none | 0 / 0 / none | |
  | steady frame mean | 33.93 ms | 34.54 ms | +0.61 ms |
  | p95 / p99 | 35.5 / 44.6 ms | 41.5 / 46.2 ms | |
  | frames of 3 vblanks / 4+ | 67 / 0 | 118 / 0 | |

  Without the HD set (SD has none on the appliance): linear min 10771 -> 10227 KiB
  (-544), steady 33.85 -> 34.55 ms, p95 34.9 -> 41.4 ms, 23 -> 23 main-thread pack
  reads (all at level start, the same in both: not the strips'), 0 evictions.
  The frame cost is the restored explosions' fill (2-3 128x128 sprites of up to
  ~1/3 screen, overlapping, both eyes), the stress scene's: a game explosion is one
  at a time.
- **Cost by level** (exact page bytes, one shared copy, resident once warmed):
  levels 6-8 EXPLODE + SL_BIG = 544 KiB; levels 3-5 add FIRE = 736 KiB. On the
  tightest level measured (LEVEL8 = in-game 5) the route's linear minimum goes
  3.17 -> 2.64 MB; the earlier "about 2.2 MB" minimum on other LEVEL8 routes would
  be about 1.7 MB. Nothing else was dropped (0 evictions, same HD set, 0 failures).
- **Not verified:** the in-play look on hardware (the stereo screenshots of the
  restored explosion failed: ATM did not commit the sets); other LEVEL8 routes'
  minima; FIRE on hardware; no Mandarine run.
- **Commit:** this one.

### Restore-strips hardware follow-up: the appliance stopped answering after the screenshot run
- **What happened:** after the profile A/B above, a non-profile run of the same
  payload (LEVEL=8, BLAST=20, HD set) was pushed (transfers.log bytes_out
  248731656 verified) and five `atmctl screenshot` sets were asked for mid-run; ATM
  answered each "not committed within 30s", and from then on :8080 and :17491 never
  answered (:17492 open, ping and ARP fine). Trap 8 run in full from this
  workstation: directed discovers, then `cmd reboot` twice with 5 minutes of
  discover+poll after each -- no body, no reboot taken. The device log of that run
  could not be pulled, so whether the game hung or ATM wedged is NOT KNOWN. The
  same code had just completed four profile cycles FRESH (two without the HD set,
  two with it). Needs a physical power cycle; the operator was not asked.
- **Consequently not done:** the stereo screenshots of the restored explosion and
  wound (frame order/orientation in play, both eyes, page boundaries), the level 3
  A/B (FIRE + EXPLODE + SL_BIG = 736 KiB; payloads were built), other LEVEL8
  routes' minima. No Mandarine run either: two Mandarine instances of another
  project were running.
- **Kept:** the logs, payloads (md5 in the report) and the throwaway branches as
  patches (hw-logs/throwaway-patches: the harness, the BLAST hook + counters, the
  HDROMFS root); throwaway/restore-strips-hw{,-before} deleted.
- **Player builds:** perf/3ds-restore-strips 22d11f12 mdk.3dsx md5
  c9445927e8712b98dfbb0a5b25d036a9; test/3ds-restore-strips-fast 7da914a7
  (22d11f12 + 0fbced92 FAST 3DS) md5 8b1623f16b37f122c09cc76c35dbf4e8; both 0
  compiler warnings, in .git/worktrees/restore-strips/hw-logs.
- **Commit:** this one (ledger only).

### Restore-strips: the console back -- the look on hardware, the level 3 A/B, and an HD pairing the strips must not take
- **The look (hardware, old3ds-lan167, LEVEL8, HD set, BLAST=20):** a both-eye
  readback at frame 600 (`hw_cycle --capture`, cycle FRESH; the throwaway branch
  carries fix/3ds-hd-only's writeScreenshotBmp, which main's harness lacks):
  hw-logs/after-cap600-stereo.png, -zoom.png. One whole EXPLODE frame -- a round
  yellow-orange fireball, upright, its colour-key edge clean, no bands of a
  neighbouring frame and no squash -- the SAME frame in both eyes at the stereo
  offset, a second explosion half behind the wall corner. Before the change that
  route drew no explosion at all (the strip was refused).
- **Level 3 A/B (FIRE's levels; HD set from romfs:/hd, tier 256, BLAST=20,
  PROFILE, both FRESH):** linear free min 7270 -> 6684 KiB (-586), main min
  13203 -> 13189 KiB, steady 33.45 -> 33.72 ms, p95 35.0 -> 36.3 ms, 3-vblank
  frames 11 -> 25, 0 evictions, 0 main-thread pack reads, 0 failures, 10766 strip
  draws. FIRE's 192 KiB is resident only once something draws or warms it (the
  route did not show a FIRE object); EXPLODE + SL_BIG account for the 544.
- **Found in that run and fixed here:** byname now names EXPLODE, and the HD
  pack holds a squeezed LEVEL3 EXPLODE (256x6656 -> 256x512), so the level's
  pinned HD set took one more copy (178 vs 177, +43648 bytes at tier 256) that no
  draw can use -- an animated texture never draws an HD copy. loadOrigByName
  (packs_3ds.cpp) no longer pairs a strip over 1024 with an HD file. +7/-2 lines.
- **Evidence:** tests/scripts make test, tests/formats 200624 / 0, tools/check.sh
  ALL GATES PASSED (smdh SKIP), player .3dsx 0 warnings. The fix itself is not
  yet re-measured on the console (the L3 set count should read 177 again).
- **Commit:** this one.
- **Addendum, second readback (frame 1213, FRESH):** hw-logs/after-cap1213-stereo.png
  -- a farther, smaller explosion, again one whole upright frame with a clean edge,
  identical frame in both eyes. No SL_BIG wound and no FIRE were in either picture
  (not seen on hardware). The throwaway branches are deleted again; their patches,
  the capture wiring included, are in hw-logs/throwaway-patches.

## 2026-11-26 -- adjacent halos with the same tint are one draw per eye (branch perf/3ds-halo-batch): KEPT

- **Owner's direction:** the outside review's ticket H halo batch
  (`.git/mdk-review/mdk_3ds_stereo_performance_spec.md`), kept only if it saves about
  0.3 ms of the Old 3DS frame in a real heavy-explosion scene; count first, drop it if
  runs are rare.
- **What:** `drawGlowBillboards` (06_glow_billboards.inc) draws each maximal run of
  adjacent halos whose three colour floats are bit-equal (`memcmp`) as ONE
  `C3D_DrawArrays(first * 6, run * 6)`, `GPU_GEOMETRY_PRIM` under the pass-through
  program and `GPU_TRIANGLES` otherwise, as before. Same tint uniform (equal colour
  bits times the same strength are the same bits), same vertex buffer, same triangles in
  the same order, same program/blend/depth/texture state: the same pixels by
  construction. `billboardsDrawn` still counts logical quads. +12 -4 lines, no new state.
- **Counted first (host):** `tick1 dump effects` (the L8 debris storm, six cameras, 400
  steps), the backend's first 64 halos per frame: 52,460 quads in 2,114 runs (24.8 per
  run); the 64-quad peak is ONE run. A sprite's halo colour is per texture entry
  (EffectsView::queueSprite), so an explosion's sprites share it and are queued together.
- **Measured (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, cap 30, HD on
  from RomFS):** in-run A/B on throwaway/halo-shadow-hw (frames alternate batched /
  one-each in pairs; the halo loop timed with svcGetSystemTick, both eyes).
  Heavy-explosion route (repeatable, FIXED=1 so the run is deterministic: identical
  counts in three runs): `make -C mdk_3ds AUTOQUIT=90 PROFILE=1 LEVEL=7 HDROMFS=1 FIXED=1
  AT=100,2320,-60,90 ARENA=DANT_5 RIDE=XE TOGGLES='enableHdTextures=1;texture16=1;
  kurtCompressed=1;cap30Fps=1;enableHaze=1;enableFiltering=1;enableMipmaps=1;
  enableSkyShadows=1' WALK='forward@820-2600;turnright@1200-1260;turnleft@1800-1860;
  fire@800-802;fire@860-862;...;fire@2480-2482'` (the bomber, a bomb every 60 frames; 29
  fire segments; the harness needs the AT/ARENA/RIDE wiring of the throwaway branch).
  Halos per frame: 14.4 quads both eyes in 2.2 runs (85% of draws removed), peak 41
  quads/eye in 2 runs. Halo CPU per frame, one-each -> batched (two runs):

  | halos/eye | frames | one-each | batched | saved |
  |---|---|---|---|---|
  | 24-47 (mean 35) | 15+15 | 0.839 / 0.802 ms | 0.107 / 0.114 ms | **0.69-0.73 ms** |
  | 8-23 (mean 12) | 27+27 | 0.309 / 0.302 ms | 0.073 / 0.073 ms | 0.23 ms |
  | 1-7 (mean 3) | 134+135 | 0.108 / 0.110 ms | 0.064 / 0.066 ms | 0.04 ms |
  | all halo frames | 176+177 | 0.201 / 0.198 ms | 0.069 / 0.071 ms | 0.13 ms |

  About 10.5 us of CPU per draw saved. GPU time (C3D_GetDrawingTime) on halo frames
  without a shadow recast: 13.79 -> 13.68 ms and 13.80 -> 13.67 ms (n164 / n88, within
  noise). Frame period unchanged: the Old 3DS holds the 30 fps cap here (98-99% of
  frames 2 vblanks), so the saving is CPU headroom in explosion frames, not a faster
  frame. Logs: `.git/worktrees/halo-shadow-hw/hw-logs/2026-11-26-bomber{-1,3-1,3-2}*`.
- **Verdict:** kept -- 0.7 ms in the heavy-explosion frames for 12 lines and no state.
- **Not verified:** a pixel comparison on the console or in Mandarine (the machine's
  emulator slot was held by other projects' instances; the harness here has no capture
  readback wired). Identity rests on the construction above. Not measured on a New 3DS.
- **Evidence:** tests/scripts `make test` passes, tests/formats 200624 checks 0 failures,
  tools/check.sh ALL GATES PASSED (gates_frames PASS on the Linux build, gates_smdh SKIP:
  no .cia); player .3dsx (devkitARM 15.2.0) 0 compiler warnings.

## 2026-11-26 -- SHADOW REFRESH AUTO is about 15 Hz at any frame rate (branch perf/3ds-shadow-cadence): KEPT

- **Owner's direction (verbatim "lets do C as well"):** with SHADOW REFRESH on AUTO,
  redraw the sun map every 4th presentation at 60 fps and every 2nd at 30 (about 15 Hz
  both), knowing moving shadows update half as often at 60. Manual 1-4 and the
  immediate recasts unchanged.
- **"Running at 60", defined by elapsed time, not by a mode:** AUTO recasts once two
  presentations AND 3.5 vblanks (`kShadowAutoTicks` = 15,684,000 ticks of the 268 MHz
  system tick, 58.5 ms) have passed since the last cast (`pica::shadowRefreshDue`). At 60
  that is every 4th presentation (3 presentations = 50 ms < 58.5 <= 66.8), at 30 every
  2nd (66.8 ms), slower than 30 still every 2nd (the old AUTO). Why time: the cap30Fps
  setting says what the frame rate is allowed to be, not what it is (a New 3DS with FAST
  3DS off, or a busy scene, runs uncapped at 30-45); a measured-rate mode would need
  hysteresis for a rate wandering across the boundary. The time rule needs neither: a
  wandering rate gets about 15 Hz, never fewer than one cast per 4 presentations nor more
  than one per 2, and 3.5 vblanks leaves ~8 ms of clock jitter either side.
- **What:** `pica::shadowRefreshDue(setting, framesSince, ticksSince)` (pica_matrix.{h,cpp},
  host-compiled), called by `prepareShadows` in place of `frame - castFrame >= every`; one
  new field, `shadowCastTick`. The moved/sunTurned/rigChanged/fresh/native recasts are
  untouched. +31 -8 lines of game code (about 10 of them code, the rest comments), +57
  lines of test.
- **Host test (tests/scripts pica_matrix_tests, in vm_tests):** 120 simulated
  presentations: at 60 fps every 4th (30 casts, also with the clock read 2 ms early/late),
  at 30 and at 20 every 2nd, a rate wandering 1/2 vblanks gives 40 casts never more than 3
  apart, 60 with a 6-vblank hitch never more than 4 apart, manual 1-4 every N at 60 and 30,
  and the 3/4-vblank edges. Non-vacuity: with the old rule (`framesSince >= 2`) five checks
  fail (the 60-fps, wobble, hitch and edge cases).
- **What it is worth (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, cap 30, HD
  on from RomFS):** the Old 3DS holds 30, where AUTO does exactly what it did, so the
  60-fps branch cannot be exercised there; the cost of a cast was measured instead, on
  throwaway/halo-shadow-hw: each frame's GPU time (C3D_GetDrawingTime) charged to that
  frame's cast/reuse class, prepareShadows+castShadows timed, and the cadence forced to
  every 2nd / every 4th in alternating 256-frame blocks.

  | scene | casters/frame | GPU, cast frame vs reuse frame | CPU prepare+cast, cast vs reuse | forced every-2 vs every-4 blocks, GPU mean |
  |---|---|---|---|---|
  | L8 start (sunlit, live 100%), `LEVEL=8 FIXED=1 WALK='turnright@300-420;turnleft@1200-1320;forward@1800-1900'` | 3.9 | 15.68 / 15.57 vs 14.82 / 14.80 ms: **+0.8 ms** | 0.41 vs 0.02 ms: **+0.39 ms** | 15.22 vs 15.00 ms (**-0.21 ms**) |
  | L7 DANT_5 (bomber route of the halo entry), three runs | 3.1-3.3 | 14.0-14.2 vs 13.4-13.5 ms: +0.6-0.7 ms | 0.34-0.36 vs 0.02 ms | within the scene's own variation (+0.07 / -0.14 ms) |

  So at 60 fps AUTO's change (every 2nd -> every 4th) removes one cast per 4 presentations:
  about **0.2 ms GPU + 0.1 ms CPU per presented frame on average** at Old-3DS speeds in these
  scenes, more with more casters. It does NOT make a cast frame cheaper: a frame that
  misses 16.7 ms only because it casts now misses half as often, not never.
  Logs: `.git/worktrees/halo-shadow-hw/hw-logs/2026-11-26-{l8-1,bomber2-1,bomber3-*}*`.
- **What only the owner's New 3DS can show:** that AUTO takes the 60-fps branch in play
  (cap off, FAST 3DS on), the saving at 60 in a GPU-bound stereo frame, and whether
  moving casters (enemies, Kurt, doors) updating at 15 Hz instead of 30 are acceptable to
  the eye. The New 3DS's GPU runs at the Old's clock, so the per-cast GPU cost above
  should carry over; its CPU cost is about a third.
- **The real AUTO path on the console (2026-11-26 05:4x, after the appliance came back):**
  schedule unforced, cap off (`cap30Fps=0`), L8 start route above, same throwaway
  instrumentation (`HWAB_SHADOW=0`, 9ffe711d). The Old 3DS ran mixed: 1,332 one-vblank and
  1,709 two-vblank frames of 3,071 (mean 29.0 ms). AUTO cast 1,040 times (one per 2.95
  presentations; 11.7 casts a second, immediate recasts included), where the old AUTO's
  every-2nd rule would have cast ~1,535. A cast frame cost +0.84 ms GPU (15.67 vs 14.83 ms)
  and +0.40 ms CPU (0.415 vs 0.018 ms), so here AUTO saved about 0.14 ms GPU + 0.06 ms
  CPU per presented frame. Note the rate: with frames of 1 and 2 vblanks mixed, a cast
  waits for 4-6 vblanks (8.6-15 Hz), so a wandering rate lands BELOW 15 Hz, not at it;
  pure 60 is 15 Hz, pure 30 is 15 Hz. Log: `.git/worktrees/halo-shadow-hw/hw-logs/
  2026-11-26-l8auto-3*` (FRESH, push verified, 247,980,288 bytes).
- **Evidence:** tests/scripts `make test` passes (PicaMatrix PASS), tests/formats 200624
  checks 0 failures, tools/check.sh ALL GATES PASSED (gates_frames PASS on the Linux build,
  gates_smdh SKIP: no .cia); player .3dsx (devkitARM 15.2.0) 0 compiler warnings.
- **Commit:** this one.

## 2026-11-26 -- the sky as de-dithered ETC1 with HD on (branch perf/3ds-sky-etc1)

### The sky's slices from build-time ETC1 copies, the 8-bit dither removed
- **What:**
  - `arena_tex_export` (host) also writes each level's sky: the wrap through the
    DTI palette (index 0 remapped as the dome remaps it) and every slice exactly
    as `buildSkyDome` cuts it (the same code, linked into the tool).
  - `arena_etc1_convert.py convert_skies`: the WHOLE wrap is de-dithered (a
    gaussian, sigma 1.0 texel, wrapped across the 360-degree seam, clamped at the
    top and bottom rows), each slice cut by the dome's rule (checked equal to the
    exported slice before the blur), padded to 1024x512 by repeating its last row
    and column, and encoded `tex3ds -f etc1 -q high -z none` with no mip chain
    (the sky is drawn Original-shaded, level 0 only). Output
    `build-arena-etc1/sky/level<L>_<k>.t3x` + `sky/manifest.txt` (incremental);
    `stage_romfs.sh` links them as `romfs:/orig/sky/`.
  - `buildSky3ds(..., level, hd, ...)`: with the HD toggle on a slice is
    `mdk_render_create_compressed_texture` of its .t3x (read whole at level load)
    and its indices are never expanded; with HD off, or no file, the 16-bit
    expansion exactly as before. The pause menu's HD toggle remakes the sky
    (`releaseSky3ds` + `buildSky3ds`), so the two are never both resident.
- **Why:** the owner saw the 8-bit palette dither in the sky with HD on ("the
  sky isnt part of the HD recompression to ETC1 ... We definitely need to fix
  that"). The sky is not in the HD pack (`TextureExport.cs`: "Not exported: the
  sky"), so the fix is the original art de-dithered, not an HD source. Merely
  re-encoding the dithered art keeps the dither and smears it into 4x4 blocks
  (measured: ETC1 of the raw art rmse 5.6 against the art, of the de-dithered
  art 2.1 against its source).
- **Memory:** levels 3, 4, 7, 8 have two slices (1024 + 780 stored columns),
  levels 5, 6 one (902): 2 MiB / 1 MiB of 16-bit store become 512 KiB / 256 KiB
  of ETC1 (1.5 MiB / 0.75 MiB of linear saved). The main heap keeps the .t3x
  bytes (256 KiB a slice) instead of the index source (360 KiB a full slice).
  RomFS +2.5 MiB.
- **Evidence (host):** every level's sky compared at screen scale (~1:1; the
  3DS shows ~0.75 px per sky texel) and 3x, current 16-bit look vs the built
  .t3x decoded: `.git/worktrees/sky-etc1/hw-logs/sky-compare/level<L>_compare.png`,
  seam close-ups `level<L>_seams.png`, full panoramas `level<L>_{original,now565,etc1}.png`,
  numbers `report.txt`. The dither is gone on all six; no new banding; the step
  across the slice boundary and the 360-degree wrap is the image's typical
  column step (e.g. level 3: 1.21 / 1.38 vs 1.13); the edge rows meeting the
  flat caps keep their colour (mean within 2 levels). CPU readers of the sky
  (`level_light.cpp`, `sky_modes.h`) read the DTI, untouched. Linux untouched.
  3DS build 0 compiler warnings; tests/scripts `make test` rc 0; tests/formats
  200624 checks, 0 failures; tools/check.sh ALL GATES PASSED (gates_smdh SKIP).
- **Not verified here:** Mandarine (another project's instances were running);
  hardware: see the follow-up entry.
- **Commit:** this one.

### The ETC1 sky on the Old 3DS appliance (hardware follow-up)
- **What:** level-3 runs on `old3ds-lan167` (CFGU model 0, 268 MHz, L2 off,
  stereo on), this branch vs its base 72cfb30b, each with the harness
  cherry-picked (565b08b3) on a throwaway branch (`throwaway/sky-etc1-hw`; the
  base as a detached worktree), `AUTOQUIT=90 LEVEL=3`, HD toggle on (default),
  pushed by `hw_cycle.sh` (FRESH both). The harness on this base has no
  framebuffer capture (`CAPTURE` is wired in the render files it leaves out), so
  the pictures are ATM screenshots taken ~45 s into each run.
- **Evidence:** `.git/worktrees/sky-etc1/hw-logs/`:
  - `hw_l3_base_vs_new.png`: the same level-3 start view, base vs new, with a 3x
    sky zoom: the base's sky shows the dither speckle, the new one is smooth, same
    colours and cloud shapes; no seam in view.
  - `hw-new-l3.session.log`: `sky: ... 2 ETC1 slices (hd=1)`; linear consumed
    between `mem[level-data]` and `mem[arena-view]` 712,832 B against the base's
    188,544 B: the two ETC1 slices are 524,288 B, made at load. The base's two
    16-bit slices are made at their first draw (after `mem[loop]`, so no probe
    sees them): 2,097,152 B by the store's arithmetic. Frame 30's resident
    texture bytes: 8,882,048 (new) vs 10,652,096 (base). This harness build
    logs no in-play linear-free figure (the profile's linear-free minimum reads
    0: its first-use counters are not on this base), so the 1.5 MiB saving is
    the arithmetic, consistent with these readings, not a measured minimum.
  - `hw-{new,base}-prof.cycle.txt` (`PROFILE=1`, OG): steady mean 25.10 ms vs
    25.42 ms, p95 27.8 both; frame 1 484 ms vs 1075 ms (the base's first frame
    includes the two sky expansions among other first-use work, not isolated).
- **Not tested on hardware:** toggling HD in the pause menu (the remake path;
  the harness's HDFLIP does not go through the menu), levels other than 3.
- **Commit:** this one (ledger only).

## 2026-11-26 -- the README and the build, for an end user with their own MDK (branch build/docs)

- **What:**
  - `README.md` rewritten for the C++ port (it still described the C# port): what the port is,
    the prerequisites in one place, the 3DS and Linux build steps, installing, the default
    controls, the music, today's HD pack steps (marked as pending the C++ texture tool, which
    is being written on `build/hd-pack-native`; `build_hd_pack.sh` was not touched), tests,
    layout. Upstream credit (nautilusbits/mdk-sdl, mdk-godot), contributors and licence kept.
    The Legal section now says that `mdk_3ds/music/` is the exception to "no game data here".
  - `tools/check_prereqs.sh 3ds|linux`: one line per missing item, exit 1. `make -C mdk_3ds`
    runs it (order-only `prereqs`) before compiling, so a missing package or missing game data
    fails in the first second, not after the compile.
  - `stage_romfs.sh`: no game data, a failed Kurt conversion or a failed arena conversion now
    stop the build (before: a warning and a degraded `.3dsx`). `MDK_ARENA_ETC1=0` /
    `MDK_KURT_ETC1=0` still skip a conversion on purpose. Without `mdk_3ds/music` the music is
    converted from the user's own data (`music_dsp_convert.py <data> <data> build-music/`,
    host compiler via `HOST_CC`, since the 3DS Makefile exports `CC=arm-none-eabi-gcc`).
  - `MDK` was committed as a symlink to `/mnt/nas/Development/mdk-sdl/MDK` (0fec7245): untracked
    (the owner's data folder untouched); `.gitignore` `/MDK/` -> `/MDK`, which also matches a
    symlink.
  - `mdk_linux/third_party/{vulkan,volk}` were also committed as absolute symlinks into the
    owner's checkout, so a fresh clone could not configure: the pinned copies (VK_HEADER_VERSION
    360, volk 360, with their licences; 2 MB) are now committed, as the third_party README
    always said. The stale `.gitignore` lines (a `fetch_third_party.sh` that does not exist) went.
- **Why:** owner, 2026-11-26: "update the documentation and build process, update the readme
  accordingly"; the goal was a fresh clone that builds end to end from the README.
- **Evidence (fresh clone of this branch into the scratchpad, /tmp, a different filesystem from
  the data, so the RomFS is copied, not hard-linked; data given only as `MDK_DATA_DIR`):**
  - Without data: `make -C mdk_3ds` stops at `prereqs` with `MISSING: game data: no <clone>/MDK`.
  - `make -C mdk_3ds -j16`: 887 s wall at nice 19 on a machine at load average 20-140 (other
    agents), 0 compiler warnings; `mdk.3dsx` 234,688,932 B; 1,030 arena images + 10 sky slices,
    455 Kurt frames, 0 failed; 50 music tracks.
  - `cmake -S mdk_linux -B build-linux && cmake --build build-linux -j16`: 2.3 s + 81.7 s,
    0 warnings. `build-linux/mdk` on `DISPLAY=:99` (Xvfb, lavapipe) reached the main menu and
    ran 660 frames until the 25 s timeout.
  - Music absent (`mdk_3ds/music` moved aside): rebuild 46.5 s, 47 tracks (23 MB), `.3dsx`
    188,206,836 B. Every generated track is byte-identical to a standalone run; the 11 tracks
    the committed set took from the original data are byte-identical to the committed files;
    the other 36 differ (the committed ones are the fan soundtrack), and the soundtrack's 3
    extra names (level 3 AMB_DRIP, H9WATER; level 7 TRACK12) are absent.
  - Failure paths: `TEX3DS=/nonexistent` with an empty work dir stops at Kurt (and with
    `MDK_KURT_ETC1=0`, at the arenas) with `stage_romfs: ERROR: ...` and make exit 2; both
    opt-outs together stage 117 files and exit 0; a missing host C compiler with no
    `mdk_3ds/music` stops at `prereqs`.
  - In the fresh clone: `make -C tests/formats` 200,624 checks, 0 failures;
    `make -C tests/scripts test` exit 0, 996 PASS, 0 FAIL, 4 SKIP (the frame gate's oracle
    arms: no oracle frames in /tmp/mdk-frame-reference), 2,913 s under load.
    In the worktree: `tools/check.sh` ALL GATES PASSED (smdh and frames SKIP: no .cia, no
    Linux binary there).
- **Not verified:** the `.3dsx` was not run (no console and no emulator in this task), neither
  with the committed music nor with the generated music; the `.cia` path; the HD pack steps
  (documented from the script, not run); `dkp-pacman -S 3ds-dev 3ds-zlib` on a clean machine
  (the package list is from `pacman -Q` here); SDL3 from a distribution package.
- **What it would take to drop the committed music** (owner's decision; nothing deleted, no
  history rewritten): the build already generates the original-data set when the folder is
  absent, so it is `git rm -r mdk_3ds/music` plus the README sentence. The cost to players: the
  fan soundtrack (36 replaced tracks, 3 extra) is gone unless they supply it themselves --
  `music_dsp_convert.py <soundtrack> <data> <out>` already takes it as its first argument, and a
  `MDK_SOUNDTRACK_DIR` hook in `stage_romfs.sh` would be one line. ffmpeg with libsoxr becomes a
  build prerequisite. The files stay in the public fork's history either way; removing them
  from history is a separate, destructive decision.
- **Commit:** this branch.

## 2026-11-26 -- the HD texture pack without .NET (branch build/hd-pack-native)

### build_hd_pack.sh: a C++ export and a Python mod step replace the C# `--upscale-textures`
- **What:**
  - `mdk_3ds/tools/hd_export/hd_tex_export.cpp` (+ Makefile, host build like
    arena_etc1/ and kurt_etc1/): reads every texture and 2D image the HD mod
    replaces out of the game data through mdk_core's loaders, in the C#
    generator's order (TextureExport.Collect, Kurt, CanvasExport.Level, Menus;
    fonts skipped), keyed by `hdKeyOf`; writes `index.tsv` and one `<key>.rgba`.
  - `mdk_3ds/tools/build_hd_mod.py`: everything after the export, as
    HdGenerator/UpscaleImages do it: the pinned Real-ESRGAN v0.2.5.0 release
    downloaded once into its own empty folder, SHA-256 checked, unpacked into
    another empty folder (only the upscaler binary is run); manifest (format=1,
    the C#'s layout, so a C#-made mod is picked up as it is), mod.txt, per-level
    prune, incremental skip, first-level-wins for shared keys; bleed (4-neighbour
    rings) + 8-texel wrap; `-n realesrgan-x4plus -s 4`; margin crop, 2x2 box,
    hard/soft bilinear alpha; RGB or RGBA PNG.
  - `build_hd_pack.sh` runs export -> mod -> `hd_pack_convert.py`; header, the
    converter's header and `docs/HD_TEXTURES_3DS_SPEC.md` say what it needs now:
    host C++ compiler + zlib, Python 3 with numpy and Pillow, a Vulkan GPU,
    network once, tex3ds. No .NET. `src/` is unchanged (still the reference).
  - **mdk_core fix:** `Texture::parseAnimated`'s delta form (only M_COMM, levels
    4 and 7) applied change k to frame k in place; the C# builds frame k+1 from
    frame k. C++ frame 0 was altered and frames 1-5 mostly empty. Fixed; new
    synthetic test `AnimatedTextureDeltasBuildEachNextFrame` (19 failures on the
    old code, 0 on the fix).
- **Why:** owner: "that old C# program should probably be in C++ if that is
  possible"; then the owner's design: C++ only for reading the game data, Python
  for the rest, no new requirements. Parity with the C# was the requirement.
- **Evidence** (scratchpad; .NET 10.0.404 SDK fetched there only to run the
  reference, sha512 checked):
  - With a deterministic stand-in upscaler (nearest 4x + a position pattern, so
    the box filter's rounding is exercised) in both the C# and the native run,
    levels 3-8: all 1417 pre-upscale frames pixel-identical; all 1382 mod images
    identical in pixels and colour mode; manifest.txt and mod.txt byte-identical;
    per-level size lines identical. Before the delta fix, M_COMM's 12 frames were
    the only difference (other keys).
  - Incremental: two deleted images re-made, a stale level-3 entry pruned with
    its file, a no-change run makes 0 -- identical trees/manifests on both sides.
  - Real run, `build_hd_pack.sh` end to end on the idle RX 6600 (0% busy before):
    download + SHA-256 + unpack, 1417 frames upscaled in 492 s, 33 min in all
    under a loaded host; the 3DS pack's 1382 `.t3x` are **byte-identical** to the
    existing `build-hd-pack/` (made by the C# path 2026-11-17/18): same set,
    names, formats, sizes. The manifest's `src_sha256_16` (a hash of the mod
    PNG's bytes) differs on every line: Pillow's zlib stream is not .NET's (the
    pixels are the same), so converting a new mod into an old C#-made pack
    re-encodes everything once, to the same bytes.
  - `make -C tests/formats` 0 failures; `make -C tests/scripts test` pass (Linux
    built first); `tools/check.sh` all gates pass (smdh skipped, no .cia).
- **Upscaler non-determinism:** the stand-in upscaler isolates our pre/post
  processing from the GPU (bit-exact). On this GPU and driver Real-ESRGAN was
  also repeatable: the 2026-11-18 C# pack and today's native pack are identical.
  Another GPU or driver may give different upscaler pixels; that is not ours.
- **Not done / differs:** the C#'s `--hd-model=anime` / `--hd-scale=4` and the
  settings.cfg upscaler source are not carried (the build only used the
  defaults; MDK_REALESRGAN_URL/SHA256 replace the source); the old
  `textures-hd/` migration does not apply (no user folder). The 3DS shows the
  delta fix only after its orig ETC1 set (romfs orig/, arena_etc1_convert.py) is
  rebuilt: that set still holds M_COMM from the old decode under the old key,
  and its by-name index serves it. Not run on a console or in Mandarine.
- **Commit:** this one.

## 2026-11-26 -- second README pass: the native HD generator (branch build/docs)

- **What:** merged `build/hd-pack-native` (bd9e3f66: no .NET; `hd_export/hd_tex_export` +
  `build_hd_mod.py`; the `Texture::parseAnimated` delta fix) into `build/docs`, this ledger
  unioned. README's HD section rewritten for that flow (no .NET anywhere in the README, the
  "being replaced" note gone); `tools/check_prereqs.sh hd` (Python modules, host C++ and zlib,
  tex3ds, `libvulkan.so.1`; 8 lines) and the README names it.
- **Why:** owner's plan: "we will update it again once the C++ texture conversion tool is
  finished".
- **Evidence:**
  - Stale arena cache after the decode fix: the first fresh clone's `build-arena-etc1/` (made
    before the fix) was brought to this branch and rebuilt incrementally (`make -C mdk_3ds`,
    32.8 s): `1030 images, 2 encoded now, 1028 kept`. The two re-encoded files are M_COMM's two
    palette views; their keys moved (`75e6a954...`, `b1861aaf...` -> `33b2ce90...`,
    `2abcfc49...`), `byname.txt` points at the new files and the old `.t3x` were deleted. No
    fix needed: the key is the hash of the decoded indices, and the exporter is rebuilt from
    `texture.cpp` by its dependency files, so a fixed decode makes a new key.
  - The pinned Real-ESRGAN URL downloads (46,931,474 B) with the pinned SHA-256.
  - HD steps from a second fresh clone, README order: `tools/check_prereqs.sh hd` passed;
    `build_hd_pack.sh --levels 3` exit 0 in 399 s at nice 19 under load: export 561 level-3
    textures + 27 menu images, mod 578 textures, pack 578 (400 ETC1A4, 178 ETC1, 0 failed),
    `build-hd-pack/manifest.txt` present. **The upscaler was a stand-in** (nearest 4x, same CLI,
    via `MDK_REALESRGAN_URL=file://...` and its SHA-256), because two other projects' emulators
    were using the GPU; the real Real-ESRGAN run and the pack on a console are not verified
    here. The owner's `build-hd-pack/` was not touched.
  - Clean 3DS build of the merged branch in the second fresh clone: `make -C mdk_3ds -j16`
    exit 0, 725 s at nice 19 under load, 0 compiler warnings (only make's pre-existing
    "jobserver unavailable" notice from the exporter sub-make), 1030 arena images, 455 Kurt
    frames, 50 music tracks.
  - After the merge (first clone): `make -C tests/formats` 200,650 checks, 0 failures; Linux
    rebuild 0 warnings; `make -C tests/scripts test` exit 0, 996 PASS, 0 FAIL, 4 SKIP (the
    frame gate's oracle arms); worktree `tools/check.sh` ALL GATES PASSED.
- **Commit:** this branch.

## 2026-11-26 -- HD through the bubble: the HD window, an uncompressed pack, 30 MiB linear (branch perf/3ds-hd-bubble)

- **What:**
  - The level-wide pinned HD set (`pinHdSet3ds`, `holdHdSet3ds`, `mdk_render_pin_hd_set`) is
    replaced by **the HD window** (`mdk_3ds/src/hd_window_3ds.{h,cpp}`): Kurt's arena, its doorway
    neighbours and the arenas its trigger boxes and scripts name (opcodes 100/112/173/223, DTI
    records 1/3); the drawn arenas are always in it and their files are asked for first. At
    level load every arena's files (its name-index rows) are sized at 512/256/128 and every
    window is checked against the free linear heap less the 7 MiB play reserve; an arena whose
    window does not fit steps down, never the level (`buildHdWindow3ds`). In play the frontend
    re-asks the window when Kurt's arena or the drawn list changes (`mdk_render_set_hd_window`,
    the queue rebuilt in the window's order) and, if a drawn arena's files are still to come,
    the frame waits for them (`holdHdWindow3ds`, the clock rebased) -- logged, counted, and
    expected to be rare. `drawsHdOnly` no longer falls back to the original for a copy outside
    the set. A `hd: level end` line counts waits, their milliseconds, and draws of an HD-only
    texture without its copy (`hdDrawnMissing`, must be 0).
  - **The HD pack ships uncompressed**: `hd_pack_convert.py` encodes with `tex3ds -z none`, and
    `--from-pack` rewrites an older pack without its mod (LZ10/LZ11/Huffman/RLE unpacked in
    Python; `--check-unpack` proves it byte for byte against tex3ds' own `-z none` for every
    compression). README, `build_hd_pack.sh` and the HD spec say so.
  - **Linear heap 28 -> 30 MiB** (`heap_split_policy.h`, its tests).
  - The per-texture cache clean on import (fix/3ds-mip-chain 68e52d7e's two hunks) is part of
    the import path; `kHdImportsPerFrame` 4 -> 2 from the import's measured cost.
  - docs/3DS_ARCHITECTURE.md 3-5: the window rule, the heap split, the uncompressed packs.
- **Why:** owner 2026-11-26, approving the design report: "streaming the HD textures through
  the bubble ... that should allow every level have 512x512 textures"; no pop-in, no doorway
  hitches, one design for both models, plain code; the window as one hop plus named arenas, the
  short-connector second hop only if a doorway is measured to wait.
- **Evidence (host and appliance bench; the hardware A/B of docs/3DS_ARCHITECTURE.md 8 follows):**
  - Appliance bench (old3ds-lan167, 268 MHz, L2 off; throwaway/hd-bubble-bench-hw 9bc4aa62, 100
    level-8 HD files, 7.09 MB LZ -> 11.78 MB raw): core 1 at 30% reads 3.5 MB/s but reads and
    unpacks only 0.77 MB/s of file (unpack 1.66 MB/s, 390 ms for one file); core 0 1.78 MB/s;
    core 1 at 80% reads slower (1.46 MB/s); 32 KiB freads halve the read rate; an import is 3.1
    ms (4.1 max) and its C3D_TexFlush 0.24 ms (0.77).
  - From the packs and the level data (worked in the design report): the window at 512 is at
    most L3 5.60, L4 4.54, L5 4.97, L6 5.47, L7 6.20, L8 8.79 MiB, against 10.92 MiB of room
    with 30 MiB linear; the thinnest doorway margin with the raw pack is L4's CMEAT_5 connector,
    +0.1 s at turbo (to be measured on the hardware).
  - The existing pack rewritten raw: 1382 textures, 0 failed, 84.2 MB (`--from-pack`, 60 s).
  - `make -C tests/scripts test` exit 0 (HdWindow, HdWindowLevels, HeapSplit PASS; the window
    tests fail 8 checks with the script scan or the tier rule broken), `make -C tests/formats`
    exit 0, `tools/check.sh` all gates pass, 3DS build 0 errors.
- **Review** (independent agent, 2026-11-26): two P3 defects fixed in 17889b9d -- a copy that
  left the window was freed while the last frame could still be on the GPU, and the in-play wait
  evicted with nothing protected (it now waits for the GX queue first); an empty window kept the
  HUD's pictures unpinned; a corridor row skipped as a name collision lost its file. Not changed:
  the fit counts each arena's own window, not the drawn arenas a teleport's frame may add (the
  2.1 MiB margin covers one), and a wait gives up after 1 s without progress (logged, counted).
- **Emulator** (Mandarine r1.2.1 md5 0d2adab6, `DISPLAY=:99`, emurun.sh, harness payloads of
  throwaway/hd-bubble-change-hw with ROUTE -- waypoint door walks, noclip, god):
  - L7: `hd: level 7 window: 19 arenas, 144 files, 1 script/trigger neighbours; largest window
    5959360 bytes, room 10383360`; loading-screen wait 84 files; DANT_1 -> CDANT_1 -> DANT_2 ->
    CDANT_2, each window's new files resident 0.4 s after it was asked for; 0 waits, 0 draws
    without their copy.
  - L8: `largest window 8400064 bytes, room 10398208`, 8 script/trigger neighbours; GUNT_1 ->
    CGUNT_1 -> GUNT_2 -> CGUNT_2 -> GUNT_3, windows resident 0.7-1.2 s after asked; 0 waits.
  - The emulator's heap and timing are not the Old 3DS's: these show the logic, not the margins.
- **Hardware:** the A/B (docs/3DS_ARCHITECTURE.md 8) is built for all six levels (base:
  c95310c9 + harness, LZ pack; change: this branch + harness, raw pack; same routes) and was
  queued, but old3ds-lan167 left the network at ~15:30 (ping and ARP dead, broadcast discovery
  empty) while another agent held the appliance lock; it needs physical power. Not measured yet.
- **Player build:** `mdk_3ds/mdk.3dsx` of 17889b9d (no harness), kept as
  `.git/worktrees/hd-bubble/player/mdk-hd-bubble-17889b9d.3dsx`; it needs the raw pack on the SD
  card (`hd_pack_convert.py --from-pack`).
- **Commit:** this one.

## 2026-11-26

### LEVEL6 (in-game level 2): the OLYM_4 cannon never fired with Kurt on it
- **What:** opcode 209 (`if_player_on_me_low`) in `mdk_core/src/scripts/script_vm.cpp`
  is now "Kurt's platform is this object and he fires". It also required his feet to be
  at or below the object's model top (`kurtPosition().z <= worldBounds(obj).max.z`). That
  test was dropped.
- **Why:** the owner's report (2026-11-26, photo in `.git/mdk-review/owner-reports/`):
  on level 2's row of cannons, Kurt stands on the middle one and fires, and nothing
  happens. The cannon should fire on each shot, and the third shot should send it through
  the window behind him.
  - The level is LEVEL6 (`kOrder = {7, 6, 3, 4, 8, 5}`). OLYM_4 spawns six XBGUN. The
    middle one at x -1732 runs script 23159: `if_player_on_me` (114) raises it. Then a loop
    on 209 fires XBG_B1 and counts shots in var 2.0. Once that count is past 2 (the third
    shot), the cannon follows path 35601. At path frame 4 it hides and shatters group 1
    (the window), shows COLYM_4 and preloads OLYM_5. When the path ends it dies and drops
    Kurt.
  - Root cause: once the cannon has risen, Kurt's feet are 0.02 above its model's top,
    so 209 was always false. On the host the script sat at 23193 for the whole run while
    Kurt stood on it in the Shot state.
  - The C++ copied the C# in `src/`, which is v1.1.1 and has the same bug. Upstream fixed
    it in `3b072d2a` "Fire LEVEL6's cannon with Kurt on it" (v1.2.1, origin/main). The
    original (0x458a59) compares his feet with his floor on the platform (0x573a1c), and
    standing on the platform already means that test passes. The fix ports upstream's
    change.
  - Every other opcode in the sequence was checked against the C# and is implemented. That
    covers the XBGUN script, XBG_B1's script, and OLYM_4's arena script (114, 68, 3, 154, 12,
    1, 66, 89, 61, 67, 64, 92, 116, 2, 33, 98, 138, 100, 102, 41, 240, 223, 16, 210, 53,
    106, 218, 17, 50, 88, 107, 158, 238, 172, 135, 71, 247, 119, 86, 161, 230, 252). The
    run to OLYM_5 also put no opcode in the VM's unimplemented bucket.
  - 209 occurs once in the whole game (all six CMIs disassembled), so no other level
    depends on it.
- **Related, not fixed here:** upstream `d14ed0b5` "Run objects newest first, per arena"
  (after v1.2.1) fixes LEVEL7 DANT_6's cannon XD6GUN, which blew up as soon as Kurt came
  near. Newly spawned XG had not yet counted themselves in var 1.0 when the cannon checked
  that count. The port still appends new objects and runs one mixed list (`objects_.push_back`
  in `script_runtime_arenas.inc`), so in-game level 1's window cannon probably has the same
  bug. This is not verified in the port. The fix changes the object order for every level,
  and many goldens pin that order, so it needs its own increment.
- **Evidence:**
  - Host: the new `tick1` case `L6_cannon` drops Kurt on the middle XBGUN and holds fire
    from step 60. It checks, in order: he stands on it, it fires (23250), it takes the path
    (23266), the window shatters (23303), it carries him in COLYM_4, and at step 700 he is
    in OLYM_5.
  - The case fails on the unfixed VM (`never reached "/r23250"`) and passes with the fix.
  - The case checks markers, not a golden, because the C# oracle cannot run here (no
    dotnet) and its v1.1.1 copy has the bug.
  - Linux build, `make -C tests/scripts test`, `make -C tests/formats` (200,624 checks, 0
    failures) and `tools/check.sh` all pass with zero warnings.
  - Hardware: see the follow-up entry.
- **Commit:** 419613a6.

### The OLYM_4 cannon on the Old 3DS appliance (hardware follow-up)
- **What:** one harness run on `old3ds-lan167` (Old 3DS, 268 MHz, L2 off, stereo per
  config), `hw_cycle.sh --once`, FRESH, push verified (`bytes_out=234691660`). The build:
  - Branch `throwaway/level2-cannons-hw`, which is 3f59a93a plus the harness cherry-pick
    3fe09fde plus the 209 fix.
  - That harness has no `AT=`/`ARENA=` wiring in `main_3ds.cpp`, so 49e3c824's two
    blocks were copied in (throwaway only).
  - Flags: `AUTOQUIT=90 LEVEL=6 FIXED=1 AT=-1732,92,-1260,90 ARENA=OLYM_4
    WALK='fire@60-200;...;fire@600-900'`.
  - `--capture` refused the payload: this harness base has no framebuffer capture. There is
    no picture.
- **Evidence:** `.git/worktrees/level2-cannons/hw-logs/`:
  - `L6-cannon.session.log`: the walk's feet and arena at frames 60, 200, 240, 300, 400
    and 600 are identical to the host dump's at the same steps
    (`host-L6-cannon-platforms-dump.txt`). In OLYM_4 he stands on the cannon at 60 and is
    still on it at 200. In COLYM_4 at 240 he is at (-1733.0, 157.5, -1249.2), and at 300
    and 400 he is still flying. At 600 he is in OLYM_5 at z -1665.0.
  - The music follows the arenas: ROCK_FS, then CORRIDOR for COLYM_4, then DUNE_M2 for
    OLYM_5. The run exits clean after 3662 frames.
  - `mdk-player-419613a6.3dsx`: the player build of the fix (no harness).
- **Not seen on hardware:** the picture of the window shattering and of the flight (no
  capture on this harness). Mounting by walking from the level's start was not run either:
  the run teleports Kurt over the cannon.
- **Commit:** this one (ledger only).

### Upstream's C# gameplay fixes (1.1.1 to 1.2.6, and its C++ 2.x), ported to our C++
- **Why:** the owner's request (2026-11-26): "lets apply all of the upstream fixes but in
  C++". Upstream is `origin` (nautilusbits/mdk-sdl, read only). Our port started from its C#
  1.1.1 (d5bb66ec). This branch, `fix/upstream-gameplay`, takes the gameplay fixes one commit
  each, in upstream's order. The upstream C# commit is the specification; upstream's own C++
  (d8724627..367cc6fc) is the second reference.
- **How the goldens move:** a golden changes only when the C# oracle at the fix's upstream
  commit prints the new bytes and our C++ prints the same bytes. The oracle is the golden's own
  probe (`tests/scripts/*_probe`) built against `git archive <commit> src` with .NET SDK
  10.0.404 (scratch). The probe at d5bb66ec reproduces the old golden byte for byte
  (checked on `L4_ledge_short`), so the setup is sound.
- **Per fix:**
  - **c81dafc1, ease the camera's push through doors.** `followCameraClear` caps the wall
    push and the solid-object shove at 40 u/s (`kMaxPushSpeed * delta`); the rest is pushed
    on the next steps. `followCameraClear` and `buildFollowCameraCleared` take the step's
    `delta`. Three goldens moved; each equals the oracle at c81dafc1: `L4_ledge_short` (the
    wall push at step 37), `L7_ride_xd2`, `L4_board_end`.
  - **3f9315c5, keep Kurt on steep slopes running downhill.** The walk's downhill glue
    follows the slope's whole drop (`downhill / n.z`, capped at 90 u/s), and a running or
    standing Kurt starts the fall animation only after 0.15 s off the floor (`_airFor`).
    Measured on LEVEL6's OLYM_8 slope with the ledge probe (`tp:1:OLYM_8:2307:2469:-1164:180,
    fwd:30-120`): falls into K_FALL while running drop from 10 to 3, the same in the oracle
    and the C++. Eleven goldens moved. Nine equal the oracle at 3f9315c5 byte for byte:
    `L3_kurt_steps`, `L7_plat_door`, `L4_board_lost`, `L4_board_end`, `L4_hazards_snow`,
    `L6_wind_tunnel`, `L6_wind_arena`, `L6_wind_fan`, `L6_wind_wall`. Two take the C++'s
    output: `L7_corridor_middle` (one line, a feet z of 4 against 5) and `L4_board_off` (5
    lines, vz -8.3972 against -8.4009). Both walk at a yaw off the axes, where the glue now
    binds and divides by n.z, so the trig LUT in `Player::facing` (accepted drift, owner
    2026-11-20) shows. Evidence: with `facing` switched to libm cosf/sinf in a scratch build,
    both equal the oracle byte for byte; the shipped LUT was put back.
  - **Oracle tooling:** `tests/scripts/kurt_probe` is new. The driver that made
    `L3_kurt_steps`/`L3_kurt_lethal` (`/tmp/kilo/oracle/Driver`) was not kept; this probe
    replays `dumpKurt`'s schedule and reproduces both goldens byte for byte at d5bb66ec.
  - **93743b33, home the fall's missiles once per tick.** `FallMissile::home` blends with
    keep = 0.8^(dt × 30) instead of 0.8 per frame. The frame's dt is the frontend's elapsed
    time (60 fps and up on Linux, 30 or less on the 3DS), so the steering now matches the
    original's per-tick rate at any frame rate. Six goldens moved, all equal to the oracle at
    93743b33 byte for byte (the 1/30 s cases too: `(1 - keep) × 250` rounds differently from
    the old folded 50): `L6_skydive_chase`, `L8_skydive_hard`, `L3_skydive_slow`,
    `L7_skydive_skip`, `L6_fallview_chase`, `L8_fallview_hard`.
  - **3005da70, fire projectiles from the posed part.** `MdkObject::partCenter` takes the
    box of the part's vertices in the current pose through `transform()`, as the part is
    drawn (the rest-pose box only when the part has no vertices). LEVEL7's boss XB1 had his
    GUN at his feet at rest, so every BIGBOLT started in the floor. Twenty-one goldens
    moved, all equal to the oracle at 3005da70 byte for byte: `L8_holes_guntam`,
    `L6_holes_xb2`, `L7_bomber_mount`, `L7_bomber_bombs`, `L7_bomber_walk`, `L7_bomber_end`,
    `L6_hazards_bomb`, and LEVEL5's tick tables `L5_t590` to `L5_t30000` and
    `L5_t10000_script`.
  - **Oracle tooling:** `tests/scripts/table_probe` is new. It rebuilds the lost driver of
    the tick tables (`golden/L*_t*.txt`, `L*_t*_script.txt`) and reproduces 15 of them at
    d5bb66ec byte for byte (5 tables and 3 scripts named in its header, plus 7 spot
    checks). `tick1 dump table|script <level> <ticks>` prints the C++ side.
  - **94bf1d0b, hang chains from a one-point leader's hook.** The chain update hangs a
    link from its leader's second reference point, or from its only one when the leader's
    model has fewer than two (LEVEL7's ship XE: its hook). One golden moved,
    `L7_plat_tank` (an XE chain in DANT_3 next to the tank), equal to the oracle at
    94bf1d0b byte for byte.
  - **a48e64c7, hang chain links by their animated points.** `MdkObject::reference_point`
    takes the point where the current animation frame has it (frame clamped to the
    track), as the C# does; the rest-pose point only without an animation. It is every
    reference point's reader (chains, attachments, wounds, shots from a point), so 46
    goldens moved, all equal to the oracle at a48e64c7 byte for byte: LEVEL5's tick tables
    and script states from t720, `L8_fire`, `L8_fire_run`, four `L8_items_*`,
    `L8_rounds_ship`, `L3_screen_hmo3`, `L8_sniper_hud_ship`, `L6_plat_gun`, `L7_ride_xd2`,
    `L4_board_end`, five `L7_bomber_*`, `L8_end_level`, and four `*_hazards_*`.
  - **a91c0870, follow the jump's arc in its frames.** `Player::animateJump`: the first 10
    frames of the jump (7 of the running jump) play one a tick, then each frame waits for
    the vertical speed to drop to its threshold (0x492030), and past the last comes the
    fall. Reaching the top in those frames sets `_pastJumpTop`, which lets held jump open
    the chute at once (it waited ~0.4 s for -16 u/s before, issue #17 upstream). A jump no
    longer falls through the state machine's speed test, only through its frames. Nine
    goldens moved, all equal to the oracle at a91c0870 byte for byte: `L3_kurt_steps`,
    `L8_items_air`, `L7_ride_lost`, `L3_wind_shaft`, `L8_wind_fan`, `L6_ledge_climb`,
    `L4_ledge_climb`, `L4_ledge_short`, `L6_ledge_letgo`.
  - **224d1144** (upstream's next gameplay commit) only moves `tests/kurt_moves_test.sh`'s
    ledge check to 2 s for this change. That script tests the C# app in `src/` (1.1.1),
    not our C++, so there is nothing to port; the C++ ledge goldens above already follow
    the chute-at-the-top arc.
  - **8a3740ac, keep Kurt's gun in his right hand strafing left.** `KurtSprite::draw`
    mirrors only the left roll (the 1996 demo's K_ROLLL); K_SIDE is no longer mirrored on
    a left strafe, as the original (damp_animate 0x4646a4, damp_sprite_draw) never does.
    No golden covers the sprite's quad; the build and both host suites pass. The 3DS and
    Linux draw Kurt through this one function, so both change together.
  - **Follow-ups from the full suite after 8a3740ac:**
    - `tests/scripts/fall_frontend_test.sh`: the Linux frontend's chased LEVEL7 fall now
      lands with health 84, not 67. That is 93743b33: the fall probe run the frontend's way
      (`7 1 1 2400 0.0166666667 chase:0-2400`) carries health 67 at 3f9315c5 and 84 at
      93743b33, and the Linux binary logs 84. The pickups and inventory are unchanged.
    - `audit_arm11_math` flagged `partCenter`'s rest-pose fallback cosf/sinf once the posed
      branch was added above it (3005da70); it carries the same R6 pin as
      `reference_point` now.
  - **The camera's clearance skips a dead Kurt (C# FollowCamera.cs:132; coordinator's
    request from the death-flow check).** `followCameraClear` returns at once while Kurt's
    state is Dead, as the C# (every version) and upstream's C++ do; before, the wall push
    and the object shove could slide his corpse through the ~4 s death beat. No golden
    moved. tick1's new `L7_dead_clearance` puts Kurt with a wall behind him in LEVEL7's
    start room: alive, the camera pushes him 5.33 away; dead, 0. With the check removed
    the dead run moves 5.33 too, so the case fails. `docs/OPEN_ITEMS.md`'s entry is
    closed.
  - **dce8d904, keep Kurt's chute shut in a wind zone.** The wind zone's air arm calls
    `Player::blow` (the pull down plus `_blown`), and `updateAir` neither opens the chute
    nor keeps it open while `_blown`; `updateVertical` clears it after the fall. No golden
    moved: none drops through a wind box in the air. Upstream's own case (COLYM_3 under
    OLYM_3's hatch) did not reach the box in the wind probe either (Kurt starts in COLYM_2
    there and the zone's arena script does not run), so this is checked by build and suites
    only.
  - **32b1e1b0, hold the slide brake's last frame.** K_BSLIDE is `Once` in
    `KurtSprite`'s state table (it looped 3 frames 10 times a second, so the sprite
    flickered while braking). Draw-side only; no golden covers the sprite pick.
  - **e96fb32e, stop Kurt on an object face he touches.** `solids::entry` counts a start
    exactly on a grown face (t = 0) as an entry on that axis, as the original (0x45f588)
    does. No golden moved. Upstream's case (LEVEL4 MEAT_7, a jump over the board through
    the closed X4DOOR) was tried in the platform probe at five jump steps; the old and new
    oracle and our C++ end in the same place in each, so the exact on-the-face contact was
    not reproduced there. Checked by build and suites only.
  - **8fceff8c, fly Gunter head first down the stream.** The Gunter tube's `other_` starts
    with yaw 0 (the tube's frame unturned, 0x435a34/0x4366f4) instead of the 90 Kurt
    uses, so he no longer lies sideways across the tube. Two goldens moved, both equal to
    the stream probe at 8fceff8c byte for byte: `stream_L8_planet`, `stream_L8_death`.
    (The probe links the stream sources by `../../../src`; the oracle script places it
    under `tests/scripts/` for that, and it reproduces `stream_L8_planet` at d5bb66ec.)
  - **47395c03, limit the mouse look to -30..60 degrees.** `FollowCamera` clamps the look
    offset so the look and the automatic pitch (arena, fall, climb, ride tilt) together
    stay within -30..60, the automatic part alone may go past (`clampLook`); before, the
    range was -60..90. The view pitch is now `automatic + look`, the C#'s order. This is
    the 3DS's look too: the circle pad/C-stick look feeds `Input::mouseY`, so on the 3DS
    the look now stops at -30/60 (a behaviour change there, as upstream intends: past 60
    Kurt's sprite lay flat behind the floor). No golden moved (none looks with the
    mouse). New vm_tests case `MouseLookStopsAtTheLookLimits`.
  - **3bb211b6, lift Kurt out of a floor he sank into** (a deliberate deviation from the
    original, upstream's issue #30). `ArenaSpace::sunk` measures how far the falling box's
    lowest corner lies under the floor plane a fall move stopped on; `Player::climbOut`
    (before `land`) moves him up onto it when that is more than 0.5 and at most 2.5 and the
    move up is free, never on a ride. LEVEL8's GUNT_7 walkway (no side wall) let Kurt walk
    2 units inside it. **It also moves LEVEL3's start:** Kurt starts 1.81 units into the
    start pad and now stands on it from the first step (feet z 190.0 -> 191.8), in the C#
    1.2.4 oracle too. That shifts every level-3 Kurt golden. Twelve goldens moved; eleven
    equal the oracle at 3bb211b6 byte for byte (`L3_kurt_steps`, `L4_ledge_climb`,
    `L3_sniper`, `cheats_L3_god`, `L3_end_level`, `L3_strike_teeth`, `L3_kurt_invuln`,
    `L3_kurt_knockdown`, `L3_kurt_flashes`, `L3_kurt_push`, `L3_kurt_camroll`), and
    `L7_corridor_middle` takes the C++'s output, 3 lines off the oracle through the trig LUT
    (a libm `Player::facing` scratch build matches the oracle byte for byte). The pinned
    frame (`gates_frames`, L3_f1) still passes.
  - **Oracle tooling:** `tests/scripts/hurt_probe` is new; it rebuilds the lost driver's
    `hurt` mode and reproduces all eight `L3_kurt_{hurt,hurtland,knock,invuln,knockdown,
    flashes,push,camroll}` goldens at d5bb66ec. `sniper_probe` also writes the wheel's
    notches to `Input.ZoomWheel` when the C# has it (upstream 1618b8c3 zooms through it
    while sniping); it still reproduces `L3_sniper`/`L7_sniper` at d5bb66ec and at 47395c03.
  - **d14ed0b5, run objects newest first, per arena.** Spawns go to the front of the
    object list (`push_front`, the original's 0x45fd4c), and the tick runs Kurt's arena's
    objects, then the active second arena's (as it is by then), each once
    (`runArenaObjects`, `MdkObject::ran_this_tick`). LEVEL7 DANT_6's cannon XD6GUN blew up
    as soon as Kurt came near because it checked its XG count before they counted
    themselves. Knock-on fixes: `touchDamage`'s snapshot of the list now indexes the old
    entries behind any it spawns; a save's restore appends its boxes (`spawnBox(...,
    atBack)`) so the list keeps the saved order, as the C#'s `Objects.AddRange`.
    **Goldens: 367 moved** (the list order is in every table): 365 equal the oracle at
    d14ed0b5 byte for byte, among them all `L*_t*` tables and scripts, the
    pose/transform/blend/layout/draw/bound/runner dumps, rounds, holes, items, bomber,
    hazards, platforms, ride, board, strike, cutscene, screen and the five saves. The five
    saves were checked against d14ed0b5 with 6eb0963b's `town_total` save field taken
    out of the C#: that field is the timer ring's (presentation, 1.2.3), not part of this
    port. Two take the C++'s output: `L8_fire` (17 lines: one debris piece bounces one
    step apart; a libm `Player::facing` scratch build equals the oracle byte for byte, so
    it is the trig LUT, now visible under the new random order) and `L8_effects_storm`
    (the C++ effects view over `L8_hazards_debris`, which equals the oracle). tick1's
    hand-written `footing`/`walk` checks and vm_tests' synthetic spawn-order cases read the
    list in its new order (the same objects and values). Also fixed in vm_tests:
    47395c03's case compared -30 + 15.000001 with == -15.
  - **Oracle tooling:** `table_probe` gained the pose, transform, blend, layout, draw,
    bound and runner modes (all 25 such goldens reproduced at d5bb66ec); `rounds_probe`
    calls `SniperRounds.Camera(i, 1f)` where the C# has upstream a73a5cd2's alpha.
  - **Full suite after d14ed0b5:** Linux build 0 warnings; `make -C tests/scripts test` 999
    PASS, 0 FAIL; `make -C tests/formats` passes; `tools/check.sh` failed only the R11
    screen, which is file-level: `animateJump`'s `while` (a91c0870) made
    `player_state.inc` "a file with a loop", so `wrapAnimationFrame`'s `%` became a
    candidate. `animateJump` moved to `player_vertical.inc` (the jump's file, no `%`);
    `tools/check.sh` then passes all gates.
  - **e1d13fdf, spawn LEVEL4's red bones and EWJ pickups.** Opcode 161 goes through
    `ScriptRuntime::spawnFlagged`: SW_EWJ and BONEFLC have no model, so they become sprite
    boxes (6x6x6 and 9x9x6) flagged 0x2008a6 instead of being dropped; anything else
    spawns as before. LEVEL4's board runs had lost 20 bones and 11 EWJ, LEVEL8 2 EWJ. Six
    goldens moved; five equal the oracle at e1d13fdf byte for byte (`L4_board_ride`,
    `L4_board_lost`, `L4_board_dead`, `L4_board_end`, `L4_hazards_snow`) and
    `L4_board_off` takes the C++'s output (the same 5 trig-LUT lines as at 3f9315c5; a libm
    `Player::facing` scratch build equals the oracle). Upstream's companion 84ad71e4
    (stretch a spawn_box sprite over its box, so a bone draws 9x6, not 9x5) is a drawing
    change and is left to the presentation work.
  - **e1fde558, stand Kurt on platforms' triangles, not boxes.** `solids::platform` takes
    the part's posed triangles under the feet (`MdkObject::floorAt`: the segment in model
    space against the part's triangles, either side, Moller-Trumbore as the C# writes it;
    damp_platform_floor 0x41d2c4 casts at them, 0x414668); a box only selects the
    candidates, and `Solid` carries its part. On LEVEL3's hover ship XGS Kurt stood level
    with the fins, 2.6 above the deck. The same commit nudges a snowboard stuck where the
    path time cannot advance towards the path ahead (`Snowboard::nudge`). Eight goldens
    moved; seven equal the oracle at e1fde558 byte for byte (`L3_plat_keeper`,
    `L7_plat_tank`, `L6_plat_gun`, `L4_board_off` -- which matches the oracle again --,
    `L4_board_lost`, `L4_board_dead`, `L4_board_end`). `L4_board_ride` takes the C++'s
    output: one line, the follow camera's z one 1/64 apart at a yaw of 159.1 (the view's
    trig LUT; the feet and every other column equal the oracle).
  - **7f0dfca8, keep a kept Kurt over his platform in the air.** `carryKurt`: a platform
    that keeps Kurt (0x800000) also carries his XY while he is in the air, at the
    platform's height and without turning him (0x46634e). A jump on LEVEL6's flying
    XBGUN left him up to ~10 units behind it. No golden moved. A jump on the XBGUN at
    rest (platform probe, `tp:1:OLYM_4:-1732:92:-1260:0,fire:60-210,jump:250-251`) is the
    same in the oracle before and after this commit and in our C++; the flying-gun case of
    upstream's unit test was not reproduced in a probe.
  - **6ccc0cf4 (upstream's C++ 2.0 only), the second snowboard run no longer ends in
    MEAT_4.** `Snowboard::nudge` moves a stuck Kurt through `Player::shove`, which collides,
    instead of writing the step into his feet: since e1fde558 the board sticks against
    MEAT_4's bank (y 9360) and the raw nudge put Kurt inside it, over no floor. Upstream
    notes the C# 1.2.6 has the same bug, so the oracle is the C# 1.2.6 (1094e273) with
    exactly this change made in `Snowboard.Nudge` (`_kurt.Shove(...)`) in scratch.
    `L4_board_end` equals that oracle byte for byte and still ends in MEAT_5's box;
    `L4_board_ride` takes the C++'s output (one camera z 1/64 apart, the view's trig LUT,
    as at e1fde558).
  - **Not ported, and why:**
    - **1618b8c3** (wheel and zoom bindings in the scope): not applicable. Our Linux
      frontend has fixed bindings (`window_sdl.cpp`; the settings' `bind.*` lines are kept
      but never applied) and the 3DS has no wheel. With the default bindings the upstream
      change only stops a scoped wheel notch from also pressing the item keys, and our
      `player_sniper.cpp` already skips the item keys on a step the wheel moved. If
      rebinding is ever wired up, port this with it.
    - **224d1144**: test-only (`tests/kurt_moves_test.sh`, which runs the C# app in `src/`).
    - **03ee9031** (pull the board over floors it sank into): a fix to upstream's
      `FloorPull` (a27ca2f4, "draw the ridden board over the floor under it"), a drawing
      feature our port does not have. Presentation; listed for that work with a27ca2f4.
    - **84ad71e4** (stretch spawn_box sprites over the box): drawing; presentation.
    - **c881c9bc** (keep the between-frames view upright looking down): part of upstream's
      in-between-frame interpolation; presentation. Our steps already clamp at 89 degrees
      and 47395c03 stops the look at 60.
    - **6eb0963b** (a save's `town_total` for the timer ring): belongs with the timer ring
      (235b1792, presentation). Our saves do not write it; the C# 1.2.3+ loads such saves.
  - **Upstream's later C++ (d8724627..367cc6fc):** reviewed commit by commit; the only
    behaviour fix is 6ccc0cf4 (ported above). 1acbcf17 is tests and parity tooling (it
    marks the second snowboard run's test should_fail, which 6ccc0cf4 then fixes);
    7750e87b speeds up PNG deflate and SHA-256 (not gameplay); the rest are the port
    itself, Android, CI, docs and naming. The merge commits between 1.1.1 and 1.2.6 carry
    no source of their own except c5d11e7c's mod-image conflict resolution (mods).
  - **Elsewhere, for the owner:** presentation (the other agent's list) -- 5f9ea5f2,
    683a53ef, 04c25852, c881c9bc, 8bc42528, ae746b5d, 7740deb1, a73a5cd2, bf9b3a53,
    75ec50e2, a27ca2f4, 03ee9031, 84ad71e4, 235b1792, f0fa4c17, 5b338e44, 6eb0963b,
    bb39a854, 70c27b14, 7e61858f, 8c6c24cd, bbd2fddb, e1eb36bb, 09f2e511. Renderer
    (D3D12/SDL GPU): c14fa040, 9fad9b1e, 674a983f, a9cc6ddf. New features, not fixes:
    47325ca3 (FPS overlay), 0f04fe59 (zip mods), 83379440 (mdk.log, console from the
    menu), 8f7dd7b2 (quick save/load), bebe9c9a/25a11c52 (version in a corner), the HD/PNG
    work (3f24f303, b30b8c40, aad0f065, 0551812a, 2e072015, 1b1c21ea), and the Android /
    touch / NativeAOT commits (7e43522b, 98ebc06d, dbe8ef93, 1a90639f, 4a0c5c28, c571901e,
    f21cb391, f989576b, 4e0015bb, 9410097c, ea4b340d, b8a84ce8, 1bf504b4, 86c6bea0,
    ee11e624, e1fd2f86, eb6454e5, e2d839ca).
  - **Deliberate differences checked:** none of the fixes depends on the console model,
    adds a thread or file I/O, or touches the 30 fps cap: the per-tick fixes use the step's
    `delta` (c81dafc1, 93743b33), which is right at any rate. 47395c03 changes the 3DS's
    stick look: it now stops at -30/60 degrees. 3bb211b6 starts LEVEL3 1.81 higher (on
    the pad instead of in it). d14ed0b5 reverses the object list (newest first), which
    also changes which object a script's "first match" finds -- the C#'s order now.
  - **The trig LUT, where it shows:** five goldens take the C++'s output instead of the
    oracle's (`L7_corridor_middle`, `L4_board_off` until e1fde558, `L8_fire`,
    `L4_board_ride`, and the C++-only `L8_effects_storm`); each was checked by a scratch
    build with libm in `Player::facing` (or is a camera-z 1/64 step in the view's LUT),
    which is the accepted drift (owner, 2026-11-20). Every other moved golden equals the
    oracle at its fix's upstream commit byte for byte.
  - **Final host run (a5e477b2):** Linux build 0 warnings; `make -C tests/scripts test` 999
    PASS, 0 FAIL; `make -C tests/formats` passes; `tools/check.sh` ALL GATES PASSED
    (gates_smdh skipped: no .cia).
  - **3DS:** player build (`make -C mdk_3ds`, no harness) of a5e477b2: 0 compiler warnings
    (make's own "jobserver unavailable" notice only); saved as
    `.git/worktrees/upstream-gameplay/hw-logs/mdk-player-a5e477b2.3dsx`. **Not run on
    hardware or in Mandarine** by this work: everything above is host-verified against
    the C# oracle; no 3DS-specific code changed.
- **Commit:** branch `fix/upstream-gameplay`, ab4bbed0..a5e477b2 and this ledger commit.

## 2026-11-26 -- upstream presentation fixes ported to C++ (branch fix/upstream-presentation)

The owner asked for "all of the upstream fixes but in C++". Upstream (`origin`, read only)
fixed the C# after 1.1.1 (d5bb66ec, which this port is made from) up to 1.2.6. Each entry
names the upstream commit it ports; the C# commit is the specification. The gameplay
fixes are another agent's.

### 5f9ea5f2 -- the sky's directions from the camera's axes (Linux)
- **What:** the Vulkan sky's clip-to-direction matrix for the centre camera is built from
  the camera's axes and projection (`skyDirections`), as upstream's `ViewCamera.SkyDirections`;
  a stereo eye keeps the inverse (`skyInverse`, `RendererVk::eyeSide`).
- **Why:** inverting rotation x projection in float put the screen triangle's corner
  directions off one plane, by an error that changed with the camera's angle, so the sky
  shook against the world while turning.
- **The 3DS:** not applicable. Its sky is a dome mesh (`render/sky_dome.cpp`, ETC1 on main)
  drawn through the world camera; there is no clip-to-direction inverse to correct.
- **Golden:** the pinned frame L3_f1 changed (the sky). The oracle was re-captured from
  upstream at 5f9ea5f2 (`tests/frames/capture_oracle.sh` gained `MDK_ORACLE_ROOT`, a C# tree
  to build the oracle from; .NET 10.0.404 in the scratchpad, display :99 in the script's
  private namespace). Measured at tolerance 0: upstream 5f9ea5f2 vs its parent 2.411% of
  pixels; this C++ vs the 5f9ea5f2 oracle 0.051% (max 247, mean 0.0444), down from the
  1.240% ceiling recorded against 1.1.1. The manifest was regenerated with
  `regenerate_reference.sh` against that oracle.
- **Evidence:** Linux build 0 warnings; `make -C tests/scripts test` all PASS except the
  frame gate before the manifest was regenerated (it was the changed frame, confirmed by
  rebuilding with the old path: CONTRACT CLEAN); after: FrameGate PASS, tick1 "All cases
  match the oracle", `tools/check.sh` ALL GATES PASSED.

### 683a53ef -- the sounds the arenas carry
- **What:** `SoundBank::forLevel` adds a fourth archive: the sounds embedded in LEVELnO.MTO's
  arenas whose names none of the three SNI archives has (the first arena's when two share a
  name), read at the level's load (only their own bytes: the directory, three small reads an
  arena, then each WAV) and played once at full volume, as upstream's `SoundBank.ArenaSounds`.
  `arenaSoundBytes()` reports what it holds.
- **Why:** 68 names across the six levels played nothing, e.g. LEVEL7's barricade soldiers'
  SING and TAUNT1 (DANT_2), LEVEL4's FLY, LEVEL5's SMASH, LEVEL8's XFORK.
- **Cost:** resident bytes per level, measured on the retail data: L3 566,552, L4 299,732,
  L5 304,238, L6 249,016, L7 185,680, L8 411,666. Decoded on first play like the other
  archives' effects. The reads are at the level's load, on the thread that already reads
  TRAVERSE.SNI and LEVELnS.SNI there; none in play. The load-time cost on the console is not
  yet measured. **Flagged for the 3DS architecture (owner rule: loading belongs to the core-1
  streaming worker):** these reads should move with the bank's other load reads when that
  worker lands.
- **Not like the original:** the original registers an arena's sounds when its stream
  completes and drops them with it (0x41983c -> 0x4310cc, at most 16). Upstream (and this)
  hold all of a level's at once.
- **Goldens:** 42 tick1 cases changed (scripts now hear these sounds; some scripts wait on a
  voice, so object counts and timings move too). The oracle was the C# 1.1.1 tree with only
  683a53ef's SoundBank.cs applied, the probes passing `levelData.Arenas` as upstream's Viewer
  does (.NET 10.0.404, scratchpad `up-tools/cases.sh`). 41 goldens are byte-identical to that
  oracle; the 42nd, L8_effects_storm, is the C++'s own record over L8_hazards_debris's storm
  (which matches the oracle) and was rewritten from the C++. Against upstream at 683a53ef
  itself, 12 differ, from upstream's other changes in between.
- **Evidence:** vm_tests' new case (level 7 plays SING and TAUNT1 at 0x7FFF, once; every level
  has the fourth archive); tick1 "All cases match the oracle"; Linux build 0 warnings.

### 04c25852 -- the fall's missile trails as the original
- **What:** each missile keeps its velocity at each trail point (`FallMissile::trailHeadings`);
  the ribbon runs between the tips of the MISSILE model's tail fins (its leftmost and rightmost
  vertices) as the missile was turned at that point, swells just behind it (x1.25) and tapers
  to nothing over 32 points; white at 215/255, the last 8 segments yellower and more opaque.
  Both ways of drawing it: the desktop's mesh (per-vertex colour) and the 3DS's lean canvas
  (one quad a segment, in its colour).
- **Why:** the trails were a flat grey band (an approximation in the C#), fixed upstream from
  the original (0x439454, 0x43911c, 0x4392a4, 0x491d64, 0x410874).
- **Cost:** per frame, one `orient` (a normalize and two crosses) per trail point drawn: at
  most 24 missiles x 32 points. Not measured on the console yet.
- **Evidence:** Linux build 0 warnings; tick1 all cases match (no golden draws the trails; the
  fall dumps hold the trail points, unchanged); a level 7 fall captured at frame 1500, desktop
  and lean: the ribbons show white with yellow tips at the missiles.

### c881c9bc -- the view upright looking straight down
- **What:** `FollowCamera::blend` (the frames between steps) clamps the pitch to the steps'
  +-89 degrees (`clampViewPitch`), as upstream's `ViewPitch`.
- **Why:** looking all the way down, a frame between steps looked exactly 90 degrees down; the
  view turned over and Kurt jumped from the middle of the screen to the top.
- **Evidence:** Linux build 0 warnings; tick1 all cases match.

### 8bc42528 -- the fall's explosions face the camera
- **What:** the EXPLODE model is pitched 90 degrees (`explosionTurn`, CreateRotationY(-pi/2))
  before its random yaw, and goes off at Kurt's position, not where the missile met his box.
- **Why:** a missile hitting Kurt showed a thin yellow sliver beside him: the model is a flat
  fireball thin along x, seen edge-on unpitched (original +0x13c; 0x411ee8 copies Kurt's
  position).
- **Goldens:** L3_skydive_slow, L6_skydive_chase, L8_skydive_hard (the explosions' positions)
  rewritten from the C++ and byte-identical to the C# 1.1.1 oracle with 683a53ef, 04c25852 and
  8bc42528 applied (fall_probe, scratchpad `up-tools`).
- **Evidence:** Linux build 0 warnings; tick1 all cases match.

### ae746b5d -- animations drawn between their frames
- **What:** `MdkObject::remember` keeps the animation and its time; `MdkObject::frames_at`
  (the C#'s FramesAt) names the two baked frames a frame between ticks draws between and the
  share of the second (a loop goes on to its first frame; another animation, a restart or a
  script-set frame snaps). `ObjectView::addObject` takes the tick's alpha and, below 1, lerps
  the two frames vertex by vertex into one scratch pose it keeps (the stream consumes it at
  once, so one scratch serves every object, where the C# keeps one per model). Both frontends
  pass the tick's alpha for every object (the driven and carried ones too, as `PoseOf`).
- **Why:** monsters, items and doors animated at 30 Hz on screens faster than the ticks.
- **Not like upstream:** the vertex lerp is the plain `a + (b - a) * t` (drawing only; .NET's
  fused form would be an `fmaf` call per coordinate on VFPv2); the C#'s `% count`s are
  bounded subtractions (R11), and a time outside two counts is drawn as it is.
- **Cost on the 3DS:** one lerp per vertex of each animated object drawn between ticks, and
  the next frame baked (once) sooner. To be measured on the appliance against the commit
  before it (see the interpolation measurement entry below).
- **Evidence:** Linux and 3DS builds 0 warnings; tick1 all cases match; tests/formats 200,650
  checks, 0 failures; `tools/check.sh` ALL GATES PASSED (the R11 screen first flagged the
  two `% count`s).

### 7740deb1 -- flying pieces and effects drawn between ticks
- **What:** each debris piece keeps its centre and turn, and each sprite effect its place,
  at the start of the tick (`Debris::update`, `Effects::update`); `EffectsView::build` takes
  the tick's alpha and draws them between that and now (culling at the drawn place). New ones,
  and wounds whose object jumped, are drawn where they are; the sprites' frames stay at the
  tick rate. Both frontends pass the tick's alpha (Linux: 1 under `--fixed-step`).
- **Why:** sparks, shattered pieces, slime drops, wounds and bubbles moved at 30 Hz on faster
  screens.
- **Not like upstream:** a piece's turn is the normalised lerp (short way round) instead of
  `Quaternion.Slerp`: the turn between two ticks is small, and the slerp's acos and sines per
  piece per frame are libm calls on the ARM11 (AGENTS.md R6). Drawing only.
- **Cost on the 3DS:** a lerp per piece and effect, and four multiply-adds and a square root
  per piece; measured with the interpolation entry below.
- **Evidence:** Linux and 3DS builds 0 warnings; tick1 all cases match (L8_effects_storm builds
  at alpha 1, unchanged); `tools/check.sh` ALL GATES PASSED.

### a73a5cd2 -- the sniper rounds and their cameras drawn between ticks (the tick half)
- **What:** each round keeps its place, camera, yaw, pitch and roll at the start of the tick
  (`SniperRounds::update`; a new round is drawn where it is); `SniperRounds::visualTransform`
  and `camera(index, alpha)` give the flying model and the round camera between that and now,
  and both frontends pass the tick's alpha (`SniperView::draw`/`hudOf` take it).
- **Why:** the rounds in flight and the views at the top of the scope moved at 30 Hz.
- **Not done, the step half (the scope's zoom, tilt and clip timer between steps):** this port
  draws Kurt and the camera at the last step -- upstream's step blending (FrameBlend's Kurt
  pose, `FollowCamera.Blend`) is not ported and neither frontend calls `FollowCamera::blend`
  (frame_blend.h) -- so blending the scope alone would draw it out of step with the view it
  is in. It belongs with that subsystem if the owner wants frames above the step rate. The
  same holds for c881c9bc, whose clamp is in `FollowCamera::blend` and has no caller yet.
- **Evidence:** Linux and 3DS builds 0 warnings; tick1 all cases match (the HUD and rounds
  goldens use alpha 1); `tools/check.sh` ALL GATES PASSED.

### 75ec50e2 -- the pause menu in the fall
- **What:** Esc (Linux) or START (3DS) in the fall opens the pause menu (`menu::PauseMenu`:
  Resume, Options, Main menu, Quit) and the fall waits under it, drawn as it stopped with the
  menu over it; Esc/B or Resume goes on. The frontends no longer pass the press as the sim's
  skip (`FallSim::Input::skip` stays, for the skydive probes' `skip:` schedules).
- **Why:** the skip was the port's testing shortcut; the original opens its abort prompt
  there (0x403cf8).
- **3DS note:** the fall shows the C# pause menu, not the owner's level START menu (its toggles
  and cheats are the level's); START or A picks the item, B resumes.
- **Evidence:** Linux and 3DS builds 0 warnings; `fall_frontend_test.sh` case 2 now opens the
  menu at 3 s and resumes at 3.5 s in the intro, with the same fall time at both and no
  "Fall ended": PASS. Not run on the console.

### a27ca2f4 (and 6eb0963b's FloorPull guard) -- the ridden board over the floor under it
- **What:** `KurtSprite::boardPull` (C# FloorPull.Of): the eye's rays to the board model's eight
  box corners; a floor they cross inside the box (or up to a unit under it) pulls the board
  towards the eye by `inFront`, the same on screen; corners on the eye's plane are skipped
  (6eb0963b). Both frontends skip the ridden board in the object loop and draw it after the
  objects with the pulled transform (Viewer.DrawBoard).
- **Why:** on LEVEL4's board runs the board sank into the slope (uphill Kurt's feet lag a step
  under the floor, banked turns sink an edge); the original draws an object after its leaf's
  floor with no depth buffer, so the board always shows whole.
- **Cost:** while on the board only: one 4x4 inverse and up to eight floor crossings a frame.
- **Evidence:** Linux and 3DS builds 0 warnings; tick1 all cases match; `tools/check.sh` ALL
  GATES PASSED. LEVEL4 CMEAT_3 ride (`--ride=XSNOWB --at=420,4285,-570 --walk=forward@60-700`,
  640x480) A/B with the pull switched off by a temporary hack: at frame 480 the board is
  hidden under the floor without the pull and whole with it (2,684 pixels differ, all on the
  board). Not run on the console.

### 235b1792, f0fa4c17, 5b338e44, 6eb0963b -- the HUD's timer ring and colours
(Written on `fix/upstream-hud` by a helper agent in its own worktree, cherry-picked here in
upstream order after a27ca2f4: 3ebc6a0b, 5e42aeca, 2e3468b7, 6a0e9aee.)
- **What:**
  - 235b1792: the mission timer ring around the health empties as the town's time runs out
    (SC_BSTAT stamped over SC_STAT's indices once per degree; `ScriptRuntime` keeps the town's
    total and `townTimeLeft()`; both frontends fill `HudState.timeLeft`).
  - f0fa4c17: the HUD's sprites take Kurt's arena's colours 64-175 (`HudView::enter`, a
    pointer compare a frame; on an arena change only the images whose indices reach 64-175
    are remade -- one 38x48 icon on the retail data), so the dog's icon is not magenta.
  - 5b338e44: a mod's SC_STAT picture (Linux enhanced look) is re-stamped with the ring.
  - 6eb0963b (its timer and HUD parts; its FloorPull guard is in a27ca2f4's entry): saves keep
    the town's total (`"town_total"`), older saves take the difficulty's, the share is clamped.
- **Not like upstream:** a clamp instead of the float wrap loop (T2); the ring's cotangent
  through the trig table (R6); no per-pixel divide in the mod restamp (R11).
- **Known gaps:** with the 3DS HD set covering SC_STAT the stamp is skipped (the HD rule), so
  the ring stays full there; the sniper and bomber overlays keep the level's palette.
- **Goldens:** the seven `L*_save_*.txt` gained the `"town_total"` key (sizes grown by its
  length, hashes over it; script-checked against the 1.1.1 goldens); tick1 also loads each
  save without the key (the older format).
- **Evidence:** on the helper's branch and again on this stack: Linux and 3DS builds 0
  warnings; tick1 all cases match; tests/formats 200,650 / 0; `tools/check.sh` ALL GATES
  PASSED. Not checked by eye; not run on the console.

### 09f2e511 -- crafted PNG and GLB files refused
- **What:** PNGs over 8192 pixels a side are refused before the row arithmetic (int32
  `width * bpp`, `(stride + 1) * height`) can overflow; a GLB accessor with a negative count,
  byteOffset or stride, or an offset past the int's end, is refused before it sizes a buffer
  or reads before the binary chunk. The chunk-length checks were already 64-bit here.
- **Found on the way, fixed here:** the GLB reader's own JSON integer read (`glb_json.inc`
  `asInt`) multiplied the sign in as a digit: "-4" read as 26. glTF has no legitimate negative
  integers, so this only mattered for crafted files, which it let through.
- **Why:** mods are downloaded files; upstream capped and bounded the decoders after crafted
  sizes crashed them.
- **Evidence:** tests/formats' new `craftedGlbAndPngAreRefused` (a negative count, a negative
  byteOffset, a 2^31-1 byteOffset, a 65536-wide PNG; the negative byteOffset was accepted
  before the `asInt` fix): 200,662 checks, 0 failures. Linux and 3DS builds 0 warnings; tick1
  all cases match; `tools/check.sh` ALL GATES PASSED.

### 03ee9031 -- the board pulled over floors it sank deeper into (not on the list; a27ca2f4's follow-up)
- **What:** `KurtSprite::boardPull` probes 18 points of the board's box (a 3 x 3 grid at its
  bottom and top) instead of its 8 corners, and a floor counts where a ray crosses it within
  the board's length of the point, instead of inside the box (the 4x4 inverse goes).
- **Why:** upstream found the board still vanished under the floor in 1.2.5 (MEAT_1 on the
  flat, out of CMEAT_3's first bend, in the tubes): it is 0.4 thick and sinks up to 2, so
  crossings inside the box missed it, and a tube's floor or a bump under its middle crossed
  none of the corner rays. It finishes a27ca2f4, so it is ported with it.
- **Cost:** while on the board, up to 18 floor crossings a frame (from 8).
- **Evidence:** the same CMEAT_3 ride, 640x480: at frame 480 the board was half hidden with
  the 8-corner pull and is whole now; Linux and 3DS builds 0 warnings; tick1 all cases match;
  `tools/check.sh` ALL GATES PASSED. Not run on the console.

### The rest of the presentation list: already present, not applicable, not done
- **bf9b3a53 (an intro splash too short for its palettes): already present.**
  `IntroSplash` already refuses an INTRO1A entry shorter than the two 768-byte palettes
  (`intro_splash.cpp`, `entry->size < kPaletteSize * 2`), as the splash that is missing.
- **8c6c24cd (fill the loading bar as the level loads):** the 3DS is `fix/3ds-load-bar`'s
  (e31d6f50, a11edd8b: the screen kept through the load, drawn at its steps and through the HD
  hold, the steps' fractions from a measured level 4 load; upstream redraws at most every
  100 ms from per-part fractions measured on a desktop). Not duplicated here. **Linux: not
  done** -- a whole `--level=3/8 --frames 1` run, Vulkan start included, takes 0.8 s wall on
  this machine, so a moving bar has nothing to show.
- **bbd2fddb (the insets in both eyes): not applicable as written.** Upstream cleared the inset
  list after the first eye. Linux clears it at the frame's start, but a stereo frame there
  draws no insets at all (a stated refusal in `renderInsets`: a pre-existing gap, not this
  bug). The 3DS's round-camera insets are `fix/3ds-bullet-cam`'s (f7e03bfb, once per eye).
- **bb39a854 (2D screens whole on non-4:3 displays; the vertical field of view widened below
  4:3) and 7e61858f (the fall's ground and haze on a near-square screen): not applicable.**
  The 3DS's top screen is 5:3 (wider than 4:3: unchanged upstream) and the Linux window is
  4:3 (1280x960; only `--true-aspect` captures change it). The safe-area half is Android's.
- **e1eb36bb (the camera's arena over the other one): not done, for the owner.** Upstream
  splits the depth range into two bands (the camera's arena, its objects and effects, Kurt and
  the board in front; the other drawn arena behind), set per draw as the viewport's depth
  range, and maps the enhanced look's screen passes' depth back. Here that means a band on
  every queued draw in both backends, the 3DS queue not folding draws across bands, its depth
  map (or MVP) per band, the Linux enhanced passes (occlusion, haze, shadows) remapped, and
  half the depth precision for every draw on the 3DS. The case it fixes is LEVEL4's snowboard
  ride end (MEAT_3's shell over CMEAT_1's floor). Owner decision: worth that, or a narrower fix
  for that spot.
- **25a11c52 (the version in the main menu's corner): not done -- a feature.** This port has
  no version string; it needs build plumbing (a version from git into both builds) first.
- **a73a5cd2's step half and c881c9bc:** see their entries (the port does not blend Kurt or
  the follow camera between steps).

### The interpolation's cost on the Old 3DS: NOT MEASURED (the appliance was held)
- **Built, not run:** three level 8 profile payloads (`AUTOQUIT=90 LEVEL=8 PROFILE=1`, the
  harness from throwaway/sky-etc1-hw 3fe09fde merged in on `throwaway/upstream-presentation-hw*`):
  A = f20161a7 (before the interpolation), B = 306d7cf8 (ae746b5d + 7740deb1 + a73a5cd2's tick
  half), C = 3028722f (this branch's tip). Kept, with the locked runner, in
  `.git/worktrees/upstream-presentation/hw-logs/` (`hwrun_up.sh A_base_L8prof B_interp_L8prof
  C_final_L8prof`, `hw_cycle.sh --profile` each under `.git/mdk-review/appliance.lock`).
- **Why not run:** the appliance lock was held by the mip-root campaign from 14:04 to past
  15:57; the runner waited and was stopped rather than left to take the lock unattended.
- **Emulator (Mandarine r1.2.1, md5 0d2adab6, DISPLAY=:99, `emurun.sh`):** A and C both boot
  level 8, draw the HUD (C: canary and ink in place) and then log no frame past 5 in 60-240 s
  -- the same with the commit before the interpolation, so not this branch's; not timing
  evidence either way.
- **What to decide on the numbers:** each of the three is its own commit. If B costs the Old
  3DS a refresh, the 3DS frontend can pass alpha 1 to `addObject`'s pose and
  `EffectsView::build` (the transforms already blend) without touching Linux.
- **Also checked:** Linux, level 3 at 150 s (`--god`, frame 9000): the timer ring shows an
  emptied wedge from the right, counter-clockwise (235b1792).

### 2026-11-26 -- 3DS: coplanar details get the oracle's depth pull (ceiling lights stop flickering)
- **What:** `drawRecorded` (06_draw_submit.inc) composes `buildDepthPullMatrix`
  (the C#'s `DepthPull`: scale towards the camera by layer/256 of the distance,
  lines 1/128) into the MVP of any draw with `material.depth_layer != 0` (or a
  lines draw), Overlay exempt, as the Vulkan backend's `12_draw.inc` already
  does. `coalesciblePair` (06_queue.inc) no longer folds two draws of different
  layers. `docs/OPEN_ITEMS.md`'s "DepthPull on the 3DS" item is closed.
- **Why (root cause):** the owner's flickering light decals. Core already gives
  every arena triangle that overlaps a bigger triangle of its plane a depth layer
  (`arena_scene.cpp`, the C#'s `Layers.cs`, merged as `origin/zfight` e13d91d0)
  and splits batches by it, but the Citro3D backend never read `depth_layer`
  (OPEN_ITEMS said so: it lacked the eye position, which `mdk_render_set_camera`
  has stored in `cameraPos` since). So a light and its ceiling sat at the same
  depth under `GPU_LEQUAL`: the winner per pixel was rounding, changing as the
  camera moved, and because batches sort by material before layer, some details
  are even drawn BEFORE their surface. Not the depth format, the transforms or
  the second-pass programs: every program (unlit, lit GS, shadow-lit GS, pass-GS)
  takes the same `mvp` clip position; the lit `world` uniform stays unpulled, so
  normals and shadow lookups use the real surface.
- **Which surfaces:** a host census (`computeArenaDepthLayers` over every
  arena; scratch tool, not committed) finds 800 layered triangles: L3 10, L4 35,
  L5 256, L6 369, L7 73, L8 57. E.g. DANT_7's ceiling tube lights `D7_TLITE`
  (6) and their rims (12), DANT_6's windows `D6_WIN1` (38), OLYM_5's hub rims
  (52), OLYM_7's mirror/floor tiles, MUSE_3/4's flat-colour panels. Objects,
  sprites and the glow halos carry no layer (the C# does not either; the halo
  has its own half-size nudge, effects_view.cpp).
- **Choice:** the oracle's own mechanism, already in core and on Linux, not a
  new one. `C3D_DepthMap` offset per draw was the alternative: a constant offset
  in stored depth is a huge world distance at range (decals through walls far
  away) and tiny up close, while the pull is a share of the distance. Margin of
  layer 1 in the 24-bit buffer with this projection (near 0.5, far 20000):
  329 LSB at 100 units, 66 at 500, 33 at 1000, 6.6 at 5000. Cost: only layered
  draws pay -- one pull matrix, one or two 4x4 multiplies and one uniform write
  per draw per eye, plus the frame matrix re-sent on the next unlayered draw.
- **Other backends:** Linux/Vulkan already applied the pull (12_draw.inc, and
  its casters in 11_shadow_post.inc); not affected.
- **Evidence (host):** Linux build 0 warnings; 3DS build 0 compiler warnings;
  tests/scripts `make test` rc 0; tests/formats 200624 checks, 0 failures;
  tools/check.sh ALL GATES PASSED. Independent read-only review (Sonnet): no
  defects. Linux reference view of the scene (DANT_7, lights on the ceiling):
  `--level=7 --arena=DANT_7 --at=520,4420,-110,90`.
- **Not verified here:** Mandarine (other projects' instances were running; one
  instance max). Hardware: see the follow-up entry.
- **Commit:** this one.

### The decal depth pull on the Old 3DS appliance (hardware follow-up, INCOMPLETE)
- **What:** A/B of ad997c4f against its base 3f59a93a on `old3ds-lan167` (CFGU
  model 0, 268 MHz, L2 off, stereo on), harness 3fe09fde cherry-picked on
  `throwaway/decal-zfight-hw` plus the AT/ARENA/GOD/NOCLIP start aids ported
  from `harness/3ds-profiling` (the main-based harness lacked them), scene
  `LEVEL=7 ARENA=DANT_7 AT=520,4420,-110,90 GOD=1 NOCLIP=1 AUTOQUIT=90`
  (the room under DANT_7's ceiling tube lights; Linux view of the same spot:
  `--level=7 --arena=DANT_7 --at=520,4420,-110,90`). This harness has no
  framebuffer capture, so the pictures were to be ATM screenshots.
- **What happened:**
  - First pass: AT/ARENA were not wired on this harness, so Kurt started in
    DANT_1 (`.git/worktrees/decal-zfight/hw-logs/first-try-no-AT/`).
  - Second pass: Kurt was teleported, but without noclip he fell through the
    unloaded floor. Both builds ran 90 s cleanly (FRESH, 5294 frames each), but
    the screenshots show an empty void (`second-try-fell/`). The profiles of that
    pass (steady 16.884 ms vs 16.890 ms, both vsync-bound) therefore measure no
    layered draws. They are NOT the cost of the fix.
  - Third pass, with noclip: the base build ran FRESH (Kurt held at the spot,
    `hw-before-shot.session.log`). During the fix build's run (pushed 13:22,
    verified `bytes_out=234688444`) the console stopped answering HTTP, and by
    13:54 it was ARP-dead (`hw-after-shot.cycle.txt`: 48 failed pulls). The next
    lock holder (bullet-cam) found it ARP-dead too and did not push. Trap 8 was
    followed once: directed discovers for 2 min, no answer, ping dead. It needs
    physical power. It is NOT established whether the fix build caused this.
    Its run log is on the card (`sdmc:/3ds/mdk/mdk.log` or `mdk.prev.log`), and
    so are the six screenshot sets (`shot_0000000d`-`0f` before, the next three
    after, per `atm.log`). Pull those before anything else touches the console.
  - The ATM screenshot quota was exhausted by stale sets at the start. They were
    retrieved to `.git/mdk-review/atm-retrieved-2026-11-26/` and purged; the
    purge deleted 32 sets, about 18 of them beyond the truncated listing and not
    retrieved (README there).
- **Still owed:** the before/after look in DANT_7 on hardware, the frame cost
  with the decals in view, and an answer on the hang. Next step: power the
  console, pull `mdk.log`/`mdk.prev.log` and the shot sets, and rerun
  `after-shot.3dsx` and `after-profile.3dsx` (kept in hw-logs).
  Mandarine: not run, because other projects' instances held the
  one-instance limit all session.
- **Commit:** this one (ledger only).

### The sniper's round cameras on the 3DS (2026-11-26, fix/3ds-bullet-cam)
- **What:** the three ovals at the top of the scope (the C#'s round cameras: `SniperView.DrawRoundCamera`, `Renderer.Insets.cs RenderInset`, `SniperRounds.Camera`) now show the round's chase view on the 3DS.
  - Root cause: the shared core already matched the C# (`SniperRounds::camera`, the watch after a hit, the miss/hit/kill fills, `SniperView::drawRoundCamera`; pinned by `golden/L8_sniper_hud_ship.txt`/`_kill.txt`), and Linux drew the insets. The 3DS frontend passed `roundInsets=false` and the citro3d backend refused Scene insets (package #7's owner-gated deferral), so a watching window was filled as an empty one.
  - `mdk_3ds/src/render/c3d`: `mdk_render_begin_inset` records up to three Scene insets (rectangle, view, projection, eye); `drawSceneInsets` (06_queue.inc), called by `replayQueue` once per eye at the glow's slot (after the scene and the glow, before the canvas, as the C#'s UnderCanvas), sets the inset's viewport and scissor, resets its depth with a far-plane quad (no rectangle clear on this target; depth state `reset`: ALWAYS, depth written, colour kept, as the C#'s LOAD/CLEAR), puts the inset camera's matrix, frustum and (for the lit programs' face turn) eye in place of the eye's, re-submits every non-canvas prepared record through `drawRecorded`, and restores the eye's. The quad's corners sit in the scratch at `kInsetQuadOffset`, written once at create.
  - `main_3ds.cpp`: `roundInsets=true`; while a round camera watches, the object and effects culls (frustum and tiny-size) are off, since the round's 90-degree view is not the scope's.
  - `tests/scripts/c3d_frame_test.sh`: `drawSceneInsets` joins the closed emission and bind sites, and a new check pins that it is called only from `replayQueue`.
- **Why:** owner report 2026-11-26: the bullet chase cams in sniper mode do not work.
- **Known differences from the C#:** the inset's sky is the 3DS's queued dome (only under Backdrop::Sky, centred on the scope's eye), not a panorama centred on the inset; the sun shadow map stays centred on Kurt.
- **Evidence:** Linux build clean; 3DS build 0 compiler warnings; `make -C tests/scripts test` rc 0 (`PASS C3dFrame`, 65 checks, 167 arms); `tests/formats` 200624 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (gates_smdh SKIP). Linux headless L3 walk `sniper@120-124;zoomin@200-240;fire@260-300` frame 275 shows the first oval watching (as before; Linux unchanged). Hardware: the follow-up entry. An independent review (read-only agent) found no cache desync or geometry-stage hazard; its tiny-cull, lit-camera and scissor findings are fixed in this commit.
- **Commit:** this one.

### The sniper's round cameras on the Old 3DS appliance, and the ROUND CAMERAS toggle (2026-11-26)
- **What:** measured the round cameras on `old3ds-lan167` (CFGU model 0, 268 MHz, L2 off, stereo on) and added the pause menu's ROUND CAMERAS toggle (`EnhancedToggles::sniperRoundCams`, config `sniperRoundCams`, row 24; on by default, the C#'s look). Off, a watching window is the empty fill and the scope's culls stay on (the pre-fix behaviour). One path on Old and New 3DS; no file I/O added.
- **How:** throwaway branch `throwaway/bullet-cam-hw` (3f59a93a + the harness 3fe09fde + this fix + a throwaway frame-period split: frames sniping with a round camera watching vs sniping without). `AUTOQUIT=90 FIXED=1 LEVEL=3 GOD=1`, the owner's toggles (HD, texture16, kurtCompressed, cap30Fps, haze, filtering, mipmaps, sky shadows), walk: sniper at frame 120, zoom in 200-240, fire every 60 frames 260-1706. `BCOFF=1` = the same build with the cameras off. Pushed by `hw_cycle.sh`, FRESH each.
- **Evidence** (`.git/worktrees/bullet-cam/hw-logs/`):
  - `hw-on.log` (`--profile`, cameras on): 875 frames with a camera watching, mean 44.4 ms, max 55.5, every one over 33.3 ms; sniping without one: 33.4 ms. Steady mean 37.7 ms (vblanks 2: 1773, 3: 583). Longest command list 34,302 words (buffer 128K words).
  - `hw-off.log` (`--profile`, `BCOFF=1`): the same 875 frames 33.45 ms (2 over 33.3); steady mean 33.6 ms; longest command list 17,286 words.
  - `hw-shot.log` (`--once`, cameras on, not profiled): the same split, 43.7 vs 33.4 ms; clean exit, no crash.
  - So the faithful cameras cost ~11 ms a frame in stereo while one watches: 30 fps is not held; off holds it. SCOPE IN 2D (one eye in the scope) should roughly halve the cost; its run (`onmono.3dsx`) never ran (below).
- **Not verified:** no picture of the 3DS insets: the harness on this base has no `CAPTURE` (refused before the push), ATM `screenshot_auto` captured nothing, and the console dropped off the network (ARP incomplete, directed and broadcast discovery silent) between my last FRESH run (13:13) and the screenshot run (13:46), during another agent's appliance session; trap 8's discovery did not bring it back, so it needs power. Mandarine was not available (another project's two instances). The look on hardware, both eyes at the slider, SCOPE IN 2D's cost and the New 3DS are unmeasured.
- **Upstream (origin/main, 1.2.x):** the round cameras' logic is unchanged since 1.1.1 except a73a5cd2 (cameras and rounds drawn between ticks: `SniperRounds.Camera(index, alpha)`, `TransformOf`), a presentation change the fix/upstream-presentation branch ports; it touches `SniperRounds::camera` and `SniperView::draw`'s callers, which this branch leaves alone. bbd2fddb (insets in both eyes) is the C#'s stereo fix; the 3DS draws its insets in each eye's replay already.

### The loading bar moves (3DS)
- **What (owner: "the loading screen bar doesn't show the loading progress"):**
  the 3DS drew the loading screen ONCE, bar empty, and presented nothing else
  until the level's first frame, so the bar sat at 0 through a ~12.6 s load.
  That was a faithful port of the C# Play (`LoadingScreen.Show(_ui, level, 0f)`
  once, Game.cs:480) -- the C# never moves the bar either; its load is short.
  Now the 3DS keeps the screen through the load (made inside the level's scope,
  freed with `LoadingScreen::release` before play) and draws it again at the
  load's steps (level data 23%, start view 42%, assets 57%... 72%) and, while
  the HD set's hold waits, from 72% to full as the set lands (at most a frame
  every 0.25 s). Layout and colours are the C#'s, unchanged. Linux keeps the
  C#'s one frame.
- **The renderer side:** a loading frame (`MdkFrameParams::loading`) skips the
  3DS backend's texture pumps and is not counted. Without that, the first
  hardware run showed the step frames making the start arena's packed
  originals BEFORE the HD set is sized: linear free at the set's choice fell
  16,177,920 -> 15,424,256 B, 2.1 MB less after the hold, and frame 30's log
  fired during the load. With it, all three are byte-identical to the base.
- **Evidence** (`.git/worktrees/load-bar/hw-logs/`; `old3ds-lan167`, Old 3DS
  268 MHz, L2 off, stereo per the slider, `AUTOQUIT=90 LEVEL=4 HDROMFS=1`, HD on,
  harness on `throwaway/load-bar-hw` / base on `throwaway/load-bar-base`,
  all cycles FRESH):
  - `L4base.session.log` (3f59a93a + harness) vs `L4final.session.log` (this
    fix): HD hold 3525 vs 3528 ms, 115 files both; linear free at the set
    16,177,920 both, after it 8,432,512 both; frame 30's texture line identical.
    The hold drew 13 loading frames in 181 ms. Step timestamps (`loading: bar`
    lines) 2.9/5.4/7.1/8.3/8.6/9.0/9.1 s of 12.66 s match their fractions.
    The ~8 step frames are ~12-14 ms each (by the hold's measured frames):
    ~0.1 s of a 12.7 s load, not separately measured against the base.
  - `L4-final-cap14.png`: the 14th loading frame read back on the console,
    bar at ~84% mid-hold. (A capture's SD write stalls ~7 s inside the hold,
    so capture runs are not timing runs; the slow holds of `L4-cap12*` are
    that, not the bar.)
  - Host: Linux build clean; 3DS player build 0 compiler warnings
    (`player-load-bar.3dsx`); tests/scripts `make test` rc 0; tests/formats
    200624 checks, 0 failures; tools/check.sh ALL GATES PASSED (gates_smdh SKIP).
- **Not verified:** other levels on hardware (the fractions are level 4's; a
  level's own split differs a little), HD off (no hold: the bar goes 72% -> full
  at the end), the menu's HD-toggle hold (unchanged, draws no bar), Mandarine.
- **Commit:** this one.

## 2026-11-26 -- the combined test build: HD window + upstream fixes + decals + bullet cams + load bar (branch test/3ds-combined-11-26)

- **What:** one branch the owner can test as one build, in worktree `.claude/worktrees/combined`,
  from `perf/3ds-hd-bubble` e7dcd1a9 (which holds `arch/3ds-platform` and
  `fix/3ds-second-core-streaming`'s code commit c95310c9; that branch's later ledger-only commit
  00172ca1 is not in it). Each branch is its own `--no-ff` merge, in this order:
  1. 49db95d9 `fix/upstream-gameplay` (with `fix/level2-cannons`)
  2. c5221a5b `fix/upstream-presentation`
  3. 2315ec29 `fix/3ds-decal-zfight`
  4. d2ba986f `fix/3ds-bullet-cam`
  5. 59150ee1 `fix/3ds-load-bar`, then 7802a292 (its HD step reworked onto the HD window)
  6. b1bf4428 review fixes (below)
  No throwaway, harness or FAST-toggle branch is merged.
- **Why:** owner request: a single build of the 11-26 work to test.
- **Conflicts and how they were resolved:**
  - `docs/WORK_LEDGER.md`, every merge: both sides appended entries; both kept, in merge order.
  - `tests/scripts/fall_frontend_test.sh` (merge 2): the PASS line takes both intents -- health 84
    (upstream 93743b33, gameplay) and Esc pausing the fall (upstream 75ec50e2, presentation).
  - **46 tick1 goldens** (merge 2), moved by both upstream branches (arena sounds 683a53ef and the
    fall's explosions here; newest-first objects, chains, platforms, missiles there). Each was
    rewritten from the merged C++ (scratch `bless`: the C++'s output written over the golden it
    failed; the five save goldens from `tick1 dump save`, which the bless writes three times) and
    compared byte for byte with the C# oracle, the branches' own probes (`tests/scripts/*_probe`)
    built with .NET 10.0.404 against `git archive` of upstream `src`:
    - 42 equal upstream **7f0dfca8** (it holds every fix either branch ported except 6ccc0cf4, a
      LEVEL4 board fix none of these touch) with the probes passing `levelData.Arenas` as
      upstream's Viewer does: the L5 tick tables, the hazards, bomber, plat_keeper, ride_xd2,
      rounds_mortar goldens, and the five saves (`town_total` is native at 7f0dfca8);
    - the three skydive goldens equal C# 1.1.1 + 93743b33, 683a53ef, 04c25852, 8bc42528 (the
      fall probe does not build against 7f0dfca8's later FallSim API);
    - `L8_effects_storm` has no oracle twin (the C++'s effects view over `L8_hazards_debris`'s
      storm, which equals the oracle), as on both branches.
    - Two goldens that merged as text but not in behaviour: `L7_ride_lost` and `L7_ride_test`
      (jump arc a91c0870 on one side, arena sounds on the other); the merged C++ printed new
      bytes, rewritten, both equal the 7f0dfca8 oracle.
  - `mdk_3ds/src/main_3ds.cpp` (merge 4, the bullet cams): the effects build keeps both -- the
    tiny-debris cull off while a round camera watches, and the build with the tick blend
    (7740deb1). The `sniperView.draw` call merged with both new arguments; the insets read the
    blended round cameras (a73a5cd2's `hudOf(..., tickAlpha)`), so the two compose. Not clean as
    the agents expected, but one hunk.
  - `packs_3ds.{h,cpp}`, `main_3ds.cpp` (merge 5, the load bar): the branch's `holdHdSet3ds`
    over the removed pinned set was dropped for the HD window's `holdHdWindow3ds`; the bar steps,
    the kept screen and the loading frames that skip the pumps kept; the `level: loaded in` timer
    starts once the screen is up.
- **The load bar on the HD window (7802a292):** `holdHdWindow3ds` takes the loading screen, the
  bar's start (0.72) and the frame index. At level start it reads `mdk_render_hd_pending` over the
  window against the level-start window's size (the files still to come when the wait starts) and
  draws `from + (1 - from) * landed`, a frame only when the count moved and at most every 0.25 s.
  The "toggled on" and in-play waits pass no screen and are unchanged.
- **Independent review** (a separate read-only agent over the merges and the rework), fixed in
  b1bf4428:
  - a real semantic conflict: the decal depth pull read `r->cameraPos`, which the bullet cams'
    scene insets never change, so inside a round-camera window every layered or line draw was
    pulled towards Kurt's camera (off its place, still z-fighting). The pull now reads
    `r->pullEye`, set with the frame camera and to the inset camera during `drawSceneInsets`,
    restored after (the Vulkan backend's `activeCamera` already did this);
  - the bar's share is clamped and never goes back (the whole-window count can rise when the
    pumps queue a linked copy); two stale comments.
  - Not changed, recorded: the loading screen's picture is now resident while the start window
    is sized, so `room` is smaller by its size than in hd-bubble's measurements (the
    `hd: level N window` line logs room and any step-down); on a full heap the hold's pumps
    could evict it (the next bar frame would draw without it).
- **Checks** (all at `nice -n 19 ionice -c2 -n7`, on b1bf4428):
  - Linux build (RelWithDebInfo, the default): 0 warnings. 3DS build (`make -C mdk_3ds`,
    devkitARM): 0 warnings.
  - `make -C tests/scripts test` (Linux built first; LinuxBinaryFresh PASS): exit 0, 1001 PASS,
    0 FAIL, 4 SKIP (the frame gate's oracle arms); tick1 "All cases match the oracle".
  - `make -C tests/formats`: 200,670 checks, 0 failures.
  - `tools/check.sh`: ALL GATES PASSED (gates_smdh SKIP: no .cia built).
  - Merge 2's commit carries `tests/frames/{capture_oracle.sh,reference.sha256}`, protected
    files changed by fix/upstream-presentation's own 887339fc and identical to that branch; the
    pre-commit gate refuses them without `MDK_OWNER_APPROVED=1`, which was set for that commit
    only, for that reason. Nothing else protected changed.
  - Emulator (Mandarine r1.2.1, md5 0d2adab6 verified, `DISPLAY=:99`, `mdk_3ds/tools/emurun.sh`,
    the only MDK instance; a perfect_dark instance was also running): the
    `throwaway/combined-hw` payload `AUTOQUIT=90 LEVEL=7 HDROMFS=1 TOGGLES=enableLighting=0`
    (the raw pack from `.claude/worktrees/hd-bubble/build-hd-pack/`). The bar logged 23, 42, 57,
    66, 68, 71, 72, 100 %; `hd: level 7 window: 19 arenas, 144 files ... largest window 5959360
    bytes, room 10383360`; `hd: wait loading screen: 84 files asked, 0 left, 100 made in
    1662 ms`; `level: loaded in 9300 ms`; `exiting after 5367 frames ... harness autoquit`,
    `--- session end ---`; `hd: level end: 0 waits, 0 draws without their HD copy`. emurun
    exits 5 on these runs because this tree logs frame lines 1-5 only (its frame counter reads
    5); the guest log is the evidence. Capture `hw-logs/emu-L7.png`: DANT_1, Kurt, the HUD. The
    emulator's heap and timing are not the Old 3DS's.
- **Builds kept** (`.git/worktrees/combined/hw-logs/`):
  - Player (no harness, plain `make -C mdk_3ds`) of b1bf4428: `mdk-combined-b1bf4428.3dsx`,
    md5 `a4446585c5ea67eec05aa3a97c9abb2e` (234,561,092 bytes). It reads HD from the SD card and
    needs the uncompressed pack (`hd_pack_convert.py`, `-z none`): already converted at
    `.claude/worktrees/hd-bubble/build-hd-pack/` (not regenerated).
  - Harness payloads for the appliance, on `throwaway/combined-hw` 33b97b0a (this branch plus
    the harness and route commits of `throwaway/hd-bubble-change-hw`, cherry-picked; never on
    this branch): `mdk-combined-hw-once-33b97b0a.3dsx` (`AUTOQUIT=90`, md5
    `2353cdb53e2235c0232388239f845648`) and `mdk-combined-hw-profile-33b97b0a.3dsx`
    (`AUTOQUIT=90 PROFILE=1`, md5 `49c159a506a8cf366c23dff8f66162be`); build logs and the
    emulator logs beside them.
- **Not measured / not verified:**
  - Nothing on hardware. The Old 3DS appliance is hard-hung (other agents' campaigns hold its
    lock); the owner's New 3DS was not used. Every branch's own hardware A/B is still open, and
    the combination adds its own: the decal pull's cost inside the round-camera insets, the HD
    window's margins with the loading screen resident, and the load bar's step fractions, which
    were measured with the pinned set (level 4, 12.6 s) and not on the window's shorter wait.
  - The C# oracle covers the host goldens only; the 3DS frontends' behaviour (bar, insets, pull)
    is not oracle-checked.
- **Commit:** the merges and fixes above, and this ledger commit.

### The sniper's round cameras in one eye (2026-11-26, owner: "we dont need stereoscopy there")
- **What:** the round cameras' insets are drawn in the first eye only, at zero parallax (no eye offset), and the second eye gets the same pixels by a copy after its replay (`copyInsetsToSecondEye`, 06_queue.inc): one `C3D_FrameSplit` and one `GX_TextureCopy` per inset rectangle, left eye's colour buffer to the right's, in the 8x8-tiled layout (memory row = panel x, column = 239 - panel y, the rotation writeScreenshotBmp measured; the glow pass's tile-row copy is the same mechanism, verified on hardware). The rectangle is grown to whole tiles (at most 7 target pixels, under the frame around the windows). Chosen over drawing the inset in both eyes at zero parallax because that keeps the cost; chosen over a render-to-texture inset because the copy needs no new VRAM target. ROUND CAMERAS stays on by default (owner). One path on Old and New 3DS. With the slider closed or SCOPE IN 2D there is one eye and no copy.
- **Evidence:** Linux build clean; 3DS 0 compiler warnings; `make -C tests/scripts test` rc 0 (`PASS C3dFrame`); `tests/formats` 200632 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (gates_smdh SKIP). An independent read-only review found no arithmetic, ordering or GX-budget defect (1 split + at most 3 copies per frame).
  - Old 3DS appliance (`old3ds-lan167`, model 0, stereo on), the same walk, toggles and harness as the earlier entry, `--profile`, FRESH (`.git/worktrees/bullet-cam/hw-logs/hw-on1eye.log`): the 875 frames with a camera watching, mean **39.5 ms** (max 53.8; 857 over 33.3 ms), against 44.4 ms drawn in both eyes and 33.45 ms with the cameras off. Steady mean 35.7 ms (vblanks 2: 2295, 3: 190), against 37.7 (both eyes) and 33.6 (off). Longest command list 27,844 words (34,302 both eyes).
- **Not verified:** the picture. No ATM screenshots (owner: suspected cause of the hard hangs), the harness on this base has no capture, Mandarine was not used. Whether the right eye's windows show the copied cam (the memory-row orientation is taken from the screenshot readback and the glow, not seen through the barrier) is open for the owner's look on the console.
- **Commit:** this one.

### Script opcode watch list for the playthrough (2026-11-26, branch docs/opcode-watchlist)
- **What:** `docs/OPCODE_WATCHLIST.md`, a read-only coverage comparison of our VM
  (test/3ds-combined-11-26 f517348b) against upstream's C++ 2.0 (origin/main 367cc6fc). The C#
  (1.1.1 and 1.2.6) is the authority. Rows are sorted in level order, with the arenas and objects
  where each opcode is used.
- **Why:** the owner's full playthrough. These are the places where our handling is thinner than
  upstream's.
- **Findings:** both VMs dispatch the same 238 opcodes. 234 are equal. Four are partial in ours,
  where the state is written but nothing consumes it:
  - 133: the M_COMM screen does not animate (LEVEL4 MEAT_3, LEVEL7 DANT_5).
  - 159: the box sprites are not stretched over their box (upstream 84ad71e4).
  - 226: the LEVEL6 OLYM_6 pendulum does not swing, which is a gameplay difference.
  - 242: the dog's tether lines are not drawn (LEVEL5 MUSE_5, LEVEL8 GUNT_10).

  None is weaker upstream. Opcode 5 (LEVEL7 DANT_2 XBANG) is unhandled everywhere and is counted
  by `noteUnimplemented`. The demo's five opcodes (300-361) have no case in ours, and ours
  cannot load the demo.
- **Evidence:** the case-label set difference is empty. A scratch census walks every script from
  its entry point through this tree's decoder (236 opcodes used, 107,856 reachable sites).
  `tick1 probe 18000` reports nothing unimplemented on LEVEL3-8.
- **Not done:** no code changed, and nothing was run on hardware or in the emulator.
- **Commit:** this one.

## 2026-11-26 -- script opcode parity with the C# (branch fix/opcodes-parity)

Owner decision: the four opcodes `docs/OPCODE_WATCHLIST.md` lists as partial in our C++ are made
to match the C# like for like, one commit each, in priority order. The C# is the authority (our
`src/` 1.1.1 plus the upstream fixes this tree has taken); upstream's C++ only pointed at what
was missing. Oracle: `tests/scripts/hazards_probe` built with .NET SDK 10.0.404 (scratch) against
`git archive` of upstream's C# at v1.2.6 (it has every upstream fix this tree has taken) and
against 1.1.1 + 683a53ef (the arena sounds, which our bank has); the probe's new tokens are
`rope:TYPE` (place, pitch, yaw, swing speed and plane, flags, rope colour and mask, and
`RopeView.LinesOf`'s ends at 1/10000, plus an FNV-1a over the bits of every float) and, with
133, `frames`.

### 226 jump_to -- the LEVEL6 OLYM_6 pendulum swings
- **What was wrong:** the VM set the pivot, speed, gain, plane and `FlagSwinging`, but no tick
  code read them: XSWINGB hung still ~1985 units under its pivot, with no rope, and hit Kurt
  only when he walked into it.
- **What:** `ScriptRuntime::motionSwing` is `ObjectMotion.Swing` (0x43cfe8) operation for
  operation, called where `ObjectMotion.Update` calls it (after the command, before gravity;
  not for an object its command killed): w -= sin(pitch) * gain, pitch += w * gain, the object
  at pivot + (h.x sin, h.y sin, -cos) * length, the plane turned towards the scripts' target by
  at most 15 degrees (folded to +-90) at each turning point and the yaw moved there at 10 degrees
  a second, rope colour 1, mask 1, points object and pivot. libm sinf/cosf (bit-identical to
  .NET's MathF here, the fromAngle probe note), .NET's left-associative degrees-to-radians.
  `MdkObject::rope_lines` is `RopeView.AddLines` (pair mode; FrameBlend.Carried for the end on
  the object, blending off at alpha 1). `game/rope_view.{h,cpp}` draws them after the objects,
  where Viewer.cs:705 does, on both frontends: Lines with a flat palette colour where the
  backend has a line primitive (Vulkan; new capability `line_primitive`), and on the PICA200
  (no line primitive, no vertex colour) a ~1.5-pixel camera-facing quad per line, textured with
  an 8x8 RGBA texture of the colour (made the first time a colour is seen, freed with the level
  scope; no file read, no per-frame import).
- **Oracle:** new golden `L6_hazards_swing` (Kurt in the pendulum's path in OLYM_6, 1200 steps):
  the C++ equals hazards_probe at v1.2.6 **byte for byte**, including the PENDHIT knock-down at
  s=320. Against 1.1.1 + 683a53ef the `rope=` column (place, pitch, yaw, swing state, rope ends,
  bit hash) is byte-identical on every line; the other columns part from s=130 (another
  object's state: an upstream gameplay fix 1.1.1 lacks). 1.2.6 does not differ from 1.1.1 for
  this opcode: `Swing`, the jump_to case and `RopeView`'s lines are unchanged, 1.2.x only puts
  the rope draw in its arena's depth band. A 300-step run from Kurt's landing spot in OLYM_6
  equals 1.2.6 byte for byte too. No existing golden moved: tick1 522 of 522 pass with the new one.
- **Frames (Linux, headless, --fixed-step, 640x480, DISPLAY=:99, lavapipe):**
  `pendulum_linux.png` in the session scratchpad (`opframes/`, frames 240, 330, 450 from
  `--level=6 --arena=OLYM_6 --at=-1895,2857,-2048,85`): the white rope from the pivot ~2000 units
  up down to the bob, at a different swing angle each frame.
- **Cost on the 3DS:** one object a tick runs the swing (two sinf, one cosf, a few multiplies);
  the rope is one draw of 6 vertices a frame while XSWINGB is drawn, from one 4096-vertex
  dynamic mesh made the first frame a rope exists, plus one 8x8 RGBA8 texture per rope colour.
  Nothing per frame touches a file.
- **Not verified:** no hardware run (owner away; no appliance use) and no Mandarine run for this
  commit. The 3DS quad's width is a judgement (C# lines are one pixel on the PC); it has not
  been looked at on a console.
- **Commit:** see `git log` (this entry's commit, "opcodes: 226 jump_to ...").
- **Checks:** Linux build (RelWithDebInfo) 0 warnings; `make -C tests/scripts test` exit 0
  (tick1 522/522); `make -C tests/formats` 200670 checks, 0 failures; `tools/check.sh` all
  gates pass (smdh skipped: no .cia) after the swing's libm trig got its `@vfp-exempt R6` pin
  (gameplay: the LUT would move a damaging object); `make -C mdk_3ds` 0 compiler warnings.

### 133 arena_texture_frame -- the comm device's screen (M_COMM) animates
- **What was wrong:** the VM kept the scripts' frames in `runtime.animatedTextures`
  (`AnimatedTextures.Set`, mode 1: frames per second), but the level draw always passed frame 0,
  so the comm device's screen on LEVEL4 MEAT_3 and LEVEL7 DANT_5 never moved.
- **What:** `LevelView::draw` takes the scripts' frames and gives an animated batch
  (frameCount > 1) `frameOf(arena, texture name)`, the C#'s
  `frames.FrameOf(view.Arena.Name, batch.Animated)` (LevelView.cs:139); `ArenaViews` carries the
  pointer, which both frontends set each frame before `arenaViews.draw` (a runtime replaced at a
  level change is never read through a stale pointer). A level whose scripts never set a frame
  skips the lookup on the map's emptiness.
- **3DS texture paths:** the frame only moves the uv. M_COMM is one stacked strip of 6 frames,
  128 x 774 (6 x 129), under the PICA's 1024: the arena ETC1 set has it as one 128 x 1024 texture
  per palette (`build-arena-etc1` manifest), whose draw takes its frame's slice through
  `pica::compressedFrameUv`; an expanded original takes `offsetY = frame * frameHeight`. A
  stacked texture never gets an HD copy (`hdPackLookup` gives no `hdPath` for frameCount > 1,
  06_draw.inc never binds one for frame_count > 1), so the HD window holds no M_COMM and a frame
  swap neither imports a texture nor reads a file on core 0. The `Texture::parseAnimated`
  delta-decode fix (build/hd-pack-native, M_COMM only) is in this tree, so the frames differ as
  the C#'s do (frame 1: 78 texels from frame 0, frame 2: 2656). The known ETC1 limit stays: a
  frame height of 129 puts a frame boundary inside a 4x4 block, so the screen's edge row can
  bleed (ledger, the compressed strip frame entry).
- **Oracle:** the hazards probe's new `frames` token prints `AnimatedTextures.Frames` and
  `FrameOf` per step. New goldens, both the C# oracle's bytes: `L4_hazards_comm` (MEAT_3, 400
  steps at 6 frames/s; equal to v1.2.6 and to 1.1.1 + 683a53ef) and `L7_hazards_comm` (DANT_5,
  Kurt turns and fires: the chain gun hits the device and the screen goes to 12 frames/s; 600
  steps equal to v1.2.6 byte for byte; 1.1.1 + 683a53ef parts from s=20, Kurt's landing, an
  upstream gameplay fix 1.1.1 lacks, which shifts the hit by a few ticks). 1.2.6's 133 path is
  1.1.1's (its LevelView only adds depth bands). tick1 524/524.
- **Frames (Linux, headless, --fixed-step, DISPLAY=:99, lavapipe):** `comm_linux_frames.png`
  in the session scratchpad (`opframes/`): the DANT_5 device through the scope
  (`--level=7 --arena=DANT_5 --at=80,2255,-60,90 --sniper=0.6,2`), capture frames 100, 110 and
  120, top row this build (the screen's red indicator changes), bottom row the same build with
  the frames pointer forced to null (frame 0 every time, the old picture). Pixels differ between
  the two at 5 of 6 captures (up to 2098 pixels), only on the screen.
- **Cost on the 3DS:** per frame, one `std::map` lookup per animated batch in a drawn arena of a
  level whose scripts set a frame (MEAT_3, DANT_5: one batch); nothing in other levels.
- **Not verified:** not run on hardware or in Mandarine; the ETC1 strip's edge-row bleed was not
  looked at on a console.
- **Checks:** Linux build 0 warnings; tick1 524/524 and vm_tests pass; `make -C tests/formats`
  200670 checks, 0 failures (its link-graph guard: `AnimatedTextures::frameOf` is inline now, so
  the level draw links no scripts translation unit); `tools/check.sh` all gates pass (smdh
  skipped); `main_3ds_flow_test.sh` pass; `make -C mdk_3ds` 0 compiler warnings. The slow
  shell half of `make -C tests/scripts test` was run on the 226 commit and the final tree.

### 242 set_2d0_block -- the dog's tether lines are drawn
- **What was wrong:** the VM set `rope_mask` 0xFF and the four points, save/load kept them, but
  nothing drew them: the dog XBN (LEVEL5 MUSE_5, LEVEL8 GUNT_10) looked free.
- **What:** `MdkObject::rope_lines` gains `RopeView.AddLines`' 0xFF branch: for each rope point
  that is not exactly zero (`!= Vector3.Zero`, so a zeroed point is a dropped line), a line from
  reference point i+1 (`reference_point`, carried with the object between ticks) to the point.
  The draw is the 226 commit's `RopeView` (Lines on Vulkan, quads on the PICA200), so nothing
  in the frontends changed. The VM's own 0xFF is now `MdkObject::kRopeAllLines`. The XBN model
  has no reference points, so every line starts at the dog's origin (the C#'s ReferencePoint
  returns Position past the list, as ours does).
- **Oracle:** new goldens `L5_hazards_dog` (MUSE_5) and `L8_hazards_dog` (GUNT_10), 300 steps
  each with `rope:XBN`, both the C# oracle's bytes at v1.2.6; 600-step runs equal v1.2.6 byte
  for byte, and their rope column equals 1.1.1 + 683a53ef's on every line (the other columns
  part on other objects' upstream fixes). 1.2.6's 242 and RopeView lines are 1.1.1's.
- **Frames (Linux, headless, --fixed-step, 640x480, DISPLAY=:99, lavapipe):** `dog_linux.png`
  in the session scratchpad (`opframes/`): left, MUSE_5 (`--level=5 --arena=MUSE_5
  --at=465,-6,-2263,112`, frame 120), the dog high on its perch with white tether lines down to
  the platforms; right, GUNT_10 (`--at=-43,3250,-380,90`), the lines at the top of the view.
- **Cost on the 3DS:** up to 4 quads (24 vertices) a frame while the dog is drawn, in the rope
  view's mesh; four `reference_point` calls (each a cosf/sinf for the yaw) a frame.
- **Not verified:** the scripts' line drops (4, 3, 2, then 0 lines before the howl) were not
  reached in a probe run: standing at the arena's start and firing at the dog (it is
  indestructible, 65000 hp) leaves all four lines up in both arenas for 2400-3000 steps. The
  drop path is the same `rope_lines` loop over zeroed points, but no golden shows it. Not run on
  hardware or in Mandarine.
- **Checks:** Linux build 0 warnings; tick1 526/526, vm_tests pass; `make -C tests/formats`
  200670 checks, 0 failures; `tools/check.sh` all gates pass (smdh skipped); `make -C mdk_3ds`
  0 compiler warnings.

### 159 spawn_box -- the box sprites are stretched over the box (a port of upstream 84ad71e4)
- **What was wrong:** our EffectsView drew a spawn_box sprite at its image's own aspect, scaled by
  `max(sizeX, sizeZ) / width`, which is C# 1.1.1. Upstream 84ad71e4 (C# 1.2.0) corrected it to
  the original's (0x43b2b0, box sizes at 0x316 and 0x31e): the image stretched over the box's
  width and height. LEVEL4's bones (BONEFLC, 64 x 36 in a 9 x 9 x 6 box) drew 9 x 5, not 9 x 6;
  the FIRE/PULSE hazards and the EWJ worms take the same path.
- **What:** `EffectsView::build`'s box loop takes `texelX = size.X / max(Width, 1)` and
  `texelZ = size.Z / max(Height, 1)`; `queueSprite` and `spriteCulled` take the two texels
  (the effects pass the one texel twice). The 3DS halo (a 3DS-only glow billboard) is stretched
  with its sprite, and its nudge and the cull's radius take the larger side; for an effect
  (equal texels) `max(t*w, t*h)` is bit-identical to the old `t * max(w, h)`, so nothing else
  moved (tick1's `L8_effects_storm` passes unchanged).
- **Oracle:** the hazards probe's new `sprites` token runs the C#'s own `EffectsView.cs` and
  `MaterialResolver.cs`, compiled into the probe against a CPU-only Renderer (as table_probe
  does), under a view-projection with exact 0/1 entries (right +X, forward +Y), and prints the
  frame's draws and an FNV-1a over every vertex's position and uv bits; tick1 builds our
  EffectsView under the same matrix. New golden `L3_hazards_boxsprites` (L3_hazards_boxes'
  schedule + `sprites`, 300 steps): the C# oracle's at v1.2.6, which has 84ad71e4, byte for
  byte. Non-vacuity: the same v1.2.6 tree with 84ad71e4 reverse-applied differs from it on the
  `spr=` column of 60 lines and on nothing else. The probe calls either C# `Draw` signature
  (1.1.1's, 1.2.x's with tick and camera arena; tick 1 = blending off) and shims the internal
  `ScriptMath.Size` with the same expression. (A 1.1.1 tree with 84ad71e4's two lines
  hand-applied parts from our C++ on other columns from s=6 -- upstream gameplay fixes 1.1.1
  lacks -- so v1.2.6 is the oracle here.)
- **Frames (Linux, headless, --fixed-step, 640x480, DISPLAY=:99, lavapipe):** `bones_crop.png`
  in the session scratchpad (`opframes/`): LEVEL4 CMEAT_3's snowboard run
  (`--level=4 --arena=CMEAT_3 --at=420,4285,-570,91`), a red bone at capture frames 150 and 250,
  this build then the build before (the 242 commit) side by side: the new bone is a row taller
  (9 x 6 against 9 x 5); `bones_linux.png` is the whole frame 250 pair. 32 and 78 pixels differ,
  only on the bone.
- **Cost on the 3DS:** one more float divide per drawn box a frame (a handful of boxes); the
  halo and cull take a max of two products instead of one product.
- **Not verified:** not run on hardware or in Mandarine.
- **Checks:** Linux build 0 warnings; tick1 527/527; `make -C tests/formats` 200670 checks, 0
  failures; `tools/check.sh` all gates pass (smdh skipped); `make -C mdk_3ds` 0 compiler
  warnings. The changed hazards probe still reproduces `L3_hazards_boxes` and
  `L6_hazards_swing` byte for byte at v1.2.6 without the new token.

### Review of the four opcode commits, and the fixes it led to
- **Review:** an independent read-only agent read 1e1324b7..fd0c005a against the C# (`src/` and
  v1.2.6), AGENTS.md and the 3DS backend. It found no parity bug in the four ports (Swing,
  RopeView/Carried, AllLines, the 84ad71e4 stretch, operation for operation) and confirmed the
  3DS side (no per-frame texture work for a frame swap, the rope textures' lifetime inside the
  level scope, the frames pointer set before the only draw).
- **Fixed from it:**
  - `L6_hazards_swing` kept Kurt on the pivot's line, so the plane never turned (yaw 0 on every
    line): new golden `L6_hazards_swing_turn` (Kurt 100 units off the line; the yaw runs 0 to
    -15 and back through the clamp and MoveToward), equal to v1.2.6 byte for byte and its rope
    column to 1.1.1 + 683a53ef's. The old case's description no longer claims a turn.
  - Nothing tested the 133 draw path itself (the goldens pin the scripts' frames): new
    tests/formats case `LevelViewDrawsTheScriptsTextureFrame` loads LEVEL7 DANT_5's LevelView
    and checks the M_COMM batch's queued frame: 0 without frames, before a frame is set and for
    another arena's key, 3 after mode 0 sets 4.5. With the draw's lookup disabled it fails
    (`got 0, want 3`). tests/formats now links `scripts/animated_textures.cpp` (it depends on
    nothing; the Makefile says why, and the link-graph guard still passes).
  - `RopeView` retried a refused mesh every frame and a refused colour texture for every rope:
    both are latched now.
  - `carriedPoint` (the rope's end on the object between ticks; render only, never at a tick)
    takes the trig LUT, as presentation trig must (AGENTS.md R6, `audit_arm11_math`).
  - Stale comments: main_3ds.cpp's header and object-pass note said the ropes were not ported;
    effects_view.h's `spriteCulled` described one texel.
- **Kept, with the reason:** the `@vfp-exempt R6` pin on `motionSwing` stays: the math audit
  flags libm trig on cold code too, and the swing is gameplay (it places a damaging object), so
  the LUT is not acceptable there. The 3DS rope quads take no depth pull (Vulkan's Lines do):
  a rope hangs in the air, with no surface to fight.
- **Not fixed (before this branch, outside the four opcodes):** when `updateCommand` kills an
  object, the C# Update returns at once; our `motionVelocity` still runs gravity and the
  velocity step on it (the new swing call is guarded). No retail case was checked.
- **Checks (this commit):** Linux build 0 warnings; tick1 528/528, vm_tests pass;
  `make -C tests/formats` 200681 checks, 0 failures; `tools/check.sh` all gates pass (smdh
  skipped: no .cia); `make -C mdk_3ds` 0 compiler warnings. The full `make -C tests/scripts
  test` passed on fd0c005a and again on this tree (below).
- **Watch list:** `docs/OPCODE_WATCHLIST.md` names each fix's commit.
- **Not done:** no hardware (owner away; no appliance use); no Mandarine run (optional; the
  machine's load was ~98 through this work).

## 2026-11-27 -- LEVEL4's ride end: the camera's arena over the other one, at full depth precision (branch fix/l4-ride-end-depth)
- **The bug (upstream e1eb36bb), and that this port showed it.** At the end of LEVEL4's
  snowboard tube (CMEAT_1, by the doorway to MEAT_3) both arenas are drawn, and MEAT_3's flat
  shell lies above CMEAT_1's floor. Depth-tested, the shell won: a flat dark grey plane covered
  the tube's floor and walls and Kurt below the knees. Linux headless
  (`--level=4 --arena=CMEAT_1 --at=62.35,2582.81,-392.90,90`, lavapipe, `DISPLAY=:99`, f517348b):
  50,499 of 76,800 pixels differ from the fixed frame at 320x240 on EVERY frame from the
  scripts' first tick (frame 30, 60, 120, 240, 480; frame 1 draws one arena and is identical);
  walking back up the tube (`--walk=back@30-600`) 36,614-49,398 pixels at frames 60-480. It is
  a place, not a moment: it lasts as long as Kurt and the camera are in that end of the tube
  with MEAT_3 drawn (the ride itself was not reproduced; walking/standing there it never let
  up). The 3DS shows it too: Mandarine r1.2.1 (md5 0d2adab6 checked, `emurun.sh`, `DISPLAY=:99`,
  the only MDK instance) on `throwaway/l4-ride-end-hw-base` (throwaway/combined-hw 25180768,
  `AUTOQUIT=60 FIXED=1 LEVEL=4 AT=62.35,2582.81,-392.90,90 ARENA=CMEAT_1
  TOGGLES=enableLighting=0`): the same grey plane, Kurt cut at the knees.
- **Not like upstream.** Upstream drew every draw in one of two halves of the depth range
  (viewport min/max depth). Owner decision: no -- it halves the depth precision of every draw
  on the 3DS. Instead, full precision everywhere, and the original's own rule (0x41df35: the
  other arena first, the camera's arena over it) only where it can change a pixel:
  - `ScriptRuntime::cameraArena` (upstream CameraArena, 0x490db4): Kurt's arena, or the second
    one when the line from 3 units above his feet to the camera leaves through a doorway into it.
  - `ArenaViews::draw` (both frontends): with two arenas drawn, the camera arena's box grown to
    take in the eye (the stereo separation, at least 1 unit, around it). If no batch of the
    other arena cuts it, nothing is marked and the frame is drawn exactly as before. If one
    does, the other arena's batches (and, through the new `mdk_render_set_back`, its objects)
    are queued `back`, and the camera arena's batches whose box-with-the-eye cuts the box around
    those are `cover` (`render/arena_scene.h` gives the argument: a point that hides another
    lies on the segment from the eye to it).
  - `DrawQueue` keeps `back` draws in their own buckets. Vulkan: the back buckets, then each
    opaque cover draw's depth at the far plane (viewport depth range [1,1]; no colour), then
    every bucket as before; the enhanced look's camera-depth prepass does the same and the
    sun's map reads both sets. Citro3D (D24S8): the opaque cover draws first, marking the
    stencil; the back buckets only where it is unmarked; then the rest -- NO draw is added on
    the 3DS, only order and a cached stencil state (set every eye; the round-camera insets'
    depth reset clears the stencil too). One picture, two ways (`render/draw_queue.h`).
- **Not done like upstream, recorded:** the other arena's effects, debris and ropes are not
  marked; Kurt and the camera arena's objects stay depth-tested against the other arena
  (upstream drew them over it); a round camera's inset replays the frame camera's marks.
- **Independent review** (read-only agent over the first version): found that the other
  arena's glass, drawn first with only its overlapping batches, was painted over by its own
  walls drawn later (fixed: the whole other arena and its objects go first); that the Vulkan
  cover depth came from another vertex program than the enhanced draw it must let through
  (fixed: far plane); the stereo margin (fixed: from the separation); test gaps (fixed:
  `LevelViewMarksTheLayers`, a camera-beyond-the-doorway case). The first version also added a
  depth-only re-draw of the camera arena on the 3DS too; measured on Linux at doorways it is
  +2..+45 draws and up to +58 % triangles in most two-arena frames (the boxes cut in 272 of 336
  doorway teleports), so the 3DS was moved to the stencil, which adds none.
- **How often it changes a frame:** 84 corridor doorways x 4 yaws (every level), teleported
  onto the doorway, frame 40, 160x120, base vs fixed: 33 of 336 frames differ, every one with
  two arenas drawn; pixel changes are the camera's arena drawn over the other where they
  overlap. Unchanged: level 3 frame 1 (the pinned frame gate), levels 3/5/6/7/8 walking from
  their starts (frames 1/300/900), LEVEL4's MEAT_7 doorway walk.
- **Cost:** one arena-box test and a pass over the two views' batch boxes per frame with two
  arenas drawn; nothing with one. 3DS: no extra vertices; one stencil-state change per phase
  change, per eye. Linux: the cover draws' depth again (+0..45 draws). NOT MEASURED on the Old
  3DS (no appliance).
- **Tests:** `vm_tests` `ArenaLayering` (box arithmetic, the queue) and `CameraArenaLevel4`
  (DepthBandTests' two data facts plus the camera out through CMEAT_1's doorway; a
  `return currentArena_` mutation fails it); `tests/formats` `LevelViewMarksTheLayers`;
  `tests/scripts/arena_cover_test.sh` (upstream's rides_test check: Kurt's dark legs at the
  ride end, both looks: 0 / 0 on f517348b, 2937 / 2961 fixed, needs >= 1000);
  `main_3ds_flow_test.sh`'s arena-draw pattern follows the new call.
- **Checks** (`nice -n 19 ionice -c2 -n7`): Linux build 0 warnings; 3DS build (`make -C
  mdk_3ds`) 0 warnings; `make -C tests/scripts test` exit 0, 1004 PASS, 0 FAIL, 4 SKIP (the
  frame gate's oracle arms); `make -C tests/formats` 200,681 checks, 0 failures;
  `tools/check.sh` ALL GATES PASSED (gates_smdh SKIP). (This worktree needed the usual
  untracked `logs/ralph/disabled` park marker for gates_batch_integrity.)
- **Emulator (the stencil path):** the same harness build with this branch merged
  (`throwaway/l4-ride-end-hw`, merge left uncommitted there), Mandarine r1.2.1 md5 0d2adab6,
  `DISPLAY=:99`, `emurun.sh --secs 40 --shot`: base shows the grey plane and Kurt cut at the
  knees; fixed shows the tube's snow and walls, Kurt whole with the board at his feet. Both runs
  logged the harness teleport into CMEAT_1 and reached frame 5 in the log (the tree logs frames
  1-5 only); the emulator's timing is not the Old 3DS's. During the fixed run another
  emulator (`/tmp/kilo/heap-growth/before.3dsx`, owner unknown, possibly MDK) was also running.
- **Evidence kept** (`.git/worktrees/l4-ride-end/evidence/`, not committed): the Linux A/B at
  the ride end (original f120, enhanced f60), the Mandarine pair (`emu_3ds_{base,fix,ab}.png`,
  their emurun logs), the doorway sweep's table.
- **Not verified:** nothing on hardware (no appliance); the 3DS cost is argued (no added
  draws), not measured; no C# oracle frame of e1eb36bb (no dotnet host on this machine), so
  "same pixels as upstream" is argued, not measured; the ride itself (from its start) was not
  driven.
- **Commits:** eaef0d79 (the fix, tests, this entry) and this ledger update.

## 2026-11-27 -- fix-arena-entry-stutter recorded as merged; its content was already here (branch test/3ds-combined-11-26)

- **What:** 20e2521f merges fix-arena-entry-stutter with `-s ours`: the tree is unchanged.
- **Why:** each of its six commits is an older copy of a commit this branch (and main) already
  has: c657187e = d0a80228 (the sky's per-palette linear table, the arena-entry stutter fix),
  1d5b1382 = 4f92fe25 (scope zoom X/B, pause handoff), 8ec5e1fb = 6c10b4c6 (harness UNLOCK),
  16b9f53b = 95da0680 and 85aaf3be = cbfe36d3 (instruments), 49e3c824 = dcb61d21 (ledger) --
  same subjects, the newer copies in main's history. A content merge conflicted in 11 files
  and would only have re-added the harness (harness_3ds.*, hw_cycle.sh, render_c3d_stats.h,
  the profile instruments) that 930508e1 moved off this line to harness/3ds-profiling.
- **Evidence:** `git merge-base --is-ancestor d0a80228` holds for main, this branch,
  perf/3ds-hd-bubble and both sides of the 11-26 HD A/B, so the doorway worst frames measured
  there (L7 CDANT_3->DANT_4 86-102 ms, L8 CGUNT_1->GUNT_2 173-207 ms) were taken WITH the sky
  table; they come from elsewhere (L4's measured case: a synchronous view build, ~250 ms; see
  perf/3ds-hd-bubble's ledger, 2026-11-27). No code changed, so no build or test was rerun.
- **Commit:** 20e2521f (merge) and this one (ledger).

### The fall's pause menu -> MAIN MENU sent the next fall back to the menu (2026-11-26, fix/fall-pause-main-menu)
- **Owner report (combined 11-26 build, 3DS):** a level's fall, START, MAIN MENU, another level:
  its briefing shows, then the game is back at the main menu instead of the fall.
- **Root cause (both frontends):** the fall's pause menu (`menu::PauseMenu fallPause`,
  mdk_3ds/src/menu_screens_3ds.cpp:291, mdk_linux/src/menu_screens.cpp:246, added with upstream
  75ec50e2) is a local of the screens loop and outlives the fall. Its "Main menu" item
  (`PauseMenu::act`, mdk_core/src/game/pause_menu.cpp:75) sets the answer `Menu` and leaves the
  menu open, as the C# does -- but the C# makes a new PauseMenu with each FallScreen. Here the
  next fall's first frame found `fallPause.open()` still true, took the `update` path
  (menu_screens_3ds.cpp:454) and got the stale `Menu` back: straight to the main menu.
  `PauseMenu::show` (which clears the answer) was never reached, because the menu was "open".
- **Fix:** `openFall` (the C#'s new FallScreen) starts a new `fallPause` before `fall->open`, in
  both frontends. Nothing is configured on that menu elsewhere, so the fresh one is the same as
  the first.
- **Test:** `fall_frontend_test.sh` case 2b (Linux, headless): new game, the fall, Esc, Main
  menu, new game again -- the second fall must be the run's last flow line, with two falls and
  two main menus. Without the fix: FAIL (3 main menus, ends at the menu); with it: PASS. Case 0
  reads both frontends' `openFall` for the reset before `fall->open` (the 3DS's cannot run on a
  host); a mutant without the 3DS line fails it.
- **Evidence:** Linux build 0 warnings; `make -C tests/scripts test` rc 0 (`PASS FallFrontend`,
  `PASS MenuFrontend`, `PASS Main3dsFlow (22 checks, 64 arms, 24 probes)`, tick1 all cases
  match); `tests/formats` 200670 checks, 0 failures; `tools/check.sh` ALL GATES PASSED
  (gates_smdh SKIP, no .cia); 3DS build rc 0, 0 compiler warnings. An independent read-only
  review agreed on the cause and found no defect in the fix. Not run in Mandarine or on a
  console: the defect is in both frontends' shared shape and is reproduced and pinned on the
  Linux frontend.
- **Other ways to the main menu, checked for the same stale state:** the 3DS level's START menu
  (`EnhancedMenu`, closed with `menu.setOpen(false)` on Menu, statistics and the next fall;
  `pauseOptions` and the cheats page cannot be open when MAIN MENU is chosen); the Linux level's
  pause menu (reset at the level's end, main.cpp:3091); death and game-finished (the 3DS does
  not close the START menu there, but the simulation is paused while it is open, so neither can
  happen with it open); the fall's own game over (the pause menu is closed then). None has the
  defect.
- **Found, not fixed:** the fall pause menu's OPTIONS page is never given the settings
  (nor the host, the fonts or the print: `items()` is set up for the level's pause menus only),
  so on its pages the setting rows have blank labels and change nothing, on both frontends.
  Pre-existing since 75ec50e2; fixed in the next entry, its own commit.
- **Commit:** this one (branch fix/fall-pause-main-menu, from test/3ds-combined-11-26).

### The fall's pause menu's OPTIONS pages were blank and inert (2026-11-27, fix/fall-pause-main-menu)
- **What:** the fall's pause menu (both frontends) now gives its items the main menu's fonts,
  `Host::Console`, the front's settings and the print line before it shows (the level pause
  menus' wiring: mdk_linux/src/main.cpp ~2114, mdk_3ds/src/main_3ds.cpp ~1673). A change on its
  options pages goes through `fallApplied`: saved as the main menu's are (`applied`: Linux
  `saveSettings`, 3DS `front->save` = `saveConfigNow`) and applied at once to the fall's own
  mixer (`applyAudio`), as the level's are to the level's.
- **Why:** before, `fallPause.items()` was never set up: no settings, so every setting row's label
  was empty and a step did nothing; no host, so the pages were the desktop oracle's; no print,
  so nothing reached the log. The C# PauseMenu (75ec50e2) is made over the Ui, with its
  settings and fonts.
- **Test:** `fall_frontend_test.sh` case 2c (Linux, headless): in the fall, Esc, Options, Audio,
  Left -- the log has "Menu: Resume | Options | Main menu | Quit", "Menu: Graphics | Audio |
  Game | Back" and the labelled volumes, and the run's own settings.cfg has master_volume=70.
  Against the binary without this change: FAIL (4 checks: no lines, the file kept 80); with it:
  PASS. Case 0's second check reads both frontends for `fallPause.items()` and the four setters
  in the 12 lines before the fall's `fallPause.show();`; a mutant without any one of them (3DS)
  or without the setSettings (Linux) fails it.
- **Not like the C#:** the options page's song (`_ui.Play(_song, Bus.Music)`) is not played in
  the fall, as it is not in the level's pause menu on this port.
- **Evidence:** Linux build 0 warnings; `make -C tests/scripts test` rc 0 (`PASS FallFrontend`
  with 2c, `PASS MenuFrontend`, `PASS Main3dsFlow (22 checks, 64 arms, 24 probes)`, tick1 all
  cases match); `tests/formats` 200670 checks, 0 failures; `tools/check.sh` ALL GATES PASSED
  (gates_smdh SKIP, no .cia); 3DS build rc 0 (menu_screens_3ds.cpp recompiled), 0 compiler
  warnings. An independent read-only review found no defect (the fall's mixer lives whenever
  `fallApplied` can run; the 3DS `front->save` is `saveConfigNow`, the level's saver). Not run
  in Mandarine or on a console: the 3DS side is pinned by the source check only.
- **Commit:** this one.
### The Old 3DS "menu-exit hang" of 2026-11-26: not a menu exit; one run end for every frame loop
- **Asked:** root-cause the hard hang of `old3ds-lan167` (no ping, no ARP, UDP `cmd reboot`
  not consumed, physical power needed), on the hypothesis that quitting from the MAIN MENU
  tears down with the menu's slide reads or music worker live.
- **The session named as the hang is not one.** `sd-pull-1851/mdk.prev2.log` line 606 (the
  only session on the card without `--- session end ---`) is the `L5a` cycle of
  `throwaway/overnight-smoke-hw` at 09446445 (pushed ~08:17; built after 09446445 08:09 and
  before ca63e48e's GOD=1 at 08:34; `.git/worktrees/overnight-smoke-hw/hw-logs/L5a-cap.out`).
  Kurt died at frame 2279, the menu came up, its slides loaded at frame 2698 -- and that
  harness never asks its deadline outside the level loop (`harnessAutoquitDue` is called only
  in main_3ds.cpp's level loop on every 11-26 throwaway carrying the 7d86f347 port:
  overnight-smoke, decal-zfight, combined, hd-bubble-base, mip-root, second-core-hw2;
  `harness/3ds-profiling` and `fix/3ds-hd-only` do ask it in the menus and the stream). The
  game sat in the menu: hw_cycle `TIMEOUT ... consecutive failed pulls=0`, "HTTP answers but no
  new session end", and the next push (08:36) was received by the stub. The console was alive.
- **A quit from the main menu was run on the appliance and was clean.** `throwaway/death-menu-hw`
  14bd3a01 (which added the menus' autoquit), cycle A 12:15-12:28
  (`.git/worktrees/death-menu-hw/hw-logs/A.session.log`): three deaths, the menu each time, the
  last visit `menu: slides loaded at frame 4756 (8 loaded)` with MAINSONG on the worker, then
  `exiting after 14258 frames ... harness autoquit`, `--- session end ---`, FRESH, and the next
  lanes' cycles (12:32-13:21) ran normally.
- **The real hard hang** began during `decal-zfight`'s `after-shot.3dsx` cycle (pushed 13:22,
  push returned after 367 s, `hw-after-shot.cycle.txt`: 48 consecutive failed pulls from the
  start of the poll; ARP-dead by 13:46, `bullet-cam/hw-logs/hw-shot2.cycle.txt`). That run
  quit from INSIDE level 7, not from a menu, and its log on the card (sd-pull-1851 `mdk.log`,
  5th session) is complete: `exiting after 4360 frames (5381 steps): harness autoquit`,
  `--- session end ---`. HTTP had stopped answering while the game was still running; the ATM
  `screenshot` requests sent mid-run came back "not committed within 30s" then "artifacts.txt
  timed out" (`shots-after-{1,2,3}.json`). The overnight `restore-strips` wedge (~02:46,
  WORK_LEDGER "the appliance stopped answering after the screenshot run") has the same shape:
  mid-run ATM screenshot sets "not committed", then :8080 and :17491 dead. Ranked candidates:
  (1) ATM/Rosalina's live capture path (`RosalinaMenu_CaptureScreenshotSet`, netload_stub
  `sysmodules/rosalina/source/menus.c`) under a running MDK -- firmware, outside this repo;
  (2) something in the run itself that kills the network sysmodules mid-run. Not proven:
  no ATM log or crash dump from 13:30 has been read (both are on the card).
- **Teardown audit (this tree and 09446445), no defect found:** every thread is joined before
  exit (the streaming worker, or on 09446445 the log writer, the HD reader and the audio worker),
  `ndspExit` runs on every open, the render targets' deletes and `C3D_Fini` wait for the GPU
  queue (citro3d's `C3D_RenderTargetDelete` disassembled: `gxCmdQueueWait(-1)`), romfs is
  released after its readers. An independent read-only review agent reached the same verdict.
- **What was fixed** (the defect class behind the stranded session): the run's own end was a
  field per loop (`FrontScreens3ds::frameBudget`, `Stream3dsFrontend::frameBudget`) and a
  harness's deadline one call in the level loop. `platform/run_end_3ds.{h,cpp}`'s
  `runEnded3ds(frame, &reason)` is now the one check the level loop, the front screens and the
  stream all make; a harness adds its deadline there (`throwaway/menu-exit-hw` d4c41824 does).
  `--frames` behaves as before (same position, reason, teardown).
  `tests/scripts/run_end_test.sh` fails any `aptMainLoop()` frame loop in `mdk_3ds/src` without
  the call and any per-loop `frameBudget` copy, and proves both on seeded copies of the tree
  (against the unfixed tree it reports 8 failures).
- **Evidence:**
  - Linux build (RelWithDebInfo): 0 warnings. 3DS player build (`make -C mdk_3ds`): 0 warnings.
  - `make -C tests/scripts test`: exit 0, 1004 PASS, 0 FAIL, 4 SKIP (frame-gate oracle arms);
    RunEnd 3/3. `make -C tests/formats`: 200,670 checks, 0 failures. `tools/check.sh` (with
    `MDK_DATA_DIR`): ALL GATES PASSED (gates_smdh SKIP, no .cia).
  - Mandarine r1.2.1 (md5 0d2adab6), `DISPLAY=:99`, `emurun.sh --secs 150`, the only MDK
    instance (a perfect_dark instance was up). Menu-only boot, `AUTOQUIT=60`:
    - fixed (`fixed-menu60.3dsx`, md5 44e7d073): splash, MAINSONG, slides loaded at frame 724,
      `audio: dsp close`, `exiting after 3477 frames (0 steps): harness autoquit`,
      `reader: at stop`, `--- session end ---`;
    - unfixed (`throwaway/combined-hw` 33b97b0a, `unfixed-menu60.3dsx`, md5 efb1221d): slides
      loaded at frame 723, then 14 ten-second worker summaries in the menu and no exit -- the
      L5a stranding reproduced. The emulator does not hang on either.
- **Hardware: NOT RUN** (owner away; nobody can power-cycle the appliance). Payloads ready in
  `.git/worktrees/menu-exit/hw-logs/`: `fixed-menu60.3dsx` (autoquit from the main menu after
  the slides load) and `fixed-L5-death-menu120.3dsx` (the L5a scene: LEVEL=5, HDROMFS, the
  L5a toggles, no god; Kurt's death, the menu, autoquit there at 120 s). `unfixed-menu60.3dsx`
  is kept for the emulator only: on the console it would sit in the menu until a UDP reboot.
  Before any of them: pull `/luma/atm/atm.log` and `/luma/dumps/arm11/` for 13:2x-13:4x.
- **Commit:** 1fde4fbd (the fix and its test); this entry.

## 2026-11-27 -- test/3ds-combined-11-26 (ff13fd11) merged into fix/opcodes-parity
- **What:** the combined line's ride-end ordering (fix/l4-ride-end-depth), the fall's pause menu
  and the run-end fix merged into the opcode branch. Conflicts resolved keeping both intents:
  `LevelView::draw(ArenaLayer, box, eye, margin, frames)` -- the ride end's back/cover marks
  and opcode 133's per-batch frame are independent fields of the same MeshDraw; `ArenaViews::draw`
  passes the frames on all three layers; both frontends set the frames pointer, then make the
  ride end's `arenaViews.draw(*frameDrawn, cameraArena, eye, separation)` call; both host tests
  (`LevelViewMarksTheLayers`, `LevelViewDrawsTheScriptsTextureFrame`) kept, the seam stub
  records frames and back/cover counts; the ledger is the union of both sides.
- **Ropes in the ride-end ordering:** `RopeView::draw` takes the frame's `layeredBack` and queues
  the rope of an object in that arena `back` (`MeshDraw::back`; the same buckets
  `mdk_render_set_back` routes to), so the pendulum's rope and the dog's tethers go under the
  camera arena's cover with their arena. Ropes are never `cover` and never make a frame layered
  on their own.
- **Found by the resolution's review (a gap on the combined line, not made by the merge):** the
  objects of the `back` arena are not actually queued `back`. The frontends switch
  `mdk_render_set_back` on around `ObjectView::addObject`, but that only fills the object
  stream; `ObjectDraw::draw` submits it later, after the flag is off, and sets no `back`. Fixed
  in the next commit on this branch (kept separate from the merge so it can be judged alone).
- **Checks:** Linux build 0 warnings; `make -C tests/scripts test` exit 0 (1014 PASS, 0 FAIL,
  ArenaCover pass, the seven opcode goldens pass); `make -C tests/formats` 200692 checks, 0
  failures; `tools/check.sh` all gates pass (smdh skipped); `make -C mdk_3ds` 0 compiler
  warnings. Linux frames of the pendulum (OLYM_6 f330), the dog (MUSE_5 f120) and the comm
  screen (DANT_5 scope f110) are pixel-identical to the pre-merge captures (those spots draw
  one arena or nothing layered). An independent read-only review of the resolution found no
  lost or duplicated code and no caller of an old signature.
- **Not verified:** no layered frame with a rope in the other arena was looked at (no retail
  rope sits at a two-arena doorway that was found); no hardware, no Mandarine.


### The ride end's `back` arena: its objects are now actually queued `back` (fix/opcodes-parity)
- **What was wrong (on the combined line since eaef0d79):** both frontends switched
  `mdk_render_set_back` on around `ObjectView::addObject` for the objects of the arena
  `ArenaViews::draw` drew `back`. `addObject` only fills the object stream; `ObjectDraw::draw`
  submits it after the loop, when the flag is off again, and it set no `MeshDraw::back`. So the
  other arena's objects were drawn in the ordinary buckets, not under its glass with it as the
  ride-end entry says, and the ropes made `back` by the merge would have been out of step with
  their objects.
- **What:** `ObjectStream::back` (the frontend sets it per object, where it called
  `mdk_render_set_back`; cleared at reset and after the loop), copied into each
  `ObjectStreamDraw::back` by `addObject`, and `ObjectDraw::draw` sets `MeshDraw::back` from it.
  The ridden board, the strike's subject and the sniper rounds are added after the loop, unmarked,
  as before. `mdk_render_set_back` stays in the render API (unused by the frontends now).
- **Evidence:** a scratch build counting the `back` draws the Vulkan backend receives (not
  committed): at the ride end (`--level=4 --arena=CMEAT_1 --at=62.35,2582.81,-392.90,90`,
  60 frames) 2706 non-identity-world (object) draws arrive `back` with this fix, and by
  construction none did before (the only path was the renderer flag, off when the stream is
  submitted). The ride end's frames 60 and 120 at 320x240 are pixel-identical before and after
  (no MEAT_3 object is in view there), and `ArenaCover` still passes; no frame where the change
  shows was found or looked at.
- **Checks:** Linux build 0 warnings; `make -C tests/scripts test` exit 0 (1014 PASS);
  `make -C tests/formats` 200692 checks, 0 failures; `tools/check.sh` all gates pass (smdh
  skipped); `make -C mdk_3ds` 0 compiler warnings.
- **Not verified:** no hardware, no Mandarine; no host test pins the stream's `back` (ObjectDraw
  is not linked by either host suite).

## 2026-11-27 -- every sound effect placed in the DSP arena at level load; core 0 decodes and copies none in play (branch perf/3ds-sfx-core1)

- **What:** docs/3DS_ARCHITECTURE.md 2 gave core 1 "feeding sound-effect samples to their
  buffer", and the second-core inventory (c95310c9) left `SoundBank::get`'s first-play decode
  and the DSP arena copy (`arenaGet`) on core 0. Option A of the brief: the effects are
  level-resident. `audioDspPlaceEffects` (after `audioDspOpen`, behind the loading screen; also
  when the fall and the stream screen open) decodes every `SoundBank::effectNames` sound,
  copies it into the 2 MiB arena (PCM8 where the low bytes are zero, else PCM16, as before),
  marks the entry resident (never evicted; matched by name, or by its Sound for the fall's and
  the stream's unnamed `#<address>` voices) and drops the bank's int16 copy
  (`SoundBank::dropSamples`: the Entry stays, the name is pinned so the budget cannot evict it).
  The first-play copy is kept only as a counted fallback ("IN PLAY" in `audio: dsp close`).
  No worker change, no new thread, no per-model code; the DSP still mixes ndsp 0-7.
- **Why A, from measurement** (`tick1 sfxset <level>`, retail data; arena = the bytes
  audio_dsp_3ds stores, 32-byte aligned; decoded = the int16 store):

  | level | effects | arena bytes | % of 2 MiB | int16 decoded |
  |---|---|---|---|---|
  | 3 | 78 | 1,435,360 | 68% | 2,757,206 |
  | 4 | 81 | 1,280,096 | 61% | 2,406,222 |
  | 5 | 80 | 1,188,512 | 57% | 2,263,492 |
  | 6 | 80 | 1,214,624 | 58% | 2,315,572 |
  | 7 | 79 | 1,137,696 | 54% | 2,161,762 |
  | 8 | 74 | 1,206,272 | 58% | 2,288,136 |
  | fall | 23 | 1,063,680 | 51% | 1,317,574 |

  Every set fits with >= 650 KB to spare, none comes from the streamed LEVELnO.SNI (0 demand
  reads), and the load cost measured 0.24 s (below), so B (a worker job class with a ready flag
  and a late-play rule) buys nothing A does not. The music-flagged entries `effectNames` leaves
  out: no retail CMI spells one outside its arena music table (sfxset's second line, all six
  levels), so none is expected on the effects bus; the level-end line would count one.
- **Hardware** (old3ds-lan167, CFGU model 0, 268 MHz, L2 none, stereo on, 30 fps cap, the
  owner's toggles with HD on, no HD RomFS; `hw_cycle.sh --profile`, both FRESH, push verified).
  Route: level 7, `AT=100,2320,-60,90 ARENA=DANT_5 GOD=1 FIXED=1 AUTOQUIT=150`, walk forward
  820-2600 with two turns and a shot every 60 frames from 800 to 2480 (29 shots). `RIDE=XE` was
  in the build line but the `throwaway/combined-hw` harness does not wire it, so Kurt walked
  and fired rather than rode the bomber: 23 distinct effects first-played. Baseline =
  `throwaway/sfx-core1-base-hw` 80618d01 (combined-hw + the instrumentation commit only);
  change = `throwaway/sfx-core1-hw` 0d0c16e2 (combined-hw + this branch's code). One run each.

  | measure | baseline | change |
  |---|---|---|
  | effects decoded on core 0 during play | 23 (241,581 samples) | **0** |
  | arena copies on core 0 during play | 23, 21.0 ms (slowest 2.31 ms) | **0** |
  | decode time on core 0 during play | ~21 ms (est.: 88.8 ns/sample, from the change's load decode) | 0 |
  | effect samples held in the main heap during play | 483 KB and growing with play | 0 B |
  | placement at load | -- | 79 of 79, 1,137,696 B; decode 96.0 ms + copy 73.3 ms, 237.5 ms in all |
  | level load (`level: loaded in`) | 10,264 ms | 10,425 ms (+161 ms) |
  | frame period mean / p95 / p99 | 34.174 / <=34.9 / <=64.1 ms | 34.190 / <=34.9 / <=63.8 ms |
  | frames over 33.3 ms (of ~4,388) | 2,571 | 2,572 |
  | worker busy, steady 10 s windows | 6-8% (music 5.7-7.3%) | 6-8% (music 5.7-6.6%) |
  | music underruns / DSP dropped frames | 0 / 0 | 0 / 0 |
  | main heap at the loop (used / free) | 23,295,744 / 1,816,800 | 23,312,328 / 1,923,096 |

  Logs: `.git/worktrees/sfx-core1/hw-logs/` (`base-L7.log`, `new-L7.log` -- the latter holds
  both sessions; `s-base.txt` / `s-new.txt` are the two cut apart).
- **A run that did not measure:** `FALL=3` (to time the fall's and level 3's placement) is not
  wired on this harness either: the build booted to the main menu, never autoquit, and the
  cycle timed out after 900 s. The console was left running MDK's menu, so a UDP `cmd reboot`
  was sent at 01:57:56 (boot_count 788 -> 789, confirmed) to give it back to netload for the
  next lock holder. No screenshots were requested.
- **Checks:** Linux build 0 warnings; `make -C tests/scripts test` rc 0 (L3_audio_meta and
  L3_audio_mix PASS: no sample byte moved); `tests/formats` 200,670 checks, 0 failures;
  `tools/check.sh` ALL GATES PASSED; 3DS release build (clean) 0 warnings. Independent
  read-only review: a dropped sound could be evicted by the budget and its arena entry then
  matched by a reused pointer (fixed: `dropSamples` pins, pointer matching only for `#` names);
  the stream screen also played effects (now placed too); log arithmetic nits fixed.
- **Not verified:** the fall's and the stream screen's placement on hardware (host sizes only);
  level 3's placement time (the largest set, 1.44 MB: ~0.3 s by the level-7 rate); the other
  five levels on hardware; a heavier fight (the bomber ride); the owner's New 3DS; Mandarine
  (not run); HOME/sleep (no lifecycle change).
- **Commits:** fe00876a (instrumentation, `tick1 sfxset`), 358597f0 (the placement), this entry.

## 2026-11-27 -- test/3ds-combined-11-26 (6c5b3bcb, perf/3ds-sfx-core1) merged into fix/opcodes-parity
- **What:** the combined line's new tip (sound effects placed in the DSP arena at level load)
  merged after the ff13fd11 merge and the object `back` fix, so the coordinator's merge of this
  branch is clean. Only the ledger conflicted (union); `main_3ds.cpp` and `tick1.cpp` merged
  without conflict (their sfx-set dump and audio calls beside this branch's rope draw and
  hazards tokens).
- **Checks:** Linux build 0 warnings; `make -C tests/scripts test` exit 0 (1014 PASS, ArenaCover
  and the eight opcode goldens pass); `make -C tests/formats` 200692 checks, 0 failures;
  `tools/check.sh` all gates pass (smdh skipped); `make -C mdk_3ds` 0 compiler warnings.
## 2026-11-27 -- the heap after a death's reload (branch fix/3ds-heap-growth)

### What grew per reload: nothing in use; the heap's top, from fragmentation
- **The report:** on the Old 3DS, in the death-menu flow (die, main menu, Continue or a save, the level again), `mem[level-teardown]` did not come back to the previous level's figure: `used` 619,800 -> 632,432 -> 640,176 bytes (+12.6 KB, +7.7 KB) and the in-play `arena` 26.74 -> 27.59 -> 30.23 MiB (`throwaway/death-menu-hw` 14bd3a01 on `old3ds-lan167`, 2026-11-26, three teardowns: L7, L7 again with the first death in the scope, then L3 from a save).
- **Measured, in-use bytes -- not a leak:**
  - Mandarine, LEVEL3 death loop (`throwaway/heap-growth-hw`: `throwaway/combined-hw` + the death-menu walk, `KILLAT=240`, Continue at every menu visit, `TOGGLES=enableLighting=0`, no HD pack in the lane), 15 deaths with the scope entered in every level: `used` after each teardown 618,560 (x5) then 618,672 (x10). With the scope only in the second level: 589,904, then 618,560 -- the +28.6 KB is the scope's first use, once. Two runs, the same one-time +112 bytes at the sixth teardown. 0 bytes a reload after that.
  - The two hardware steps were each a first (the first sniper death; the first LEVEL3 after LEVEL7), not a rate.
  - Linux host (shared core), `--die --die-every-level --sniper`, under an LD_PRELOAD allocation census keyed by call stack (frame pointers, scratchpad tool, not in the tree): every stack in the game's code flat over 27 reloads; the only stacks that move are lavapipe's (+1.2-1.7 KB, then flat).
- **Measured, the heap's top -- fragmentation, a one-time 5.5 MiB step:** the in-play `arena` (newlib's sbrk top, the figure the 34.3 MiB Old 3DS cap applies to) was 25.18 MiB on the first load and 30.69 MiB on every reload after it (Mandarine, 15 deaths), with `used` the same. A heap map (`HEAPMAP=1` on the throwaway: newlib's `_malloc_r` family and `operator new` wrapped, the live blocks by address and caller) after a teardown: 1,544 blocks, ~605 KB, of which 258 blocks (~280 KB) sat between 4 and 24 MiB, i.e. among the level's own data:
  - ~250 from `FontView::load` -- the START menu's two `static mdk::FontView`s (main_3ds.cpp); each level's load copies a Font into them (`font_ = font`, a vector per glyph), and the first level's load put those vectors wherever the heap had room, in the middle of the level. They outlived the level; every later load had to place its large blocks around them.
  - 8 renderer-lifetime vectors that first grew during the level: the texture slot table (512 x 224 bytes = 114,688 at +22.6 MiB), a draw-queue bucket (10,240), the canvas vertices (12,288), the prepared draws (8,400), the creation log (4,096) and three small ones.
- **Fix:**
  - main_3ds.cpp: the two FontViews are the level's (heap, `unique_ptr` in the level block), freed with it; the static options page's MenuItems font pointers are cleared at the teardown (`setFonts(nullptr, nullptr)`; its `textWidth` already answers 0 for none).
  - 02_lifecycle.inc: the renderer's run-long tables reserved at creation, at about twice LEVEL3's measured capacities (textures 1024, creation log 1024, palettes 16, prepared 256, canvas quads 256 / vertices 1024, inset draws 16, pack queue 64, draw queue 256 solid / 64 each other pass; `DrawQueue::reserve`, new). `hdQueue` is not reserved: 04_streams.inc swaps a new vector in.
- **After (Mandarine, the same loop, 15 deaths each):**
  - Fonts only: `used` after teardown 464,848, then 465,000 / 465,112 flat; 8 blocks above 4 MiB; in-play `arena` 25.15 MiB on the first load, 28.99 MiB on every reload.
  - Fonts + tables: `used` after teardown 681,552, 681,712, then 681,824 flat; 1 block (132 bytes) above 4 MiB; the top at a teardown 7.72 MiB (was 22.68); in-play `arena` 25.58 MiB on the first load, **25.58-25.71 MiB on every reload** (was 30.69).
  - Per reload: in-use 0 bytes before and after; the heap's top in play **-4.98 MiB** on every reload after the first. Cost: +63 KB held for the run (681.8 vs 618.7 KB) and +0.40 MiB on the first load's top.
- **Test:** `tests/scripts/death_reload_test.sh` (in `make -C tests/scripts test`): the Linux frontend headless, LEVEL3, `--die --die-every-level --sniper` (`--die-every-level` is new, a test aid like `--event-every-level`), an Accept every 0.5 s so each menu visit takes Continue, 5400 frames (15 deaths). It fails when the floor of the heap in use after the teardowns rises more than 16 KB from teardowns 3-6 to the last four (floors, because a teardown can catch a worker's in-flight read: 1-3 MB spikes that are gone by the next), or the fds or the renderer log move. Clean runs: +4.4, +5.4, +6.1 KB alone, +1.0 KB inside the full suite. Non-vacuity: a 4 KB-a-reload leak injected into the Linux frontend rose 41 KB over 9 reloads and failed. It guards in-use bytes only; the fragmentation above is the console allocator's layout and is measured in Mandarine / on the console.
- **Evidence:** Linux build 0 warnings; `make -C tests/scripts test` rc 0; `make -C tests/formats` 200,670 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (gates_smdh SKIP); 3DS build of this branch 0 warnings. Emulator: Mandarine r1.2.1 md5 0d2adab6, `DISPLAY=:99`, `mdk_3ds/tools/emurun.sh`, mono, one MDK instance (a perfect_dark instance was also running); guest logs kept in `/tmp/kilo/heap-growth/emu-{before,census,heapmap,after,after2}-mdk.log`. An independent read-only review found no lifetime defect in the font change; its findings (the wasted `hdQueue` reserve, the press schedule's clock, the test's scope note, the INT/TERM trap) were fixed.
- **Not verified:**
  - Nothing on the console for the fix: the appliance lock was held by other agents' campaigns all night. The emulator's heap is bigger (96 MiB cap) but the allocator is the same newlib in the same binary; the console's figures are not measured. Payloads for that A/B are built (`/tmp/kilo/heap-growth/hw-payload{,-after}.3dsx`: `AUTOQUIT=480 LEVEL=3 KILLAT=240 KILLSNIPE=-1`, Continue at every visit, the owner's SD config).
  - Only LEVEL3 was measured. A level that needs more than the reserved table sizes grows a table mid-level once (a pin, as before, but once).
  - With HD on (the owner's config), the HD copies table (`hdCopies`, `hdByPath`: one entry per HD file ever seen, never pruned) grows mid-level per new file: bounded by the pack's file count, and a fragmentation source of the same kind; not measured (the emulator lane has no HD pack).
- **Commit:** this one.
## 2026-11-27 -- the "L7 regression" on the combined tip: mostly a longer route; the real cost is the upstream object order and the pose blend (branch perf/3ds-l7-regression)

- **What:** the combined tip had 481 frames over 33.3 ms on the L7 door walk against 211 for the
  11-26 HD-window build (perf/3ds-hd-bubble's ledger, 2026-11-27). Bisected over the first-parent
  merges on the appliance with one route and one instrument for every build: each payload is that
  commit + throwaway/combined-hw 25180768's harness + a 5-second window of the frame's spans
  (sim, with the runtime and Kurt inside it; GPU wait at frame begin; object pass; effects; frame
  end; whole CPU frame). Branches throwaway/l7-{base,mid,bisect,tip}; logs
  `.git/mdk-review/l7-view-logs/{base,mid,pres,tip}-L7.log`.
- **Conditions:** old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, HD on, PROFILE OG,
  `AUTOQUIT=244 LEVEL=7 HDROMFS=1 GOD=1 NOCLIP=1 PROFILE=1 ROUTE_START=8 HDIMPORTS=2` and the
  hd-bubble campaign's L7 waypoint route (DANT_1 ... DANT_4 ... DANT_1, turbo out, walk back).
  One run per build, every run FRESH.
- **The 211 was a shorter run, not a faster build.** The 11-26 runs were built with a route
  10 s shorter (autoquit 234 s against 244 s; the waypoint times are identical), and the extra
  10 s are spent idle in a scene that runs at the 60/30 Hz edge (CPU 17.2 ms a frame, 5-9 frames
  over 33.3 ms in every 5 s). On the same route the parent of the merges measures 438, not 211.
  The L8 "improvement" (1,745 against 2,243) is the same artefact the other way: the two L8
  routes differ in length (11,938 against 14,040 steps).
- **Same route, whole run** (frames over 33.3 ms / mean ms / 2-vblank frames):
  - e7dcd1a9 (perf/3ds-hd-bubble, the merges' parent): 438 / 18.19 / 946
  - 49db95d9 (+ fix/upstream-gameplay): 471 / 18.26 / 993
  - c5221a5b (+ fix/upstream-presentation): 504 / 18.32 / 1,024
  - 92011514 (the tip: + decals, bullet cams, load bar, review fixes, ride-end depth): 478 / 18.36 / 1,046
  - Run-to-run noise: the steady 150 s tail alone varies 172-205 over-33 frames between builds
    whose spans there are equal, so differences under ~30 frames are not a measurement.
- **Where the real cost is** (per-frame ms, same windows):
  - **fix/upstream-gameplay, 615be6d4 (upstream d14ed0b5, objects run newest first, per arena):**
    the 5 s Kurt spends in CDANT_3 by the DANT_3 door: script runtime 4.3 ms a frame on the
    parent, 6.1 (gameplay) / 6.5 (presentation) / sim 8.4 (tip); frames over 33.3 ms in that
    window 16 -> 43 / 48 / 52; the DANT_3->CDANT_3 crossing 8 -> 30 / 31 / 37. Host route probe
    (the same waypoints through ScriptRuntime::update, callgrind): 3eb94e4c -> 615be6d4 raises
    the runtime there from 18.5 to 30-34 us a tick, and the scripts call touchDamage 780 times
    in the first 76 s against 152 (worldBounds/poseBounds of every same-arena object per call,
    mdk_core/src/scripts/hazards.cpp:103-111). The objects now run in the original's order and
    their scripts take the original's paths -- the fix's purpose (LEVEL7 DANT_6's cannon); the
    cost is the game's, not a defect of the port.
  - **fix/upstream-presentation, 07297dd3 (upstream ae746b5d, poses between their frames):**
    the object pass in the steady DANT_4 scene 3.33 -> 3.66 ms a frame (ObjectView::addObject's
    per-vertex lerp, mdk_core/src/game/object_view.cpp:465-483). It is absorbed by the vsync
    wait there: frames over 33.3 ms in the tail 184 (parent) / 205 / 172 (tip), within noise.
  - Decals, bullet cams, load bar, ride-end depth: nothing measurable (GPU command words per
    frame unchanged, 7,224 vs 7,225; object pass and frame end equal within 0.1 ms).
- **Not fixed (no measured gain):** passing alpha 1 to the 3DS object poses would give back the
  0.32 ms of the object pass but no frames on this route; the d14ed0b5 cost is gameplay
  fidelity. Candidate for a separate, measured branch: a per-tick cache of the objects' world
  bounds in touchDamage (exact, so it keeps the oracle's hit set) -- not attempted under the
  gameplay gate tonight.
- **Recommendation:** no blocker for the merge to main from this measure; re-base the
  door-walk A/Bs on one route file so two campaigns cannot differ in length again.
- **Commit:** this one (ledger only; no code changed).
## 2026-11-27 -- doorway hitches: the bubble's second hop, hints built in order, the next arena's objects warmed (branch perf/3ds-view-prebuild)

- **Cause per doorway** (combined tip 92011514 + harness, Old 3DS, from the logs and a 5 s / slow-frame
  span instrument; they do NOT share one cause):
  - **L4 CMEAT_5 -> MEAT_5 (337 ms):** MEAT_5's view finished synchronously (148 build steps;
    host probe: 1,251 triangles, almost all of it the depth layers' per-plane overlap tests).
    The bubble named only arenas through the current arena's doorways, so MEAT_5 (past the
    31-unit CMEAT_5) became a hint only once Kurt was in the connector, and ArenaViews::sync
    only ever built hints[0].
  - **L7 CDANT_3 -> DANT_4 (100 ms) and CDANT_1 -> DANT_2 (60 ms):** no view build (DANT_4/DANT_2
    were ready). Main-thread reads of the next arena's object textures, "not yet asked for":
    SW_HBOMB, LOCK, XBN_BOMB (63 ms); SW_DUMBX, SW_DUMMY, LOCK (59 ms). The object warm covered
    only the current and second arena, and the second is the arena Kurt LEFT.
  - **L8 CGUNT_1 -> GUNT_2 (202 ms):** the same, five reads (XD1_DRON and four pickups, 98 ms),
    plus first-use work that stays (below).
- **What:**
  - `ScriptRuntime::doorBubbleArenas`: a second hop -- arenas through a first-hop arena's own
    doorways whose box is within the radius, ranked after the first hop, read from the DTI
    (no runtime cache built, no script state touched).
  - `ArenaViews::sync`: hints built in the bubble's order, one at a time (the first with no
    view, once every hint before it is ready), not hints[0] only.
  - main: the object warm covers the bubble's hints, one hint a frame (nearest unfinished);
    a palette release keeps the warm cursors of arenas a view protects.
  - Review (independent agent): one hint build in flight, not three; hint warm one a frame, not
    all every frame; warm cursors tied to a view, not to hint status (a viewless hint's palette
    is not protected); comments. Fixed before the hardware runs below.
- **Hardware** (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, HD on, PROFILE OG;
  `HDROMFS=1 GOD=1 NOCLIP=1 PROFILE=1 ROUTE_START=8 HDIMPORTS=2`, the hd-bubble campaign's routes:
  L4 turbo-first from MEAT_6 `AT=-126,13440,-1989,270 ARENA=MEAT_6`, L7/L8 door walks; one run
  each, all FRESH; before = the tip + harness, after = this branch + the same harness; logs
  `.git/mdk-review/l7-view-logs/{tip,vp}-L{4,7,8}.log`). Doorway max frame ms, before -> after:
  - **L4:** CMEAT_5->MEAT_5 (first, turbo) **336.9 -> 84.5**, no synchronous finish (MEAT_5 is
    built while Kurt is still in MEAT_6); MEAT_6->CMEAT_5 38.1 -> 20.2; later passes 37.0 ->
    33.9 at most. Whole run over 33.3 ms 10 -> 17, mean 17.22 -> 17.20 ms.
  - **L7:** CDANT_3->DANT_4 **100.2 -> 46.5**; CDANT_1->DANT_2 59.5 -> 65.1; DANT_1->CDANT_1
    41.0 -> 42.0; CDANT_2->DANT_3 41.5 -> 40.1; DANT_3->CDANT_3 38.0 -> 38.6; DANT_4->CDANT_3
    43.4 -> 60.7 (a TRAIL effect read on the main thread, 28.9 ms -- an effect texture, seen in
    the tip's L8 run too). Main-thread reads 6 -> 1. Whole run over 33.3 ms 478 -> 482, mean
    18.36 -> 18.36.
  - **L8:** CGUNT_1->GUNT_2 **202.1 -> 97.0**; GUNT_1->CGUNT_1 48.9 -> 64.1 (that frame is the
    scripts, sim 31 ms; views and warm 0.1 ms); CGUNT_1->GUNT_1 47.3 -> 38.1; CGUNT_2->GUNT_3
    48.5 -> 48.0. Main-thread reads 7 -> 1 (TRAIL). Whole run over 33.3 ms 1,772 -> 1,778, mean
    24.62 -> 24.66.
  - **Frame cost:** views 0.05-0.19 ms and warm 0.16-0.22 ms a frame on average; the worst warm
    frame 11.1 ms (L8, at level start).
- **What is left at the doorways (not views):**
  - L4 MEAT_5's 84.5 ms: the first sunlit arena -- the shadow map's one-time native-write
    readback check (frame end 41.6 ms, 03_frame.inc), sim 10.5 ms, objects 10.7 ms.
  - L8 GUNT_2's 97 ms: the object pass's first use of the arena's models (30.7 ms) and the
    arena's scripts (sim 25.5 ms, then 36 / 22 ms the next frames). Candidates: the object
    layouts made by the warm too; the shadow check moved out of play.
  - **L4's build moved to the approach:** MEAT_5's 148 steps now run in MEAT_6 at one step a
    frame (views 2.7 ms a frame over the first 5 s window; 15 frames over 33.3 ms there against
    4). That is the measured case for the depth-layer phase on the core-1 worker (it reads
    only the arena's immutable vertices and indices); not done tonight: it needs a worker
    hand-off with cancellation and the lifecycle checks (HOME, sleep) the appliance cannot do.
- **Goal (every doorway <= ~67 ms):** met on L7 (worst 65.1); not met on L4 (84.5) or L8 (97.0),
  for the causes above.
- **Memory** (in-play minima, before -> after): L4 linear 11.14 -> 11.06 MB, main 8.01 -> 7.99 MB;
  L7 linear 8.23 -> 8.21 MB, main 8.20 -> 8.35 MB; **L8 linear 2.448 -> 2.289 MB (-159 KB)**, main
  4.79 -> 4.76 MB. No failed allocation, 0 HD waits, 0 draws without their HD copy on any run.
  A view is its arena's mesh in linear memory (20 bytes a vertex: MEAT_5 75 KB, GUNT_2 47 KB)
  plus its scene on the main heap; the hinted views' textures ride the shared cache.
- **Checks:** Linux build 0 warnings; tests/formats 200,687 checks, 0 failures (new
  ArenaViewsBuildTheFirstHintWithoutAView, fails on the parent); tests/scripts all cases match
  (new L4_bubble_second_hop, fails on the parent); tools/check.sh all gates passed; 3DS build 0
  warnings.
- **Not verified:** a capture per level; the walk-speed-first L4 route; the owner's New 3DS.
  `tests/formats/arena_view_tests.cpp` loadLevel3 keeps no MdkData alive for lazy MTO reads
  (pre-existing; the new test keeps its own).
- **Commits:** fe117e29 (code, tests) and this one (ledger).
## 2026-11-27 -- the mip glitch: the PICA200 misreads the 16 level of a non-square ETC1 texture; such a chain is sampled to 16, not 8 (branch fix/3ds-mip-nonsquare)
- **Owner's words:** a small half-size copy of the texture in the lower-left of
  the surface at a distance, gone closer; "document the failed experiments",
  drop them, fresh eyes.
- **What:**
  - `docs/MIP_GLITCH.md`: the record. Every experiment since 2026-11-25 with its
    result, what is ruled out, the answer, what is not verified.
    `docs/3DS_ARCHITECTURE.md` section 6 no longer calls the per-texture flush the
    glitch's candidate cause (it stays, as P3 hygiene; the branch's first commit,
    65af1616, with the record's first version), and section 5 states the rule.
    The same stale sentence in 04_textures.inc's comment is corrected.
  - `mdk::pica::mipLevelsSampled(etc1, width, height, levels)` (pica_matrix.h/cpp):
    a non-square ETC1 texture is sampled down to the level whose short side is 16.
    `drawRecorded`'s one write of `C3D_Tex::maxLevel` (06_draw_submit.inc) goes
    through it. Nothing else changes: no file, no pack, no per-model path; the 8
    level stays in memory, never sampled.
  - Host tests: `testTheMipChain` pins the rule (the owner's two textures, every
    non-square shape from 8 to 1024, shorter chains, squares and other formats
    left whole); `c3d_frame_test.sh` pins that the submit writes the max level
    once and through the rule.
- **Why (measured, Old 3DS appliance `old3ds-lan167`, model 0, 268 MHz):**
  - The fresh lead was the shape: both textures are tall ETC1 (256x512, 128x512).
    A standalone test program (`mdk_3ds/tools/mipprobe` on
    `throwaway/mip-nonsquare-hw`: one quad, a texture whose every tile is a colour
    naming its level and place, the target read back through the transfer engine)
    reads a quarter of the 16x32 level from the 8x16 level's tiles, at 512
    placements in linear memory (p1: 3,072 of 12,288 tests off, all of them the
    16-wide level). Mandarine reads the same program right (0 off).
  - p3-p5 (62 configurations of format, shape and max level; p2 before them): wrong at the 16 level in every tall ETC1 shape (2:1, 4:1,
    8:1) and in wide 4:1 and 8:1; right in wide 2:1 and 16:1, in square ETC1, and
    in ETC1A4, RGB565, RGBA5551, RGBA4 and RGBA8 at any shape; only when the two
    levels are blended (trilinear), or drawn one after the other with the texture
    left bound. Twelve chains wrong with their whole chain read right told to
    stop at the 16 level (p5's count: 638 tests, 0 wrong within the rule, 22 past
    it).
  - In the game, same appliance, the practice-room targets through the scope
    (harness on `throwaway/mip-nonsquare-hw`, HD from the RomFS at tier 512, the
    game's own frame readback, no ATM screenshots): edge smoothing off, without
    the fix the small bullseye is in the targets' lower-left at 24 pixels across
    and the targets smear at 16 (X1); with it, clean bullseyes at both (Y1,
    DRAWLOG: BULLSEYE bound with max level 4 of 5). The start tunnel, edge
    smoothing on: without the fix a hard-edged block on a leg of the inner arch
    in all seven captures (XA), with it a smooth leg and no other pixel changed
    (YA, C7_WALL bound with max level 3 of 4). With edge smoothing on the
    targets' glitch needs a target half the size (D512C). So it was never the New
    3DS: nobody had looked at the Old 3DS at the size where that level is used,
    and the 2026-11-25 level-colour capture that had it was read as clean.
- **Checks** (all at `nice -n 19 ionice -c2 -n7`):
  - Linux build: 0 warnings. 3DS build (`make -C mdk_3ds`, devkitARM): 0 compiler
    warnings.
  - `make -C tests/scripts test`: exit 0, 1001 PASS, 0 FAIL, 4 SKIP (the frame
    gate's oracle arms); `PASS PicaMatrix`, `PASS C3dFrame (66 checks, 167 arms
    adjudicated red, 29 probes green)`; tick1 "All cases match the oracle".
    Non-vacuity of the new host checks: four wrong rules (stop at 8, tall only,
    squares too, width only) fail 51, 24, 8 and 24 checks.
  - `make -C tests/formats`: 200,670 checks, 0 failures.
  - `tools/check.sh`: ALL GATES PASSED (gates_smdh SKIP: no .cia built).
  - Independent read-only review (two passes): no code defect; its findings (a
    test that a "last level off" rule would have passed, a loose source check,
    doc wording past the logs) are fixed here.
  - Emulator (Mandarine r1.2.1, md5 0d2adab6 verified, `DISPLAY=:99`,
    `mdk_3ds/tools/emurun.sh --secs 45`, no other MDK instance at launch), the
    play build: exit 0, boots to the main menu (`backend: PICA200 Citro3D`,
    `menu: slides loaded at frame 724`), guest log
    `.git/worktrees/mip-nonsquare/hw-logs/emu-menu.guest.log`. The emulator reads
    these levels right with or without the fix, so this is a boot check only.
- **Builds kept** (`.git/worktrees/mip-nonsquare/hw-logs/`, with a README; not
  uploaded): the play build (no harness, plain `make -C mdk_3ds`),
  `mdk-mipfix.3dsx`, md5 `c5ce4f89f0c4c305bd240ef7b8886019` (234,561,652 bytes);
  it reads HD from the SD card (the uncompressed pack). `mipprobe-owner.3dsx`,
  md5 `59cb9570467799030a68c116b48dbcc4`: the test program for the New 3DS (40
  seconds, writes `sdmc:/3ds/mipprobe/probe.log`).
- **Evidence:** `.git/worktrees/mip-nonsquare-hw/hw-logs/`: `probe-p1..p5.log`
  (hardware), `emu-probe1.log`, `emu-probe2.log`,
  `hw-{T512C,D512C,X1,Y1,XA,YA}.log` and their `cap-*/` readbacks,
  `pictures/before-after-frame950-6x.png`, `-frame800-6x.png` and
  `tunnel-before-after-frame30-5x.png`, the payloads with their `*.vars.txt`
  and md5. The harness, the readback and the test program are
  `throwaway/mip-nonsquare-hw` 0369b912 (never for main).
- **Not verified:** the owner's New 3DS with the fix. The owner reported "zero
  improvements" from the live A/B's modes 1-3 together; modes 1 and 2 agree with
  the appliance, mode 3 (max level one less) does not, since that is what cures
  here. The fix build decides it. Also not run: the pause menu's MIPMAPS toggle
  with the fix on hardware, and the wide shapes in the game (their cure is the
  test program's). The hardware A/Bs ran on the throwaway's older base (72cfb30b
  plus the harness) with this function, not on this branch's tree.
- **Commits:** 65af1616 (the record's first version), and this one.

## 2026-11-27 -- core 0 reads no texture file in play; the level's runtime-made textures measured, the font atlases made at load (branch perf/3ds-etc1-leftovers)

docs/3DS_ARCHITECTURE.md 7, step 3 (section 5), on test/3ds-combined-11-26 12118fd0 (which
already has perf/3ds-view-prebuild's object warm over the bubble's hints).

- **What:**
  - **The texture census** (`render_c3d_hd_set.h`, cold): per level `textures: census level
    load|level play` -- textures made on core 0 from indices/RGBA, their GPU bytes and core-0
    ms; packed originals imported at the boundary (ms); packed originals READ on core 0. Fall
    and stream get `fall open|fall run` / `stream open|stream run` lines (measured only, owner
    2026-11-26). `texmake:` lines name each core-0 make during the load and the play (size,
    store, canvas, mip levels, bytes; 96 a phase). `pack: MAIN-THREAD read` now says whether
    the read was queued or never asked for and the texture's creation frame, makes and
    evictions. `pack: miss` names, once a level, an in-level texture the packs do not hold
    (it would be palette-expanded on core 0).
  - **Effects warm restarts on a palette release** (main_3ds.cpp; `EffectsView::restartWarm`,
    `warmCursors`): the objects' rule from fe117e29 -- an arena not in the pair and without a
    view starts its effects warm over. Before, a finished warm never re-asked, so an arena
    re-entered after its palette was released drew its first drop/trail with a core-0 read.
  - **The font atlases are made at level load, without a mip chain**: `mdk_render_mark_canvas`
    restarts a chunked expansion already started with a chain (it was started at creation, a
    call before the canvas pin), and `mdk_render_finish_expansions` (waits for the GPU, then
    finishes every pending or deferred expansion) runs behind the loading screen before the
    bar's last step.
  - docs/3DS_ARCHITECTURE.md 5 and 7: the step's result.
- **Why:** section 2 (core 0 does no file I/O in play) and section 5 (nothing level-related
  expanded at run time, 2D art made at load, never at first show); owner rules: memory over
  texture precision, fall/stream measured only, no complexity without a measured payoff.
- **Core-0 reads before:** the hd-bubble A/B (11-26): L5 3, L6 3, L7 6, L8 7 per run -- object
  pickups/locks seen in the next arena, and effect strips. fe117e29 fixed the object half; on
  12118fd0 (base below) the effect half remained: L5 SL_MED, SL_SMA, TRAIL (MUSE_1 re-entered,
  238 ms frame), L6 TRAIL, L8 TRAIL -- every one "queued, not read yet", created the frame it
  was drawn (no warm had asked for it).
- **Goal 2, what is still made at run time** (census, Old 3DS and Mandarine): **no in-level
  arena, object or effect texture** -- `pack: miss` printed nothing on L3-L8 (L5-L8 appliance
  walks, L3/L4 Mandarine loads), and every core-0 make in play was a 1x1 flat colour (256 bytes,
  8-37 a level). At load, per level: 2 font atlases (1024x256 + 1024x128, canvas RGBA8), ~50
  small 2D pictures (heads, HUD and panels: 63x63, 140x72 ... 16-bit with a chain), 8 flat
  colours. So no new build-time pack: there is nothing in-level to convert, and the 2D art may
  stay (section 5). README and build scripts unchanged for the same reason.
- **Appliance A/B** (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, HD on from the
  RomFS, PROFILE OG; harness `AUTOQUIT HDROMFS=1 LEVEL=n GOD=1 NOCLIP=1 PROFILE=1 ROUTE=...`,
  the hd-bubble door walks recovered from the 11-26 logs (`.git/mdk-review/etc1-leftovers-logs/
  build_payload.sh`); one run each, all FRESH. Base = 12118fd0 + harness + census
  (throwaway/etc1-leftovers-hw a21f718d), after = this branch + the same harness (e79db521).
  Logs: `.git/mdk-review/etc1-leftovers-logs/{base,after}-L{5..8}.session.log`.)

  | | L5 | L6 | L7 | L8 |
  |---|---|---|---|---|
  | core-0 pack reads in play | 3 -> **0** | 1 -> **0** | 0 -> **0** | 1 -> **0** |
  | made on core 0 in play | 10, 2.10 MB, 478.6 ms -> 8, 2 KB, 3.6 ms | 36, 2.10 MB, 488.5 ms -> 37, 9 KB, 13.3 ms | 19, 2.10 MB, 484.3 ms -> 17, 4 KB, 6.1 ms | 38, 2.11 MB, 496.0 ms -> 36, 9 KB, 16.0 ms |
  | made on core 0 at load | 61, 1.08 MB, 322.6 ms -> 63, 2.65 MB, 659.9 ms | 62, 1.08 MB, 323.6 ms -> 64, 2.66 MB, 652.9 ms | 64, 1.08 MB, 322.9 ms -> 66, 2.66 MB, 655.5 ms | 63, 1.08 MB, 323.1 ms -> 65, 2.66 MB, 658.7 ms |
  | linear free min in play | 9.46 -> 9.98 MB | 9.25 -> 9.77 MB | 8.09 -> 8.62 MB | 2.25 -> 2.83 MB |
  | level load | 12.02 -> 12.23 s | 13.07 -> 13.44 s | 15.27 -> 15.62 s | 15.54 -> 15.92 s |
  | frame max | 238.0 (f1675) -> 73.3 ms | 205.5 (f1) -> 42.5 ms | 205.3 (f1) -> 59.9 ms | 293.0 (f1) -> 125.7 ms (f1) |
  | mean / p95 / over 33.3 ms | 19.07/27.7/153 -> 19.00/28.0/182 | 18.07/27.0/98 -> 17.44/21.9/89 | 18.38/33.0/471 -> 18.41/33.0/504 | 24.28/39.1/1588 -> 24.30/39.2/1620 |
  | doorway max | 238 -> 73.3 ms | 40.3 -> 40.9 | 54.3 -> 59.9 | 84.0 -> 85.1 |

  The 2.1 MB / ~480 ms of core-0 play work on the base was the two font atlases, expanded in
  slices over the first ~45 frames as RGBA8 with a mip chain (698,368 + 1,397,760 bytes); they
  are now 524,288 + 1,048,576 bytes, made at load (+~330 ms of load, behind the bar). Linear
  free in play +0.52-0.58 MB on every level (the chains a canvas never samples). Packed
  originals imported in play went up 0-10 a level (the restarted effects warms: L5 53 -> 63,
  L6 78 -> 88, L8 122 -> 132; 0.8 ms each).
- **Worse than base, plainly:** level load +0.21-0.38 s; frames over 33.3 ms L5 153 -> 182, L7
  471 -> 504, L8 1588 -> 1620 (L6 98 -> 89), means within 0.03 ms on L5/L7/L8; one run a side,
  so these are within the run-to-run spread seen in the 11-26 A/B, not shown to be caused here.
  Doorway maxima L7 +5.6 ms, L8 +1.1 ms.
- **.3dsx:** after payloads 4,032 bytes larger than base (code only; no RomFS change). Plain
  build 234,586,764 bytes.
- **Emulator** (Mandarine r1.2.1 md5 0d2adab6, `DISPLAY=:99`, emurun.sh): L7 final code (with
  the review's GPU wait in `mdk_render_finish_expansions`), the door walk to DANT_3: 0 core-0
  reads, fonts made at load (`texmake: in load ... 1024x256 indexed rgba8 canvas, 0 mip
  levels`), capture `.git/mdk-review/etc1-leftovers-logs/emu-final-L7.png` looked at (scene,
  objects and HUD gauge drawn). L3/L4 load census: 68 / 63 made, 2.66 MB, 0 misses.
- **Visual check:** no texture's encoding changed. The font atlases lose only levels a canvas
  draw never samples (06_draw.inc holds canvas draws at level 0), so their pixels are the same.
- **Review** (independent agents, two rounds): round 1 -- a live-object warm of mine counted its
  cursor from the deque's front while spawns go to the front (dropped when 12118fd0 brought
  fe117e29's warm); a stale re-make guard in mark_canvas (added); createdFrame stamped before
  the make. Round 2 -- `mdk_render_finish_expansions` ran with the last loading frame possibly
  on the GPU, so it could not evict (now waits, as settle_streams does), and it skipped stale
  re-makes (now finishes them). Both fixed; the appliance's after payloads predate round 2
  (only the Mandarine L7 run has it).
- **Checks:** Linux build 0 warnings; `make -C tests/formats` 200,698 checks, 0 failures;
  `make -C tests/scripts test` all cases match; `tools/check.sh` all gates passed; 3DS build
  0 warnings.
- **Not verified:** L3/L4 on the appliance; the fall and stream census on hardware (lines in
  place, not run); scope/bomber/heads first shows (not on these routes -- their pictures are
  made at load in a 16-bit store and the canvas pin re-makes a canvas one in RGBA8 at its
  first draw); the owner's New 3DS; HOME/sleep (no thread change).
- **Commit:** this one.

## 2026-11-27 -- doorways, second round: no in-play shadow readback, view builds under a budget, indexed texture lookup, own-model layouts warmed (branch perf/3ds-doorway-2)

- **Causes** (perf/3ds-view-prebuild's runs, slow-frame spans; host route probe + callgrind for L8):
  - **L4 MEAT_5 (84.5 ms):** the first sunlit arena's one-time readback of the native shadow
    map (frame end 41.6 ms: a 1 MiB copy, waited for, and a scan). Both of its answers kept
    native mode, so it decided nothing; the boot probe (testNativeShadowWrites, outside any
    frame, its frame waited for: it writes natively AND samples in one list, which is the
    emulator's failure) is the decision. The same readback was L7's 65 ms CDANT_1->DANT_2 frame
    (DANT_2 is L7's first sunlit arena) and 39 ms of L8's first frame.
  - **L8 GUNT_2 (object pass 30.7 ms on the entry frame):** first object layouts -- 12 built on
    that frame (host), half their cost TextureArchive::findTexture's linear name scan; 4 of
    the 12 are GUNT_2's own models, 8 are spawned CMI types (keyed by the runtime's own parse,
    so they cannot be made ahead under a temporary pointer).
  - **L8 GUNT_2 scripts (sim 25-36 ms on the entry frames):** the C#'s per-tick work plus two
    first-run costs: the spawned types' model parse (ScriptRuntime::findModel's cache, ~13% of
    the entry ticks on host) and the scripts' instructions decoded on first execution
    (ScriptDecoder::find, ~29%). The C# preloads the whole decode at level load; measured on
    the host (64-bit) that is 2.0-4.8 MB of heap per level (L8 4.78 MB, L7 4.78, L4 4.05; the
    3DS's 32-bit pointers make it smaller, not measured) against L8's 4.9 MB in-play main-heap
    minimum, so it is NOT done; left and reported.
  - **L4 approach:** one 600-unit build step a frame (~5 ms).
- **What:**
  - Shadows: the in-play readback is gone, and with it the recast forced every frame until it
    ran (03_frame.inc, 03_shadows.inc, 01_types.inc); c3d_frame_test pins "play reads the map
    back never and never leaves native mode" (two arms red).
  - Views: steps of 150 triangles / depth units (were 600; MEAT_5 589 steps, worst step a third);
    `ArenaViews::stepBuild(sliceOnly)` -- sync takes one step, main takes more scene slices while
    the frame's view work is under 3 ms (an integer tick deadline); Mesh and Large stay alone.
  - `TextureArchive::findTexture`: a stable name-sorted index made at parse/add (one
    allocation, at load), the scan's exact answer (each name's first entry).
  - `warmObjectStep(..., ObjectView*)`: the warm makes an arena's own models' layouts (not
    those a CMI model of the same name shadows).
  - Review (independent agent): the new archive test's `> 100` was wrong (70 entries) and never
    tried a repeated name; the map index allocated per entry in play (now a sorted index at
    load); Mesh/Large could stack on slices (now slice-only); integer deadline (T2); preload
    skips CMI-shadowed names; stats comment. All fixed before the hardware runs.
- **Hardware** (old3ds-lan167, Old 3DS, 268 MHz, L2 off, stereo on, HD on, PROFILE OG; the same
  routes and harness as the first round; before = test/3ds-combined-11-26 d71b8904 + harness,
  after = this branch merged with d71b8904 + the same harness; one run each, all FRESH; logs
  `.git/mdk-review/l7-view-logs/{tip2,dw2}-L{4,7,8}.log`). Doorway max frame ms, before -> after:
  - **L4:** CMEAT_5->MEAT_5 (turbo) **84.6 -> 45.5**; later passes 35.0 -> 30.1 at most;
    MEAT_5's build in the first 5 s window: 2 -> 1 frames over 33.3 ms (the 15 of the first
    round's run did not recur on d71b8904); whole run over 33.3 ms **6 -> 2**, mean 17.09 -> 17.08.
  - **L7:** worst doorway **65.4 -> 48.0**; CDANT_1->DANT_2 65.4 -> 35.0 (the readback);
    DANT_1->CDANT_1 45.9 -> 36.9; DANT_3->CDANT_3 47.9 -> 48.0; CDANT_3->DANT_4 48.1 -> 47.5;
    whole run 545 -> 536, mean 18.47 -> 18.44.
  - **L8:** CGUNT_1->GUNT_2 **74.1 -> 68.5** (entry frame's object pass 32.4 -> 23.9 ms; sim 20 ->
    19 ms, the next frame's 29.6 -> 29.1: the scripts, above); GUNT_1->CGUNT_1 63.9 -> 59.9;
    CGUNT_1->GUNT_1 41.5 -> 38.0; whole run 1,868 -> 1,837, mean 24.80 -> 24.85; 3-vblank frames
    146 -> 231 (the 2-vblank ones fell 3,318 -> 3,192) -- not explained by the spans (views
    0.09 -> 0.10 ms, warm 0.22 -> 0.22 ms a frame), one run each.
  - Main-thread file reads in play: 0 on every run (the ETC1 work's).
- **Goal (every doorway <= ~67 ms):** L4 45.5, L7 48.0 met; L8 68.5 at the line (its frame is
  the arena's scripts, ~29 ms, and first spawns).
- **Memory** (in-play minima, before -> after): L4 linear 11.59 -> 11.59 MB, main 7.71 -> 7.64 MB;
  L7 linear 8.62 -> 8.62 MB, main 8.35 -> 8.31 MB; L8 linear 2.85 -> 3.18 MB, main 4.99 -> 4.90 MB.
  No failed allocation, 0 HD waits, 0 draws without their HD copy.
- **Checks** (on the merge with d71b8904): Linux build 0 warnings; tests/formats 0 failures (new
  FindTextureIsTheFirstEntryOfItsName); tests/scripts all cases match (c3d_frame_test's shadow
  pin and arms); tools/check.sh all gates passed; 3DS build 0 warnings.
- **Not verified:** a capture per level (the shadow map's look after the change: the boot
  probe's decision is the same, so the map is the same, but not looked at); the walk-first L4
  route; the owner's New 3DS.
- **Commits:** 5df08b16 (code, tests), the merge of d71b8904, and this one (ledger).
## 2026-11-26 -- one streaming worker on core 1, both models (branch fix/3ds-second-core-streaming, step 1 of docs/3DS_ARCHITECTURE.md section 7)

- **Owner (relayed):** "both 3DS units use the second core for streaming in assets";
  "WE ARENT SPLITTING UP THE ARCHITECTURE BETWEEN BOTH 3DS MODELS"; "the OS core has
  more than enough resources to stream music, play sounds and handle asset loading and
  unloading on that OG 3DS". Written up as docs/3DS_ARCHITECTURE.md (arch/3ds-platform
  6f038e68), which this branch is based on.
- **What:** `platform/stream_worker_3ds.{h,cpp}`: ONE application thread on core 1
  (`APT_SetAppCpuTimeLimit(kSyscorePercent)` first; 30% until the sweep below is run),
  the same on the Old and New 3DS. It replaces three threads -- the DSP music worker,
  the async file reader and the log writer -- and `side_core_3ds` (core 2 on a New
  3DS, core 1 for the music only on an Old one), which is deleted. Each pass: the music
  (`audioDspWorkerPass`, its 25 ms tick or a start/stop/prime kick), then one 64 KiB
  chunk of the best-ranked read (`AsyncFileReader::step`, channel order unchanged: Kurt's
  pack, menu files, orig pack, HD), then the log when nothing waits or after 100 ms.
  Services attach/detach under the lock the worker holds for its pass (P4); started
  after the log opens, stopped before it closes on all three exit paths; FZ/DN at entry
  (R1); a refused share or failed thread puts it on core -2 and logs "OFF THE TWO-CORE
  LAYOUT". New log lines for the A/B: `stream:` (every 10 s: busy share by service,
  read queue depth), `reader:` (files, bytes, worker time, longest open-to-finish),
  `stream: worker running on core N` (svcGetProcessorID), `level: loaded in`,
  `pack: MAIN-THREAD read`, `audio: dsp close` (underruns, slowest music read, effect
  copies on main). Review (independent agent) found the OOM handler closing the log
  under a running worker and an unfair-lock wait at attach/detach; both fixed.
- **Where each piece of asset work runs** (before = main 89c119b5 on the Old 3DS /
  New 3DS; after = both models):

  | work | before | after |
  |---|---|---|
  | music streaming + primes (DSP-ADPCM reads) | core 1 (Old) / core 2 (New) | core 1 worker |
  | HD .t3x reads + LZ11 unpack, orig .t3x reads, Kurt pack ranges, menu files + GIF decode | core 0 below main (Old) / core 2 (New) | core 1 worker, chunked |
  | log writes | core 0 below main (Old) / core 2 (New) | core 1 worker |
  | `finishPackNow` read (a drawn surface whose read has not landed) | core 0, in the frame | unchanged, now logged per read |
  | `SoundBank::get` decode on a sound's first use, and its DSP arena copy (`arenaGet`) | core 0 | unchanged (copy time now logged); NOT yet core 1 |
  | level-load reads (MTO/CMI/BNI/SNI, sky, manifests, music folder) | core 0, loading screen | unchanged |
  | Tex3DS import, C3D_TexInit/Delete, expansion + mip build, evictions | core 0 | unchanged: citro3d owner (P2/P3), step 2/3 of the doc |

- **Evidence:**
  - 3DS release and harness builds: zero compiler warnings. Linux build; tests/scripts
    exit 0; tests/formats 200650 checks, 0 failures; tools/check.sh all gates PASS.
  - Mandarine (r1.2.1 md5 0d2adab6, DISPLAY=:99, `emurun.sh --secs 150`, level 7 door
    route payload, `hw-logs/emu-new-L7.txt`): `stream: core 1 share 30% granted ...
    worker made on core 1`, music started, `reader: 64 files ... 121.6 files/s`,
    `stream: 10.0 s: busy 7% (music 1.0%, reads 5.5%, log 0.1%), read queue max 3`. The
    emulator reports `running on core 0` (it does not model the cores) and only reached
    frame 5 under llvmpipe: a smoke test, not a measurement.
  - **Hardware: NOT RUN.** The appliance (192.168.4.167) was ARP-dead from 13:57
    (when this branch first got the lock, after another agent's run) through 14:30:
    ping fails, neighbour FAILED, directed and broadcast discovery time out, a UDP
    `cmd reboot` is not consumed -- the hard-hang state of AGENTS.md P10 trap 8, which
    needs a physical power-cycle. Nothing from this branch was pushed.
- **Ready to run** (`.git/worktrees/second-core/hw-logs/`): baseline payloads
  `base-L{3..8}.3dsx` (89c119b5's layout: music on core 1 at 10%, reader and log writer
  on core 0; same instrumentation) and change payloads `new-L{3..8}.3dsx`, plus
  `new-L8-s{10,50,80}.3dsx` for the share sweep; each level's route is the 2026-11-25
  door walk (teleport into an arena, walk through its doorway at turbo, 3-6 crossings,
  GOD=1, FIXED=1, PROFILE=1, the owner's toggles with HD on). Resume with
  `scripts/runall.sh 7 8 3 4 5 6` (takes the appliance lock), then run the three sweep
  payloads with `NOBUILD=1 scripts/hwrun.sh new 8 new-L8-s<N>`; `scripts/summ.py`
  pulls the measures out of each log. Throwaway branches: `throwaway/second-core-hw`
  (baseline), `throwaway/second-core-hw2` (change).
- **Not done / open:** the walking-speed leg and a combat scene (the routes are turbo
  door walks); per-arena arrival times (step 2's bubble); moving the sound effects'
  first-use decode and arena copy off core 0 (needs the level's effects decoded and
  copied at level load or on the worker, with SoundBank made safe for it); HOME and lid
  sleep/wake (no remote HOME or lid on the appliance; the aptHook path is unchanged in
  shape -- the music pass is parked under its lock -- but unverified); the CIA
  (cia/mdk.rsf has AffinityMask 1: if the kernel refuses core 1 there, the log says OFF
  THE TWO-CORE LAYOUT); the owner's New 3DS (same build, same layout -- only the owner
  can confirm, from the `stream: worker running on core 1` line).
- **Commits:** c95310c9 (the worker), this entry.
## 2026-11-26 -- HD window: the appliance A/B (docs/3DS_ARCHITECTURE.md 8), base vs change (branch perf/3ds-hd-bubble)

- **What:** the section-8 runs of the HD window against its parent. Base: c95310c9 (second-core
  worker) + harness, the old tex3ds-compressed pack, the level-wide pinned set, 28 MiB linear.
  Change: f5c94f6c + 17889b9d + the same harness, the raw pack, the HD window, 30 MiB linear.
  Both: harness branches throwaway/hd-bubble-{base,change}-hw, `AUTOQUIT HDROMFS=1 LEVEL=n GOD=1
  NOCLIP=1 PROFILE=1 ROUTE=...`: a waypoint door walk (Kurt carried through each doorway's box,
  noclip) forward at 40 u/s (turbo) and back at 20 u/s (walk), the same route on both sides.
- **Conditions:** old3ds-lan167, CFGU model 0 (Old 3DS), 268 MHz, L2 off, stereo on, HD on, the
  appliance's config; every run FRESH (`hw_cycle --profile`, PROFILE OG). Logs:
  `.git/worktrees/hd-bubble-{base,change}-hw/hw-logs/L3..L8.log`.
- **HD tier:** base L3 256, L4 512, L5 512, L6 256, L7 256, L8 256 (whole level). Change: **every
  arena of every level at 512**, no arena stepped down; largest window / room: L3 5.88/10.93,
  L4 4.53/10.94, L5 4.91/11.25, L6 5.13/11.31, L7 5.96/10.91, L8 8.40/10.92 MB.
- **Level load** (loading screen to first frame, base -> change): L3 22.3 -> 14.5 s, L4 17.1 ->
  13.8, L5 17.9 -> 11.2, L6 22.0 -> 12.4, L7 23.9 -> 14.7, L8 36.0 -> 14.8.
- **Frames, whole run** (mean / p95 / frames over 33.3 ms; max is frame 1 on both sides):
  L3 20.95/33.4/554 -> 20.98/33.4/549; L4 16.74/17.4/2 -> 16.74/17.4/2 (no crossings, below);
  L5 18.51/26.7/80 -> **18.71/27.4/168**; L6 17.44/22.1/46 -> **17.57/23.6**/46;
  L7 17.77/24.0/214 -> 17.76/24.0/211; L8 25.10/38.0/2160 -> **25.24/38.1/2243**.
- **Frames at each doorway** (max ms, frames over 33.3 ms, 10 frames before to 60 after; base ->
  change). Worse in the change: L3 CHMO_1->HMO_1 21.3/0 -> 35.8/3, HMO_1->CHMO_1 3 -> 8 over;
  L5 CMUSE_2->MUSE_3 21.7 -> 38.0, MUSE_3->CMUSE_2 18.1 -> 35.6; L6 OLYM_2->COLYM_2 34.0/9 ->
  37.9/12, COLYM_2->OLYM_3 41.8 -> 46.1, COLYM_2->OLYM_2 3 -> 8 over; L7 CDANT_1->DANT_2 55.4 ->
  67.1, CDANT_3->DANT_4 86.1 -> 101.6; L8 GUNT_1->CGUNT_1 22 -> 28 over, GUNT_2->CGUNT_2 32.1 ->
  39.3, CGUNT_1->GUNT_1 35.9 -> 45.8. Better: L8 CGUNT_1->GUNT_2 180.4/61 -> 173.2/56,
  GUNT_4->CGUNT_3 28 -> 21 over; the rest within ~3 ms. Likely cause (not measured apart): the
  base imports no HD in play and the change imports each window's new files at the boundary,
  2 a frame, 3-4 ms each.
- **Transitions that waited: 0** on every level (`hd: level end: 0 waits`). **Draws without
  their HD copy: 0** on every level. Each window's new files arrived 0.14-2.77 s after it was
  asked for (L8: 24-45 files in 1.4-2.8 s; L3 CHMO_1: 12 files in 1.37 s at turbo against a
  73-unit lead = 1.8 s, 21 files in 1.68 s at walk against 59 units = 2.95 s).
- **Core 1 / streaming:** worker busy max per 10 s 40-49% (base 84-89%, the LZ unpack); read
  queue max 3 both; reader 1.84-2.01 MB/s of the worker's time (base 0.65-0.77); 0 failed reads;
  **music underruns 0** on both sides.
- **Core 0 reads in play:** NOT 0, the same files on both sides -- packed originals of objects
  and effects read by their first draw (`pack: MAIN-THREAD read`): L5 3, L6 3, L7 6, L8 7, L3 0
  (sl_sma, trail, lock, sw_* bombs). Not HD and not this change; it breaks section 2's rule and
  belongs to step 3 (the warms).
- **Memory:** HD evictions 0 and failed imports 0 on every run; no allocation failed. Linear free
  at the first frame: change 11.85-13.85 MB (base 5.99-11.31). Main heap at the first frame,
  L8: change cap 33.74 MB, peak 23.45 MB (base 35.86 / 23.36). **The in-play minimum of either
  heap was not sampled** (this harness has no sampler; the profile's `linear free min` reads 0
  KiB on both sides), so the owner's level-8 main-heap condition is met only as "a 129 s level-8
  walk over 12 doorways with 30 MiB linear and no allocation failure", not as a measured minimum.
- **L4 MEAT_6 <-> CMEAT_5 NOT MEASURED:** the harness on both sides lacked `AT=`/`ARENA=`
  (absent from the cherry-picked harness, never logged), so Kurt started at MEAT_1 and the
  route flew toward MEAT_6 without passing a doorway: 0 crossings, no connector data, no L4 door
  walk. From the measured delivery (L3 CHMO_1 above: about half the 3.4 MB/s planned), the
  connector's 11-unit lead would likely leave ~0.1-0.2 s to wait at turbo and close to 0 at walk.
- **Not run:** a capture per level, a heavy combat scene, HOME/lid sleep (no thread change).
- **Worse than base, plainly:** L5 frames over 33 ms 80 -> 168, L8 2160 -> 2243, L5/L6/L8 mean
  +0.13-0.19 ms and p95 +0.1-1.5 ms, and the doorway maxima listed above. Better: level load on
  every level (-3.3 to -21.2 s), 512 everywhere, linear free at start +2-6 MB, core 1 busy -40
  points.
- **Recommendation (not decided):** rerun L4 with `AT=`/`ARENA=` working, at turbo and walk,
  before deciding on the short-connector rule; if CMEAT_5 waits, add the second hop through it.
  Try `kHdImportsPerFrame` 1 against the doorway maxima (the reader delivers ~32 files/s, one a
  frame keeps up at 40+ fps), measured against this run.
- **Commit:** this one (ledger only).

## 2026-11-27 -- HD window on the combined tip: the L4 short connector, imports 2 vs 1 a frame, in-play memory minima (branch perf/3ds-hd-bubble)

- **What:** appliance runs of the HD window on test/3ds-combined-11-26 20e2521f (which carries
  f5c94f6c/17889b9d) through throwaway/combined-hw 25180768: the harness with `AT=`/`ARENA=`
  ported from throwaway/decal-zfight-hw (missing in the 11-26 A/B), an in-play memory sampler
  (linear free every 4th frame, the main heap's mallinfo every 30th, said every 10 s) and an
  `HDIMPORTS=n` knob for kHdImportsPerFrame. Same waypoint routes as the 11-26 campaign; PROFILE
  builds only; no ATM screenshot. old3ds-lan167, Old 3DS, 268 MHz, L2 off, stereo on, HD on.
  Logs: `.git/worktrees/combined-hw/hw-logs/change-L{4,4w,7,8}-i{1,2}.log`.
- **The sky table (fix-arena-entry-stutter):** already in every build measured -- main,
  combined, both sides of the 11-26 A/B carry d0a80228 (the same change as c657187e). The
  doorway worst frames are not the powf storm.
- **L4 MEAT_6 <-> CMEAT_5 <-> MEAT_5** (AT in MEAT_6 at the CMEAT_5 doorway, ARENA=MEAT_6;
  MEAT_5 is not in MEAT_6's window, so the first pass is cold):
  - turbo first (40 u/s): entering CMEAT_5 asked for MEAT_5's 9 files; resident 996 ms later,
    ~0.24 s before Kurt crossed into MEAT_5 (CMEAT_5 is 31 units): **no wait, margin +0.24 s**.
  - walk first (20 u/s): 9 files resident 1047 ms after, ~1.4 s before the crossing: **no wait,
    margin +1.4 s**. The later passes found the files resident (0 to come).
  - **0 waits, 0 draws without their HD copy** on both runs.
  - The connector's real hitch is not HD: entering MEAT_5 finishes its view synchronously
    (`views: 3 drawn view(s) finished synchronously ... last MEAT_5, 256.9 ms`): frames of 337 ms
    (turbo, cold), 86 ms (walk), 274 ms (turbo, third pass). The bubble's view prebuild gets no
    lead through 31 units either.
- **Imports 2 vs 1 a frame** (doorway max ms / frames over 33 ms; base = the old pinned set,
  11-26):
  - L7: CDANT_3->DANT_4 86.1 (base) / 101.6 (11-26 change) / 99.6 (combined, 2) / 96.1 (1);
    CDANT_1->DANT_2 55.4 / 67.1 / 59.6 / 65.8; DANT_3->CDANT_3 19.6 / 36.1 / 38.0 / 38.6; whole
    run over 33 ms 214 / 211 / 481 / 503.
  - L8: CGUNT_1->GUNT_2 180.4 / 173.2 / 207.2 / 190.1; GUNT_2->CGUNT_1 34.0 / 34.0 / 37.9 / 45.1;
    CGUNT_1->GUNT_1 35.9 / 45.8 / 37.0 / 38.1; whole run over 33 ms 2160 / 2243 / 1745 / 1744.
  - Window arrival 2 vs 1 a frame: L7 0.23-1.43 s vs 0.16-1.44 s; L8 0.56-2.82 s vs
    0.57-2.81 s; 0 waits either way.
  - **1 a frame is not better** (some doorways better, as many worse, within run-to-run noise),
    so kHdImportsPerFrame stays 2: no commit, no re-merge.
  - The combined tip is slower overall on L7 than the 11-26 builds (mean 18.3 vs 17.8 ms, over
    33 ms 481 vs 211) and faster on L8 (over 33 ms 1745 vs 2243): the other branches merged into
    it, not the HD window (its HD numbers are unchanged).
- **In-play memory minima** (the owner's 30 MiB condition):
  - **L8: main heap free minimum 4,880,744 bytes** (used max 28,833,432 of 33,714,176); linear free
    minimum 2,450,560 bytes, against 12.6 MB at the first frame: play took ~10 MB of linear
    beyond the start window, more than the 7 MiB play reserve assumed, with no failed allocation.
  - L7: main free min 8.24 MB, linear free min 8.23 MB. L4: main free min 7.71 MB, linear 11.14 MB.
- **Recommendation (not decided):** no second hop through CMEAT_5 for HD (it does not wait); the
  doorway's hitch there is the synchronous view build, a views/bubble change. L8 linear headroom
  is 2.45 MB in play -- tight; the play reserve should be re-measured rather than assumed.
- **Commit:** this one (ledger only).

## 2026-11-27 -- the owner's playthrough checklist for the combined build (branch docs/playthrough-checklist)

- **What:** `docs/PLAYTHROUGH_CHECKLIST.md`, for the owner's hand playthrough on the New 3DS:
  per level in game order (LEVEL7, 6, 3, 4, 8, 5; the fall counted with its level), what each
  merge on test/3ds-combined-11-26's first-parent line (pre-overnight-2026-11-27..fbfa9459)
  changed, where to look, what right and wrong look like, and the merge's hash, so each bug can
  be compared against the build before that merge first. Also: what was measured with no
  visible change, known gaps, decisions waiting, and a placeholder for the VRAM placement /
  load overlap measurement.
- **Why:** owner request: play every level, note every bug, cross-reference it against
  tonight's changes before anyone root-causes it.
- **Sources:** this ledger's entries since the tag, docs/OPCODE_WATCHLIST.md,
  docs/MIP_GLITCH.md, docs/3DS_ARCHITECTURE.md; and perf/3ds-hd-bubble's ledger-only commits
  b52d2159 / 5f04c266 (the HD window's appliance A/B: load times, worker busy), which are not
  merged into this line.
- **Not reconciled, recorded:** L8 CGUNT_1->GUNT_2 measured 97.0 ms after 12118fd0 but 74.1 ms
  as the "before" of fbfa9459 on d71b8904 (one run each; d71b8904's own A/B says 84.0 -> 85.1);
  the checklist quotes each merge's own pair. L4 and L3 load times come from the HD A/B (before
  d71b8904's fonts at load), L5-L8 from d71b8904's runs.
- **Checks:** documentation only; no code, build, hardware or emulator run.
- **Commit:** this one.

## 2026-11-27 -- items 12 and 13 measured first: static VRAM placement NOT KEPT; level-load overlap measured large

- **Why:** overnight items 12 (static VRAM placement, `docs/3DS_ARCHITECTURE.md` 3 last row)
  and 13 (level-load overlap of core 0 and the core-1 worker), both measure-first under the
  owner's payoff rule: no complexity without a measured gain.
- **Instrument** (throwaway, not for merge: `throwaway/vram-load-hw` 611ae339 + 08d9b4d1 on
  `throwaway/combined-hw` + 12118fd0): per play frame the GPU's time for the previous frame
  (`C3D_GetDrawingTime`, `C3D_FrameEnd`'s queue run to its finish), the CPU time between
  frames, and how far the GPU's finish ran past the next `C3D_FrameBegin` call (an upper bound
  on the CPU's wait for the GPU: the vblank wait is not taken out); a load-phase clock on every
  `mem[...]` probe with the main thread's seam reads (files/bytes/ms); core-0 import time and
  the reader's busy time at the end of the HD hold. `VRAMSTATIC=1` moves the strip pages
  (EXPLODE/FIRE/SL_BIG) and the ETC1 sky slices into VRAM between frames once made: a VRAM
  texture of the same shape, `C3D_SyncTextureCopy` out of frame, the linear copy freed, never
  evicted. (`C3D_SyncTextureCopy` inside a frame only QUEUES the copy, and tex3ds frees its
  staging buffer straight after -- the likely reason 04_make.inc's comment says
  `C3D_TexInitVRAM` "fails". Out of frame it worked: 8 textures, 1,081,344 bytes, 0 refused.)
- **Conditions:** old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, default toggles (HD
  on, cap off), HD from RomFS, PROFILE builds through `hw_cycle.sh --profile`, all FRESH.
  Scenes: L8 noclip door route (`AUTOQUIT=189 GOD=1 NOCLIP=1 ROUTE=` the etc1-leftovers R8),
  the L7 bomber (the halo-batch entry's recipe, FIXED=1, a bomb every 60 frames, no TOGGLES).

### Item 12 -- is the GPU texture-fetch bound? (A = linear, B = strips + sky in VRAM)

| scene | frames | period ms | CPU ms | GPU ms (max) | CPU waited on GPU ms | over 33.3 ms |
|---|---|---|---|---|---|---|
| L8 route A | 7730 | 24.44 | 12.73 | 13.39 (27.9) | 9.77 | 1662 |
| L8 route B | 7782 | 24.28 | 12.88 | 12.81 (26.8) | 9.12 | 1692 |
| L7 bomber A | 3407 | 26.37 | 14.17 | 15.47 (24.4) | 10.55 | 362 |
| L7 bomber B | 3437 | 26.14 | 14.36 | 14.86 (23.9) | 9.86 | 384 |

- **The frame is CPU record + GPU, nearly serial:** after `C3D_FrameEnd` the CPU does only
  ~3-4 ms before the next `C3D_FrameBegin` waits ~9-10 ms for the GPU (13-15 ms a frame,
  both eyes). So a GPU saving would reach the frame -- but VRAM for the strips and the sky
  saves 0.6 ms of GPU (4%), and the frame period moved 0.16-0.23 ms (<1%, noise); frames over
  33.3 ms went up, not down. Slow frames (>34 ms) are CPU-bound (L8: CPU 24.5 ms, GPU 20.2).
- **Memory:** linear free minimum in play on L8 2.24 -> 3.33 MB (+1.08 MB, exactly the moved
  bytes); VRAM free minimum 2.94 -> 1.86 MB. The extra linear changed nothing measurable: the
  same 385 reader files and bytes, 0 HD waits, the same one main-thread TRAIL read, in both.
  L5/L6/L7 have 8.6-10.0 MB linear free minimum (etc1-leftovers runs); only L8 is tight, and
  nothing fails there.
- **Decision: NOT KEPT.** No frame gain; the memory gain buys no behaviour today and costs a
  megabyte of the VRAM the shadow map (made lazily, after the sky in B) and the edge-smoothing
  targets are sized against. Code stays on the throwaway branch. If L8's linear ever fails,
  this is a measured 1.08 MB lever (strips + sky), out-of-frame copy only.

### Item 13 -- where a level load goes (A runs, ms)

| phase | L3 | L7 (bomber) | L8 | what |
|---|---|---|---|---|
| run start to level data | 4371 (1539 SD) | 4001 (1524 SD) | 4459 (1764 SD) | 54-56 files, 11.4-13.7 MB, then parse; ~0.6 s of it is before the loading screen (not in `loaded in`) |
| orig byname index | 2560 | (in next) | (in next) | text parse, pure CPU |
| byname + CMI | -- | 2748 | 2831 | CMI read 118-171 ms |
| light rigs | 1508 | 1699 | 1699 | 19 arenas, pure CPU |
| sky, sprites read, Kurt decode, HUD, fonts | 1210 | 1218 | 1219 | 0.34 s SD |
| SNI bank | 784 (708 SD) | 606 (543 SD) | 657 (571 SD) | 61-65 files |
| Kurt pack + DSP open | 446 | 508 | 435 | |
| sfx placement | 292 | 241 | 245 | |
| HD window build | 1057 | 1462 | 1442 | pure CPU |
| HD hold | 3143 | 3778 | 2957 | worker read 3.0 / 3.6 / 2.8 s; core-0 imports 0.34 / 0.37 / 0.33 s |
| **level: loaded in** | **15212** | **15936** | **15575** | |

- The worker read nothing until the hold (`stream:` 0.0% reads over the load's first 10 s),
  then core 0 slept through ~90% of the hold. Core-0 work that could run while the worker
  reads the start window, once the window is sized: the light rigs (1.5-1.7 s, no file, no
  linear) -- well over the 1 s threshold, so the overlap is implemented (next entry).
- **Bigger than the overlap, and not overlap:** three pure-CPU steps take 5.1-5.6 s of every
  load: the byname index parse (2.56 s on L3), the HD window build (1.06-1.46 s), the light
  rigs (1.5-1.7 s). The first two are text and map work a build-time binary index would remove;
  the rigs depend only on (dti, arena) and could be precomputed at build time. Not done
  tonight (owner's call: the payoff is measured here).
- **Not verified:** New 3DS; levels 4-6 loads; the bomber's L7 load starts in DANT_5 (AT/ARENA),
  so its window differs from a plain L7 start (plain L7: next entry).
- **Logs:** `/tmp/kilo/vram-load/{A,B}-{L8,bomb}.log`, `A-L3.log` (the console's mdk.log pulls).
- **Commits:** this entry only (docs/measure-vram-load); instruments on `throwaway/vram-load-hw`.

## 2026-11-27 -- level load: the light rigs run behind the start HD window's reads (branch perf/3ds-load-overlap): KEPT

- **What:** the per-arena light-rig precompute (`cachedLighting` over the level's arenas)
  moves from the middle of the load to after the start HD window is sized and asked for, just
  before the HD hold, with one `mdk_render_settle_streams(renderer, 1)` between arenas: what
  landed is imported, the freed slots get the next reads, so core 1 reads the window while
  core 0 scans. The rigs read no file and take no linear memory, so the window's arithmetic
  (sized before them) is unchanged; nothing used `lightCache` before the first frame (the frame
  loop fills it lazily anyway). No Citro3D on the worker, one worker thread, no per-model path.
  The `start:` line now says how many textures landed during the scan (the hold's own `hd:
  wait` count no longer includes them). +26 -9 lines in main_3ds.cpp.
- **Why:** previous entry -- the worker sat idle until the hold, then core 0 slept through
  ~90% of a 3.0-3.8 s hold; the rigs are 1.5-1.7 s of core-0 work with no dependency on it.
- **Measured** (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, default toggles, HD
  from RomFS, `AUTOQUIT=30 LEVEL=n HDROMFS=1 PROFILE=1`, `hw_cycle.sh --profile`, all FRESH;
  before = `throwaway/vram-load-hw` 08d9b4d1, after = `throwaway/load-overlap-hw` 45a37f4a, the
  same instruments + this change):

  | level | loaded in, before -> after | HD hold | worker read during the rigs | rig scan |
  |---|---|---|---|---|
  | L3 | 15212 -> **14236 ms (-976)** | 3143 -> 2243 ms | 24 files, 2.05 MB, 906 ms | -- |
  | L7 | 15343 -> **14271 ms (-1072)** | 3271 -> 2126 ms | 32 files, 2.27 MB, 1119 ms | -- |
  | L8 | 15524 -> **14551 ms (-973)** | 2887 -> 1806 ms | 33 files, 2.19 MB, 1044 ms | 1703 -> 1800 ms |

  About 1 s (6-7%) off every load. The scan costs ~0.1 s more (the imports it now does: ~0.24
  s of core-0 imports moved into it). Same end state: linear free at the first frame
  identical on all three (12,062,848 / 11,850,752 / 12,596,480), the same window resident
  (90/84/65 files), 0 HD waits, 0 draws without their HD copy, play frame means within noise.
- **Not more, and why:** the worker reads ~65% of the scan (a pump only between arenas,
  ~85 ms apart, refills at most the free slots). The rest of core 0's load work either feeds
  the window's linear arithmetic (Kurt's start set, the DSP arena, the HUD) or is the window
  itself; moving the window earlier would need a linear estimate for everything after it --
  more complexity than this entry's payoff justifies, and not done.
- **Checks:** Linux build 0 warnings; tests/scripts all cases match the oracle; tests/formats
  200,698 checks, 0 failures; tools/check.sh ALL GATES PASSED (smdh SKIP, no .cia); 3DS build
  0 compiler warnings; independent review (no defects; its note on the hold's count is the
  `start:` line change).
- **Not verified:** New 3DS; levels 4-6; HOME/sleep pressed during the scan (it makes no
  applet call for its ~1.7 s, exactly as before it moved).
- **Commits:** 77c72890 (code) and this one (ledger).

## 2026-11-27 -- the 3DS stereo converges: Kurt at the screen, the world behind it (branch fix/3ds-stereo-depth)

- **What:**
  - **The convergence.** Each eye's view-projection now gets the standard off-axis
    (asymmetric-frustum) shift, `clip.x += shift * clip.w` with `shift = eyeOffset * P00 /
    convergence` (`pica::stereoScreenShift`, applied in `eyeViewProjectionEngine`, i.e. in the
    engine's clip space before the PICA depth remap and quarter turn). The plane `convergence`
    units out has zero parallax; nearer comes out of the panel, farther goes behind it,
    infinity (the sky dome) deepest. Left eye negative as before (`eyePlan`, `testTheEyeOffset`).
    Same matrix as the C# oracle's `View.Eye` (Renderer.cs:92), the Vulkan `eyeCamera` and
    Forsaken's `stereo_adjust`. Before this the 3DS eyes were parallel: zero parallax at
    infinity, so the far world sat on the screen and only Kurt came slightly forward -- the
    "doesn't pop" the owner reported.
  - **Mono is bit-identical**: with the slider closed `eyePlan` gives offset 0 and the shift is
    skipped, so every matrix is the old one (pinned with `allEqual`). Convergence `<= 0` (the
    menu's FAR) is exactly the old parallel pair. The slider clamp and the one-pass mono plan
    are unchanged; `EyePlan` now also freezes the convergence for the frame.
  - **Defaults.** Convergence stays 10 units (the C#'s default, already in config). The 3DS's
    separation becomes **1.0 unit** (`GameSettings::kConsoleStereoSeparation`, via
    `GameSettings::console()`, which the 3DS's `g_gameSettings` starts from). The shared
    default stays the C#'s 0.25: `tests/scripts/golden/menu_settings.txt` (C#-generated)
    pins it, and the Linux build takes its stereo from the command line, never from these
    settings -- Linux behaviour and goldens unchanged.
  - **Two START-menu rows**, after ROUND CAMERAS (rows 25/26, so no row above moves):
    **3D DEPTH** (25%..200% of 1 unit, stops at the ends) and **3D SCREEN DISTANCE** (4, 6, 8,
    10, 12, 15, 20, 30, 50, FAR). A new `EnhancedMenu::Kind::Setting` steps a `GameSettings`
    float through a fixed grid (hundredths). Saved to config.ini as the existing
    `stereo_separation` / `stereo_convergence` keys (`formatConsole` now writes them), applied
    live through a new seam call `mdk_render_set_stereo` (both backends; mode not taken).
  - **Magnified views.** Both parallax terms scale with P00, so the scope (up to ~250x on a far
    lock) or the strike's ~12-degree lens would split the picture by hundreds of pixels. The
    frontend divides the separation by the frame view's P00 over the follow camera's
    (`stereoSeparationForView`, reference built once from `follow_camera::kFieldOfView`):
    every depth keeps the follow camera's on-screen disparity, and the scope's far scene sits
    behind the crosshair at background depth. The plain settings go back after each level
    frame, so screens drawn between frames are not left with a scope-scaled pair.
  - **Culls.** Beyond the convergence distance an eye sees past the centre frustum's side
    planes by a strip that widens with depth (8.3 px at infinity at the defaults), which a
    sphere margin cannot cover. The object and effects culls use `buildStereoFrustum` (side
    planes widened by the slide; margin half the separation for the eyes' translation). The
    backend's per-eye cull already reads the shifted matrix.
  - A hand-edited `stereo_convergence` below 1 (the parser allows 0..4000) is raised to 1 at
    load (the C#'s MinConvergence; the near plane is 0.5).
- **Why:** owner, 2026-11-27: the 3D effect "doesn't pop"; Forsaken's on the same hardware does.
- **The numbers** (3DS follow camera: 71.5 deg vertical, 400x240, so P00 = 1/(tan 35.75 deg x
  5/3) = 0.8336; disparity in top-screen pixels = sep x P00 x 200 x (1/C - 1/z), right eye
  minus left, positive = behind the panel). Full slider, defaults (sep 1.0, C 10):

  | depth z (units) | what | disparity, total | per eye |
  |---|---|---|---|
  | infinity / sky dome (10000) | the background | **+16.7 px** | 8.3 px |
  | 30 | a far wall | +11.1 px | 5.6 px |
  | 10 | the screen plane | 0 | 0 |
  | ~8 | Kurt (follow_camera kDistance 8) | **-4.2 px** (in front) | 2.1 px |
  | 4 | a wall with the camera pushed in | -25.0 px | 12.5 px |

  16.7 px is 3.2 mm on the 3DS's 0.19 mm pixels, ~0.6 deg at 30 cm: inside the ~1 deg comfort
  zone and the ~10-12 px-per-eye budget. Half slider halves every row. 3D DEPTH 200% doubles
  them (33 px at infinity, ~1.2 deg: the ceiling).
  **Why not Forsaken's ratio as is.** Forsaken: eye_sep 15 at full slider, focal 750, 90 deg
  hfov (P00 = 1): disparity = 4 - 3000/z px, i.e. only +4 px at infinity, -6 px at 300 units
  (4 ship radii), -16 px at 150. Its convergence plane sits deep INSIDE its tunnels, so its pop
  is the walls coming out of the screen, a range of ~20 px over the scene. MDK's convergence
  belongs at the FRONT of the scene (Kurt) with the world behind, so the same 15/750 = 0.02
  ratio (sep 0.2 at C 10) would give 3.3 px at infinity and 0.8 px for Kurt -- flat. Matching
  Forsaken's ~20 px range from Kurt to the horizon gives sep x 166.7 / 8 ~ 20, sep ~ 1.0. The
  C#'s 0.25 gives a quarter of that range (5.2 px), which is what the owner saw.
- **Checked against:** bullet-cam insets stay one-eye + copy at offset 0, convergence 0 (zero
  parallax by design, unchanged); the ride-end stencil layering uses eye positions, not the
  projection (unchanged; `eyeMargin` is still `max(separation, 1)` = 1 at the default); the
  sky dome is a world mesh drawn through the eye matrix, so it takes the shift and sits at the
  back; haze (clip.w), the depth pull and the lit camera (positions), the shadow map (cast
  once before the eyes with the sun's matrix) and the canvas/HUD (its own clip-space matrix,
  flat) do not read the shift.
- **Tests (host):** `pica_matrix_tests` testTheConvergence (shift formula; mono and FAR
  bit-identical; zero parallax at C across the picture and for a rotated, translated camera
  with a non-vacuity check; the sign; the table's numbers; the shift lands before both PICA
  conversions; the per-eye planes); `layer_tests` testStereoFrustum and
  testStereoSeparationForView; `menu_tests` testConsoleStereo (console vs shared defaults,
  the C# file text otherwise unchanged, config.ini round trip incl. FAR and an old file
  without the lines, the rows' values, end stops, off-grid stepping, null settings); the
  menu row counts in `tests/formats/lighting_tests.cpp`.
- **Independent review** (read-only, separate agent): one defect, fixed -- the strike frame's
  lens was not normalised (the scope-only magnification missed it: ~113 px at infinity); now
  every frame view is normalised against the fixed follow-camera reference. Also taken: the
  off-grid step goes to the nearest grid neighbour instead of wrapping to an end; the
  convergence floor of 1; the plain settings restored after each level frame.
- **Not verified:** comfort -- it needs the owner's eyes on a console with the slider; the
  appliance's slider is fixed and was held by the final-pass agent. Defaults are expected to
  be dialled in on hardware with the two rows. Mono frames draw a slightly wider cull strip
  (~4% of the width, off-screen, so no pixel changes) -- unmeasured, expected noise.
- **Checks:** Linux build (`cmake --build build-linux`) 0 warnings; `make -C tests/scripts
  test` all cases match the oracle (PicaMatrix, ArenaLayering, MenusMatchTheOracle pass);
  `tests/formats` 200,781 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (smdh SKIP,
  no .cia); 3DS build 0 compiler warnings (only make's pre-existing jobserver note).
- **Hardware:** none. The appliance lock was held by the final-pass agent
  (`throwaway/final-pass-hw`, from 07:59) for the whole session; host evidence only, as the
  brief allowed. Nothing pushed to the owner's console.
- **Commits:** 5e173490 (code, tests, checklist item "3D pop") and this one (ledger).
## 2026-11-27 -- the final hardware pass on test/3ds-combined-11-26 (71962017): six door walks, L8 combat, ride end, mip pictures, death reloads, the ATM evidence -- MERGE VERDICT

- **Build under test:** test/3ds-combined-11-26 at 71962017 (8ec873d2 + the checklist commit),
  with the harness on `throwaway/final-pass-hw` (not merged anywhere): throwaway/load-overlap-hw's
  instruments (per-frame GPU/CPU split, load probes; it carries throwaway/combined-hw 25180768's
  AT/ARENA/GOD/NOCLIP/ROUTE and the in-play memory sampler), throwaway/heap-growth-hw's death-menu
  walk (b545cc32, KILLAT/MENUPLAN), and new throwaway pieces: `WIN=n` (per-window spans: sim split
  into Kurt and scripts, views, warm, C3D_FrameBegin, arenas, objects, effects build+draw,
  C3D_FrameEnd, the frame's CPU, the GPU's time), `AUTOAIM`, the frame readback and KILL/ZOOMSET
  ported from throwaway/mip-nonsquare-hw, and GIVE/AIM actually parsed (this harness built them
  only with UNLOCK, so the first combat run had no pickups -- caught in its log, rerun).
- **Conditions:** old3ds-lan167, CFGU model 0 (Old 3DS), 268 MHz, L2 off, stereo on, HD on **from
  the RomFS** (`HDROMFS=1`, `.claude/worktrees/hd-bubble/build-hd-pack`, as every pass tonight),
  the appliance's own config (owner toggles); the two mip scenes use the Fable agent's TOGGLES so
  the pictures compare. 15 cycles, every one FRESH and push-verified (`transfers.log` bytes_out),
  appliance lock held 07:59-11:03, **no ATM screenshot requested**, the console never went dark.
  Everything: `.git/mdk-review/final-pass-2026-11-27/` (`run.log`, `*.session.log`, `cap-*/`,
  `scripts/` with the exact make lines and routes).
- **Routes:** L5-L8 the hd-bubble/etc1 door walks (etc1-leftovers-logs/build_payload.sh), L4 the
  combined-hw/doorway-2 MEAT_6 route, L3 the hd-bubble 11-26 route (rebuilt from its log's
  waypoint lines: same 16 waypoints, speeds, arena order; it completes at 144.4 s vs 147.4 s).
  `WIN=5` on the walks (a log line per 5 s; the earlier runs had none or the doorway-2 5 s one).

### Per level (this pass / the latest previous run of the same route)

Previous = L3 hd-bubble change 11-26 (the only L3 door walk; before tonight's merges), L4/L7/L8
doorway-2 after (dw2-*, fbfa9459's run), L5/L6 etc1-leftovers after (d71b8904's run). Frame
columns: mean ms / p95 ms / frames over 33.3 ms. Every run: **HD waits 0, draws without their HD
copy 0, music underruns 0, failed allocations 0** (no FAILED/FATAL/REFUSED line).

| level | load s | frames (this / prev) | core-0 file reads in play | linear free min MB | main free min MB |
|---|---|---|---|---|---|
| L3 | 14.80 / 14.51 | 21.23/33.9/721 of 9373 / 20.98/33.4/549 of 11155 | 0 | 9.40 / not sampled | 7.12 / not sampled |
| L4 | 13.91 / 14.70 | 17.07/18.9/4 / 17.08/19.0/2 | 0 | 11.59 / 11.59 | 7.92 / 7.64 |
| L5 | 11.71 / 12.23 | 19.44/29.2/275 / 19.00/28.0/182 | 0 | 9.99 / 9.98 | 8.35 / 8.43 |
| L5 rerun | 11.76 | 19.31/32.7/408 | **1** (SW_EWJ, below) | 9.98 | 8.37 |
| L6 | 12.76 / 13.44 | 18.26/27.9/129 / 17.44/21.9/89 | 0 | 9.85 / 9.77 | 9.36 / 9.48 |
| L6 rerun | 12.78 | 17.24/19.2/93 | 0 | 9.85 | 9.23 |
| L7 | 14.77 / 15.70 | 18.44/33.0/502 / 18.44/33.0/536 | 0 | 8.62 / 8.62 | 8.34 / 8.31 |
| L8 | 14.82 / 15.83 | 24.42/39.5/1693 / 24.85/40.1/1837 | 0 | 2.99 / 3.18 | 4.95 / 4.90 |

Worst frame per doorway, ms (previous in brackets):
- L3: HMO_1->CHMO_1 36.4 (36.9); CHMO_1->HMO_2 48.0 (52.1); HMO_2->CHMO_2 38.8 (38.6); CHMO_2->HMO_3
  39.1 (35.3); HMO_3->CHMO_2 35.1 (35.3); CHMO_2->HMO_2 34.5 (34.0); HMO_2->CHMO_1 52.3 (52.0);
  CHMO_1->HMO_1 35.2 (35.8).
- L4: MEAT_6->CMEAT_5 20.0 (20.0); CMEAT_5->MEAT_5 45.4 (45.5); MEAT_5->CMEAT_5 30.1 (32.1);
  CMEAT_5->MEAT_6 18.4 (18.3); second pass 18.0 (17.9), 33.8 (30.1), 31.3 (30.0), 18.5 (20.0).
- L5: **MUSE_1->CMUSE_1 238.0 (73.3)**; CMUSE_1->MUSE_2 19.4 (23.7); MUSE_2->CMUSE_2 21.4 (22.2);
  CMUSE_2->MUSE_3 37.9 (38.1); MUSE_3->CMUSE_3 27.2 (26.2); CMUSE_3->MUSE_4 31.0 (65.6);
  MUSE_4->CMUSE_3 33.6 (30.0); CMUSE_3->MUSE_3 32.6 (28.0); MUSE_3->CMUSE_2 21.7 (21.2);
  CMUSE_2->MUSE_2 19.3 (18.0); MUSE_2->CMUSE_1 24.5 (27.4); **CMUSE_1->MUSE_1 217.6 (67.9)**.
  Rerun: MUSE_1->CMUSE_1 70.8, CMUSE_1->MUSE_1 68.0.
- L6: OLYM_1->COLYM_1 26.9 (30.7); COLYM_1->OLYM_2 26.1 (37.9); OLYM_2->COLYM_2 38.1 (38.0);
  COLYM_2->OLYM_3 40.2 (40.9); OLYM_3->COLYM_2 19.0 (18.2); COLYM_2->OLYM_2 34.5 (34.3);
  OLYM_2->COLYM_1 36.1 (33.9); COLYM_1->OLYM_1 33.9 (31.9). Rerun max 40.1.
- L7: DANT_1->CDANT_1 38.0 (36.9); CDANT_1->DANT_2 30.0 (35.0); DANT_2->CDANT_2 28.6 (29.6);
  CDANT_2->DANT_3 42.0 (41.2); DANT_3->CDANT_3 38.9 (48.0); CDANT_3->DANT_4 47.2 (47.5);
  DANT_4->CDANT_3 37.9 (43.7); CDANT_3->DANT_4 33.7 (34.8).
- L8: GUNT_1->CGUNT_1 50.0 (59.9); CGUNT_1->GUNT_2 68.5 (68.5); GUNT_2->CGUNT_2 26.5 (25.7);
  CGUNT_2->GUNT_3 42.0 (43.8); GUNT_3->CGUNT_3 33.8 (30.9); CGUNT_3->GUNT_4 35.2 (37.6);
  GUNT_4->CGUNT_3 36.6 (36.0); CGUNT_3->GUNT_3 32.8 (32.5); GUNT_3->CGUNT_2 34.0 (31.5);
  CGUNT_2->GUNT_2 31.2 (32.5); GUNT_2->CGUNT_1 35.0 (34.4); CGUNT_1->GUNT_1 48.9 (38.0).

What is worse, plainly:
- **L5's MUSE_1 doorway stall (238 / 218 ms, ~12 frames each way, ~2.5 s at 4-5 fps) is the
  SCRIPTS**, not textures: `slow:` lines give sim 200 ms a frame, scripts 198 ms of it, Kurt 0.1,
  everything else normal; it builds up while Kurt (noclip) flies under MUSE_1's floor toward the
  doorway (scripts 4.5 -> 7.5 ms a frame over the 10 s before). It is **intermittent**: this pass
  1 of 2 runs (the rerun shows 70.8 / 68.0, the usual figure); earlier runs of the same route: the
  etc1 "base" run on 12118fd0 had it at the same two doorways and size (238.0 / 218.0 ms -- that
  entry blamed TRAIL's core-0 read; the spans here say scripts), d71b8904's run and both 11-26
  hd-bubble runs did not. Not shown caused by any one merge; not shown to happen with Kurt on foot
  (the route flies him through geometry the enemies cannot reach). Open, not fixed.
- L5 rerun: one core-0 file read in play, `romfs:/orig/textures/sw_ewj...` (1,365 bytes, 11.7 ms):
  the Earthworm Jim pickup drawn on its spawn frame, no warm asked for it. Rare (an easter-egg
  drop); against the "0 in play" rule.
- L6's first run (mean +0.8 ms, over 33 ms 129) did not repeat: the rerun is 17.24/19.2/93 against
  17.44/21.9/89. Run-to-run spread, not a regression.
- L3: over 33 ms 7.7 % of frames vs 4.9 % in the 11-26 run, mean +0.25 ms, doorways within 4 ms.
  The baseline predates every merge tonight (incl. the upstream object order + pose blend the L7
  analysis measured at ~+40 frames over 33 ms); no newer L3 walk exists, so not attributable.
- L8 CGUNT_1->GUNT_1 48.9 vs 38.0 ms (50 vs 30 frames over); GUNT_1->CGUNT_1 went the other way
  (50.0 vs 59.9). One run each.
- Better: load -0.5 to -1.0 s on L4-L8 (the load overlap); L8 over 33 ms 1693 vs 1837, mean
  -0.43 ms; L7 over 33 ms 502 vs 536; L4 equal; memory minima equal (L8 linear 2.99 vs 3.18 MB,
  main free 4.95 vs 4.90 MB).

### L8 combat and explosions (owner: "22 fps is before explosions; could drop into the teens")

- **Scene:** LEVEL8, Kurt teleported into GUNT_2 (`AT=-200,53,-7,0 ARENA=GUNT_2`), god mode, not
  noclip, AUTOAIM (Kurt faces the nearest live enemy, 9-12 within 1500 units), the chain gun held
  from frame 90 for 2 minutes, two short advances, 13 `useitem` presses; run 2 with
  GIVE=SW_GATT + 4x SW_HBOMB (the pickups confirmed in its log; whether each grenade left his hand
  is not logged). `WIN=1` spans, `--profile`. Results run 1 / run 2 (logs `combat-L8`,
  `combat2-L8`):
  - **frame mean 38.1 / 39.0 ms (26.3 / 25.6 fps); p95 49.1 / 48.9; frames over 33.3 ms 3041 /
    3051 of 3151 / 3073 (97 %) -- the scene runs at 2-3 vblanks (vblanks 2:2444 3:704 / 2:2238
    3:831).**
  - **Lowest 1 s: 20.0 fps both runs** (50 ms frames, 3 vblanks): the GUNT_2 entry before any shot
    (seconds 1-3: sim 13.5 incl. Kurt 7.2, objects 11.5, end 9.1, GPU 21 ms), and the kill /
    explosion bursts (run 1 second 80: 2 kills, 58 effect draws a frame, scripts 10.5, fx 3.6,
    end 10.8 ms; run 2 seconds 4-5: 3 kills, up to 79 effect draws, 20.6-23 fps, worst frame
    73.4 ms). fps per second: min 20.0, p10 23.3 / 23.8, median 27.0 / 26.0. **Never in the teens.**
  - Per frame over the whole fight (run 1; run 2 within 0.6 ms): **C3D_FrameBegin 11.0 (vblank +
    GPU wait), scripts 5.2, Kurt 3.3 (firing), objects 7.1, effects 1.2, C3D_FrameEnd (both eyes'
    submission) 8.2, views+warm+arenas 0.5, unattributed 1.2; CPU 27.6 ms, GPU 17.5 ms, CPU waited
    on the GPU ~7.8 ms.** Kills 5 / 3, hits 160 / 46 (the nearest enemy, an XG 395 units off,
    stayed unhittable for most of both runs).
  - Same arena without combat (the L8 walk's GUNT_1 tail, 50 s, the scripts' enemy count at 40): 36.6 ms,
    27.3 fps -- so continuous fire costs ~2 ms a frame (Kurt's firing), bursts of kills and
    explosions take 1-2 s down to 20-21 fps.
- **What dominates:** the CPU. The frame is CPU then GPU, nearly serial (C3D_FrameBegin waits for
  the last frame's GPU): ~28 ms of CPU -- objects ~7, frame-end submission ~8, scripts ~5, Kurt's
  firing ~3 -- then the GPU's ~17.5 ms overlaps only part of it. Effects themselves are ~1-3.6 ms
  even in a burst; what an explosion adds is scripts (deaths) and submission (more draws). No fix
  tonight (owner).

### Pictures (the game's own left-eye readback, 400x480 targets; looked at)

- **LEVEL4 ride end** (`AT=62.35,2582.81,-392.90,90 ARENA=CMEAT_1 FIXED=1`, frames 120 / 400
  standing, 700 walking back; `cap-ridecap-L4/ride-sheet.png`): Kurt whole, feet and shadow on the
  tube floor in all three; no grey plane, nothing cut at the knees. **Right.**
- **LEVEL7 practice room, DANT_2** (the Fable T512C scene: XBANG killed at 40, AIM 101/-5, scope
  zoom stepped 0.7 -> 0.05, frames 650-1850; `cap-dant2cap-L7/`): the three bullseyes crisp red /
  white / blue at every zoom; side by side with T512C (the fix's own after) at 800 and 950 they
  match (`dant2-crop-T512C-left-mine-right.png`); none of the washed pink of the before. **Right.**
- **Start tunnel arch** (the Fable YA walk from CDANT_1, frames 30-750; `cap-tunnelcap-L7/`): the
  inner arch's left leg clean, no dark block; matches YA (after) and not XA (before) at 30 and 390
  (`tunnel-arch-crop-XA-YA-mine.png`). **Right.**
- (A first capture build wrote nothing: this tip's renderer only counts capture requests. The
  readback was ported and those three runs redone. The first DANT_2 pull returned BMPs left on the
  card by the 11-26 mip campaign -- quarantined as `cap-dant2-L7.STALE-from-earlier-sessions`;
  every picture above has its `screenshot: wrote` line in its own session.)

### Death reloads and a quit from the main menu

- `LEVEL=3 KILLAT=240 MENUPLAN=A/A/A/A/D,D,D,D,D,D,D,D,A`, HD on: five LEVEL3 loads, four deaths
  (the second in the scope) each followed by the main menu and Continue, the fifth death then Quit
  from the main menu. **`exiting after 5505 frames: menu Quit`, `--- session end ---`, FRESH; no
  failure line; 0 underruns.**
- **In use: flat.** After every teardown 848,552 / 848,504 / 848,480 / 848,504 / 848,480 bytes; at
  every level start 20.98 MB (+-1 KB). Load 14.64-14.85 s each time.
- **Heap top: flat across the reloads, but not at the first load's figure.** At teardown 21.59 MB,
  then 21.50 MB x4. At each level's start: **23.11 MB first load, then 29.52 / 27.84 / 29.52 /
  27.84 MB** (+6.4 / +4.7 MB), alternating, no trend, of a 33.77 MB cap. fix/3ds-heap-growth held
  the top at the first load's in Mandarine without HD (25.58-25.71); on the console with HD the
  step of ~5 MB on the first reload is back (the open HD-copies-table note in that entry is the
  likely cause; not measured).
- Unexplained: the reader's final line says 553 files, **1 failed**, between the last hold and the
  exit (no error line names it; likely a read cut by the quit).

### Item 7: the ATM log, crash dumps and errdisp (pulled read-only 08:11, nothing purged)

- Files: `.git/mdk-review/atm-evidence-2026-11-27/` (`atm-0811.log`, `artifacts-0811.txt`, 8 arm11
  + 2 arm9 dumps, errdisp 1-6, `DECODE.txt`; the 00:35 atm.log kept). ATM's clock: `t=` is ms
  since 1900 on an RTC ~8615 days fast (anchored on the logged 01:57 `cmd reboot`).
- **All 10 dumps are byte-identical to the set pulled 11-26 11:12** (`atm-retrieved-2026-11-26/`):
  no exception dump has been written since, so **neither the 11-26 13:2x-13:5x hang nor ~02:46 left
  one.** Decoded (Luma3DS v1.3): arm11 30-33 an unnamed `.3dsx` app, prefetch abort (IFSR 2,
  a breakpoint) at pc 001f8664 four times; 34 `Turok` (the t2k port) data abort; 35-36 an unnamed
  `.3dsx`, data abort writing VRAM (far 1f0bb800); 37 the perfect_dark port ("PD3DS: main: enter",
  a path string used as a pointer); arm9 00/01 aborts with no process name. errdisp 1-6: all the
  HOME Menu, FS not-found (0xC8804464 x5, 0xC8804478), the newest 11-26 ~11:52 -- not at a hang.
- **The ATM log at the 11-26 hang:** 13:30:00 `cmd screenshot decal-after-3`, 13:30:03 shot set
  committed, 13:30:04 one `http_accept` -- then nothing (not even ATM's own heartbeat) until the
  18:50 power-on boot. The ~02:46 wedge has rolled out of the 64 KiB log.
- **Reading:** the hangs are lock-ups, not caught faults (no dump), and the only timed evidence
  puts the freeze within ~4 s of an ATM screenshot commit with MDK running. That implicates ATM's
  live screenshot path, not the game; one hang, a correlation. Keep ATM screenshots banned.
  (Tonight's 15 cycles, no screenshots, no hang.)

### Not run / not verified

- New 3DS; HOME / lid sleep; the CIA; the fall and the stream (not on these routes); the L5 storm
  with Kurt on foot; whether the run-2 grenades were thrown (not logged).

### Verdict

- Everything the combined branch set out to fix measured fixed on the Old 3DS: 0 HD waits, 0 draws
  without HD, 0 underruns, 0 failed allocations on all six levels; core-0 reads in play 0 on every
  route run but one easter-egg pickup; loads 0.5-1.0 s faster; doorways equal or better than the
  per-branch numbers; the ride end, the practice-room bullseyes and the tunnel arch look right on
  hardware; a death/reload loop ends in a clean main-menu quit with in-use memory flat. L8 combat
  holds 25.6-26.3 fps over two minutes, lowest second 20.0 fps, never the teens.
- Open and flagged, none shown to be caused by this branch: the intermittent L5 MUSE_1 script
  stall (238/218 ms; 1 of 2 runs tonight, seen before on 12118fd0); the ~5 MB heap-top step on the
  first reload with HD; the SW_EWJ core-0 read.
- **MERGE TO MAIN: yes** -- with the L5 MUSE_1 doorway on the owner's playthrough list (look for a
  ~2 s freeze entering or leaving CMUSE_1); if it shows on foot, it is a scripts bug to bisect.
- **Commit:** this one (ledger only). Instruments stay on `throwaway/final-pass-hw` (c57dcbf0,
  a742dab2, 56a48d98, ad4c564a on the load-overlap-hw merge and b545cc32's pick).
## 2026-11-27 -- level load: the orig pack's name index is a build-time table (branch perf/3ds-byname-index): KEPT

- **What:** `romfs:/orig/byname.bin` (`mdk_core/src/formats/byname_index.h`), written by
  `mdk_3ds/tools/byname_index.py`, which `stage_romfs.sh` runs on the staged `byname.txt` and
  `manifest.txt` every build (stdlib only; a failure stops the build). It holds byname.txt's
  rows cut by level, joined with the manifest's source sizes: a 320-byte header (stamp + one
  slot per level), then per level a block of an arena table, 20-byte rows in file order, a
  name-sorted row list and a string block (~42-54 KB a level, 263 KB in all). The game reads
  the header and its level's block (two checked reads) and the block IS the index: binary
  search by name, no parse, no per-row allocation (`game/orig_byname.{h,cpp}`). What depends
  on the loaded level (arena name -> palette object, the corridor/owner collision rule in
  file order) and on the SD card (the HD pack's content keys, which ship apart from the
  .3dsx) is still joined at load: ~1300 map finds, no file read. The orig and HD manifests are
  now read whole in one read (they were read with fgets line by line) and the orig one hashed.
- **Stamp / fallback:** the header carries the size and FNV-1a 64 of manifest.txt and
  byname.txt. At load the manifest's are checked against the bytes just read; byname.txt is
  checked by its size (hashing it means reading it -- the cost removed; the table is remade
  from the staged text every build, so a same-size edit needs a hand-edited RomFS). Any
  mismatch, a bad header, a short read, a block whose FNV is wrong, or no table: logged
  `orig: byname.bin REFUSED (<why>); the index is built from byname.txt`, and the same block
  is made from the text (`BynameIndex::buildBlock`, byte-identical to the writer's).
- **Measured** (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, default toggles, HD
  from RomFS, `AUTOQUIT=30 LEVEL=n HDROMFS=1 PROFILE=1`, `hw_cycle.sh --profile`, all FRESH,
  pushes verified by transfers.log). A = `throwaway/byname-hw` 75ac76f4 (the load probes of
  `throwaway/load-overlap-hw` + the combined tip 71962017), B = A + this branch (5d049b8c).
  L3's before is the load-overlap run (`throwaway/load-overlap-hw` 45a37f4a, the same code on
  this path; not re-run, to keep the appliance for the final pass):

  | level | name index (ld-byname) | run start -> level data (manifests) | level: loaded in |
  |---|---|---|---|
  | L3 | 2533 -> **66 ms** (45.9 ms in the loader) | 4423 -> 3107 ms | 14236 -> **11042 ms (-3194)** |
  | L8 | 2543 -> **69 ms** (60.3 ms in the loader) | 4382 -> 3374 ms | 14785 -> **11374 ms (-3411)** |

  About 3.2-3.4 s (22-23%) off every load: ~2.47 s the index, ~1.0-1.3 s the manifests' one
  read (the old fgets reads were a file-system request per stdio buffer). Same answers on the
  console: `793 textures, 634 with an HD copy` (L3) and `826, 493` (L8), as before; the same
  window resident (90 / 65 files), linear free at the first frame L8 12,945,664 both; heap in
  use at the first frame L8 22.19 -> 21.98 MB; play frames unchanged (L8 steady 31.37 ->
  31.17 ms).
- **Other levels:** the old cost was the whole file's parse, level-independent: 2.53-2.64 s
  measured on L3, L7, L8 (items 12/13 entry). L4-L6 were not run on the console; their
  tables are checked on the host (below) and loaded in Mandarine for L3.
- **Host proof** (`tests/formats/byname_index_tests.cpp`): the old loader kept VERBATIM as
  the oracle. Real levels 3-8 (the built pack): every (palette, name) key gives the same orig
  file, source size and HD file, no key more or less, and the same (arena, HD file) window
  list in order (L3 793 answers ... L8 826); python block bytes == C++ `buildBlock` bytes. A
  rule-hitting set on level 3's real arenas (corridor/owner collisions both ways, duplicate,
  unknown arena, other level, paged strip, no size, no key, case, 600-char line, five fields,
  no final newline). Stale/bad tables (other manifest, byname.txt changed, truncated, header
  only, bad magic, bad version, corrupt block, none) all fall back with the oracle's answers;
  neither file gives no index. Mutation check: disabling the corridor rule fails 4 checks.
- **Emulator:** Mandarine r1.2.1 (md5 0d2adab6), `DISPLAY=:99`, `emurun.sh --secs 40
  /tmp/kilo/byname/B-L3.3dsx`: `orig: byname index 793 textures, 634 with an HD copy
  (byname.bin: 1290 rows, 17 arenas, 42540 bytes in 2 reads)`, loaded, frames ran.
- **Checks:** Linux build 0 warnings; tests/formats 200,926 checks, 0 failures; tests/scripts
  all cases match the oracle; tools/check.sh ALL GATES PASSED (smdh SKIP, no .cia); 3DS build
  0 compiler warnings (the 2 make jobserver notices are pre-existing). Independent read-only
  review (differential fuzz of the old/new/python parsers, 400 cases): no bugs; acted on --
  `OrigByName` not copyable (pointers into its own map), one shared line splitter for the
  manifests and the text index, comments; recorded -- byname.txt checked by size only, and a
  line with a NUL byte is now skipped whole (no pack has one).
- **Found on the way (the exporter caches):** a copied `build-*-etc1/.work/exporter-host`
  keeps `.d` files whose rule targets name the OTHER tree's absolute object paths, so make
  never ties this tree's objects to the mdk_core headers and a header change reuses a stale
  object (the "stack smashing" exporters on the combined tip). -MMD does list the headers;
  the copy breaks it. Moved aside here and rebuilt clean; the exporter Makefiles unchanged.
- **Not verified:** New 3DS; L4-L7 loads after the change on the console; HD from SD (the
  runs read the HD pack from RomFS; the SD manifest takes the same one-read path); a refused
  table on the console (host-tested only).
- **Logs:** `/tmp/kilo/byname/{A-L8,B-L3,B-L8}.{log,session.log,cycle.txt}`,
  `/tmp/kilo/vram-load/C-L3.session.log`, `/tmp/kilo/byname/emu-B-L3.txt`.
- **Commits:** e01b39db (code, tests, docs) and this one (ledger).

## 2026-11-27 -- Findings write-up (docs/FINDINGS_2026-11-27.md) and vault notes

**What:** one-page summary of the overnight findings in `docs/FINDINGS_2026-11-27.md`; the same findings written to the Obsidian vault (seven pattern notes under `30-architecture/patterns/` and `10-projects/mdk-sdl/findings/2026-11-27-overnight-findings.md`).
**Why:** owner asked for the findings documented in the vault and in the repo.
**Evidence:** the ledger entries it summarises; owner confirmation on the New 3DS of main 06fae827.

## 2026-11-27 -- 3DS run controls: run toggle (ZL/SELECT), run button (ZR), C-Stick walk, SWAP STICKS, controls.ini v2

**What:**
- **Run toggle** on ZL and SELECT: each press flips Kurt's run (the game's turbo). Presses count only while Kurt is played (not in the pause menu, the strike, the main menu or the fall); the edges are tracked every frame and start "all held" at level entry, so a button held over from a menu is not a press. The toggle lasts the session (death, reload, next level keep it). `input3dsRun` in `mdk_3ds/src/platform/input_3ds.cpp`.
- **Run button** on ZR: held, it inverts the toggle (off + ZR = run, on + ZR = jog); released, the toggle. ZR no longer fires; fire is R.
- **SELECT left the pause menu** (open, close, cheats close, strike skip): START only. With no menu (fonts failed) the way out is **START held 2 s** (was START+SELECT).
- **C-Stick (New 3DS)** walks by default: eight 45-degree sectors past a 0.25-of-reach dead zone, ORed into X/B/Y/A's walk; the circle pad keeps looking. In the sniper scope forward/back come from the buttons only (as before), so the stick's forward/back does nothing there.
- **SWAP STICKS**: pause-menu row 27, `config.ini swapSticks`; circle pad walks, C-Stick looks with the pad's exact look curve/rate. (Row numbering updated 2026-12-29: it was the last setting row when this was written; `3D STYLE` is now row 28 (`config.ini stereoStyle`) and `800PX MODE` row 29 (`config.ini wideMode`), both appended after it, so it is no longer last -- see the 2026-12-29 entry.) On an Old 3DS the row is shown disabled ("NO C-STICK", greyed, inert) and the setting is ignored by the mapping. Per-model code: `APT_CheckNew3DS` only.
- **controls.ini v2**: new actions `run_toggle=ZL+SELECT`, `run_hold=ZR`; defaults `fire=R`, `turbo=none`; a `version=2` line. A file without it is version 1 and is migrated by value: `fire=R+ZR`->`R`, `turbo=ZL`->`none`, `zoom_in=none`->`X`, `zoom_out=none`->`B`; any other value is the owner's and is kept (a shared button with the run is logged, not changed). The migrated file goes to `controls.ini.new`, the old file is renamed (bytes untouched) to `controls.v1.ini`, the new one renamed into place; any failure leaves the old file and migrates in memory only. Every change is logged.
- **C-Stick and IRRST**: no `irrstInit` added. libctru 2.7.0's `hidInit` tail-calls `irrstInit` when its weak `hidShouldUseIrrst()` (= `APT_CheckNew3DS`) says so, and `hidScanInput` calls `irrstScanInput` and ORs `irrstKeysHeld` -- checked with objdump of `hid.o` in the linked `libctru.a`. So one `hidScanInput` still covers it. The vault note `3ds-cstick-requires-irrstinit` (tsunami-2010, 2026-07) is out of date for this libctru.
**Why:** owner request 2026-11-27 ("the Original 3DS does not have enough buttons"; ZR "once the finger is lifted stops running or conversely has kurt do his regular jog when pressed and the run toggle is on"; C-Stick walk; SWAP STICKS New 3DS only; old controls.ini fixed in code, not on the SD).
**Evidence:**
- Host tests `tests/scripts/input_3ds_tests.cpp` (`PASS Input3dsMap`): toggle on ZL and SELECT (press vs hold, no flip while not playing, held-over press), ZR both ways, ZR not fire, C-Stick walk (4 directions, diagonals, 38/39 dead-zone boundary, sector edges, resting stick, buttons kept, no stick on an Old 3DS), swap on/off, swap ignored without a C-Stick, swapped look bit-identical to the pad's at five tilts, migration (the owner's file, customised v1 file, v2 file untouched, bad version line, run actions parse). `tests/formats/lighting_tests.cpp`: SWAP STICKS row, disabled without a C-Stick, config round trip, "NO C-STICK" has FONTSML glyphs.
- Checks: Linux build 0 warnings; `tests/formats` 200,906 checks, 0 failures; `tests/scripts` 1016 PASS, 0 FAIL, 0 warnings; `tools/check.sh` ALL GATES PASSED (smdh SKIP, no .cia; the worktree needed the ignored `logs/ralph/disabled` marker); 3DS build 0 compiler warnings.
- Mandarine r1.2.1 (md5 0d2adab6), `DISPLAY=:99`, `mdk_3ds/tools/emurun.sh --display 99 --secs 20 --seed-sdmc <old controls.ini>`: boots to the main menu (`flow: screen=1`), logs `controls: ... loaded (version 1)`, `controls: migrated version 1 -> 2: fire R+ZR->R turbo ZL->none zoom_in none->X zoom_out none->B`, `the old file kept as controls.v1.ini`; the emulated SD's `controls.v1.ini` is byte-identical to the seeded file and `controls.ini` is the v2 table. Log `/tmp/kilo/run-controls/{emurun.txt,mdk.log,boot.png}`.
- Independent read-only review: no High. Acted on: the rewrite truncated `controls.ini` before writing (now temp + rename, backup by rename), a failed/over-long read is never rewritten, the held-over edge from the main menu/fall, the scope note, stale docs (`docs/HD_TEXTURES_3DS_SPEC.md`, `docs/CONTINUATION.md`), the `static_assert`. Not changed: `SPEC.md` 7.9 still says SELECT opens the menu -- SPEC.md is a protected contract file, left for the owner.
- Player build (no harness): `hw-logs/mdk-run-controls.3dsx`, md5 in `hw-logs/mdk-run-controls.md5` (not committed).
**Not verified:** any button feel (the owner tests on the New 3DS); the C-Stick's real reach (normalised by the circle pad's 155, unmeasured); an Old 3DS; the menu row drawn on hardware.
**Commit:** feat/3ds-run-controls (this commit).

## 2026-11-27 -- SPEC.md 7.9: the menu opens with START only

**What:** SPEC.md 7.9 now says START opens and closes the pause/settings menu, SELECT is the run toggle, and with no menu fonts START held for two seconds quits.
**Why:** owner, 2026-11-27: "the menu should open up with the start button only" (matches feat/3ds-run-controls 04109ba2). Protected file edited with the owner's explicit approval in chat.
**Evidence:** the code already behaves this way (input_3ds_tests run-toggle and menu cases).
## 2026-11-27 -- The mirror panels show the mirror panorama, not white (branch fix/3ds-mirror-sky)

- **Owner report (New 3DS, main c0a214b7 / code 06fae827):** "the mirrored panels in level 2
  aren't working properly ... all that shows are white panels" (LEVEL6, the rooms whose
  panels show the sky as a texture that shifts with the camera).
- **Root cause -- never implemented, not a regression of the ETC1 sky:**
  - `mdk_core/src/render/material_resolver.cpp:140-150`: a mirror (colours 990-1010,
    MIRRLOW...MIRRHIGH) resolves to `Pass::Mirror` with NO texture, colour white and a row
    shift -- the oracle's `Material.Mirror(rowShift)`, which only its mirror program can draw.
  - `mdk_core/src/render/surface_cache.cpp:162-181` (`flatColourId`): like every flat
    surface, that white became a 1x1 white texture.
  - 3DS: `c3d/06_draw.inc` prepareDraw had no `Pass::Mirror` branch, so the mirror drew
    that white texture; `c3d/03_eye.inc:145` said so ("there is no mirror panorama").
  - Linux: no mirror program either (`mirror.frag` was listed in CMake but never written),
    so the Linux build drew the same white panels -- it was NOT a valid reference. Its
    `main.cpp` also handed the mirrors the sky instead of the DTI's second panorama
    (LEVEL5/6), unlike the C#'s `Viewer.CreatePanorama`.
  - The oracle: `Renderer.cs:1082-1092` binds the MIRROR panorama for a mirror and draws it
    with `shaders/mirror.hlsl`: the panorama cell in the direction camera->pixel, `row_shift`
    rows lower/higher, rows wrapping.
- **What (3DS, PICA200 only, no per-frame CPU work):** one CUBE MAP per row shift the
  level's arenas use (LEVEL6: -80,-40,0,40,80; LEVEL3/8: one; LEVEL5: three; LEVEL4/7: none),
  128x128 RGB565 faces of the mirror panorama, built at level load before the HD window is
  sized (`mdk_core/src/render/mirror_cube.{h,cpp}`, `level_load_3ds.cpp buildMirrorCubes3ds`,
  `render/render_c3d_mirror.h`). A mirror draw goes through its own program --
  `shaders/mdk_mirror.v.pica` when the command list is plain, `mdk_mirror.g.pica` when it is
  already in geometry mode (lighting on), so a mirror never splits the list -- whose texture
  coordinate is `position - camera` (texcoord0 + texcoord0w) for texture unit 0's cube lookup:
  the oracle's per-pixel direction, interpolated exactly. Nearest, no light, no haze, opaque
  (index 0 is palette[0]'s colour, as mirror.hlsl). A model's mirror value no arena uses
  (LEVEL6's XF and XBSHARK carry 995-1010) takes the nearest cube (<= 20 rows off) rather
  than one cube per value. MIRRORS toggle off: mirror draws skipped (as on Linux).
- **What (Linux):** `mdk_linux/shaders/mirror.{vert,frag}` (port of mirror.hlsl), a pipeline
  for `Pass::Mirror`, `drawMirror` in `vulkan/12_draw.inc`; `main.cpp` uses the DTI's own
  mirror panorama (`Dti::hasOwnMirrorSky`).
- **Cost:** 960 KiB of linear in LEVEL6 (5 cubes; 192 KiB each), ~430 ms of level load on
  the Old 3DS (`mirror: 5 of 5 cubes ... 960 KiB, 433.8 ms`). Per frame: the mirror draws
  themselves, one textured pass, as before.
- **Tests:** `tests/scripts/mirror_cube_tests.cpp` (PASS MirrorCube, PASS
  MirrorRowShiftsOfTheRetailLevels): every cube texel's direction looks up as itself through
  the PICA/OpenGL cube convention written out independently; cells vs the oracle's libm
  mapping (98296/98304 exact, all within one cell); shift and wrap vs mirror.hlsl; a draw finds
  its own shift's cube, else the nearest; index 0 kept; the retail census.
  `tests/scripts/c3d_frame_test.sh`'s stage0 check follows the extracted `buildStage0Variants`.
- **Evidence (scene: LEVEL6 OLYM_7, Kurt teleported to -2200,2440,-2900 yaw 0, frame 600):**
  - Old 3DS appliance (old3ds-lan167, Old 3DS, 268 MHz, stereo on -- both eyes read back),
    harness builds over keep/2026-11-27/throwaway-smoke-final-hw, `hw_cycle.sh --once`, all
    FRESH: BEFORE (main's code) white floor and walls in both eyes; AFTER (console config,
    240x400 targets) and AFTER with `TOGGLES=enableLighting=1;enableEdgeSmoothing=1`
    (480x400 targets, lighting on: the geometry-mode program) the panels show the green-lit
    mirror panorama in both eyes, matching Linux.
  - Mandarine r1.2.1 (md5 0d2adab6), `DISPLAY=:99`, `emurun.sh --secs 150`, lighting off:
    before white, after the panorama (`mirror programs: ready`, `mirror: 5 of 5 cubes`).
  - Linux headless `--level=6 --arena=OLYM_7 --at=-2200,2440,-2900,0`: before white, after
    the panorama, original and `--enhanced`.
- **Checks:** Linux build 0 warnings; 3DS player build (clean, exporters rebuilt) 0 compiler
  warnings; `make -C tests/scripts test` rc 0 (C3dFrame 66 checks, 166 arms red); tests/formats
  200,928 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (smdh SKIP, no .cia).
  Independent read-only review: no blocking defects; acted on
  -- model mirrors take their direction from their own (untransformed) position as the oracle
  does, the census reads PEN_n names, no cubes are made without the programs, the mirror
  Lines path on Linux, an R2 pin, the loop modulo replaced by a bounded wrap; recorded -- both
  eyes use the centre camera for the direction (the oracle has no stereo), float24 precision of
  `world - camera`.
- **Not verified:** the New 3DS; LEVEL3/5/8 mirrors and LEVEL6's XF/XBSHARK on hardware; the
  geometry-mode program is inferred from `lighting=1` (no per-draw counter); the face size
  (128) is a memory choice the owner may want to A/B.

## 2026-11-27 -- HOME-menu banner: the approved v3 kept in `banner/` (owner's backup)

- **What:** `banner/` committed: `v3/` (the approved HOME banner `mdk_banner_v3.bnr`, its
  CGFX, the self-contained generator zip that rebuilds the `.bnr` byte for byte, a preview
  and README), and the source audio `mdk_clip.wav` with its Audacity project. `Mdk12.flc`
  (a copy of the game's title FLIC) stays ignored, as `banner/.gitignore` says.
- **Why:** the owner's art project for MDK's HOME-menu banner, approved on their New 3DS as
  test title "R3-a MDK ship" (0xF7A58): faces the camera like Forsaken's banner, no flicker at
  pose changes, plays once and holds. Committed as the owner's online backup.
- **Evidence:** v2 froze HOME (30 meshes / 29 animated members); bisect on the owner's console:
  T2K's model + v2 sound ran, v2 model + T2K sound froze; Astra's 4-mesh rebuild ran but
  rotated, flickered (HOME interpolates the keys) and looped; v3 fixes all three. Details in
  `banner/v3/README.md`. The other candidates (v1, v2, Astra's, test rounds) were deleted on
  the owner's word.
- **Not done:** the MDK CIA does not use it yet. `mdk_3ds/Makefile` hands `cia/banner.png` to
  `makerom -banner` (a PNG, not a CBMD) -- fix at the CIA step, with the SMDH banner flag.

## 2026-11-27 -- Production CIA: the approved banner is built in (branch feat/cia-banner-v3)

- **What:** `make -C mdk_3ds cia` passes `banner/v3/mdk_banner_v3.bnr` (CIA_BANNER) to
  `build_cia.sh` / `makerom -banner`; the unused `mdk_3ds/cia/banner.png` is removed.
  `build_cia.sh` refuses a banner that is not a CBMD with a CWAV block.
- **Why:** owner: "make this banner part of the build process because we will need a way to
  create production cia files". The build used to hand makerom a 256x96 PNG as the banner;
  makerom copies it into the ExeFS as is, so the HOME Menu would get bytes it cannot read.
- **Evidence:** clean `make -C mdk_3ds cia` in the worktree: `mdk.cia` 236,569,536 bytes, the
  v3 .bnr found byte for byte inside it; `gates_smdh` CONTRACT CLEAN (16 language slots);
  `tools/check.sh` ALL GATES PASSED; `make -C tests/scripts test` 995 PASS 0 FAIL;
  `build_cia.sh` with the old PNG exits 2 naming the problem.
- **Not done:** the MDK CIA has not been installed on a console (owner: CIA testing is the
  final step). SMDH flags unchanged (0x141, the same flags the approved test title used).
## 2026-11-27 -- Moving platforms: Kurt and the camera drawn with the platform (FrameBlend's Kurt half; branch fix/kurt-platform-steady)

**What:** ported the C# FrameBlend's second half (`class FrameBlend` in `mdk_core/src/game/frame_blend.{h,cpp}`: Record/Turn/Update/KurtAt/TransformOf/PositionOf, the C# 1.1.1 = 1.2.6 Kurt half) and drew both frontends through it: Kurt's sprite at `frameBlend.feet()`, the follow camera with `FollowCamera::blend(feet, yaw)` (ported earlier, never wired), every object and the ridden board at `frameBlend.transformOf` (what Kurt drives moved by his lag, the rest between ticks), the ropes the same (`RopeView::draw` takes the blend). `Player::mouseLook` returns its turn for `FrameBlend::turn`. A fixed-step Linux run is the C#'s Blending.Off (each frame the step's own), so the frame goldens are untouched.
**Why (the owner's report, New 3DS):** "when kurt rides platforms that move on an invisible track/spline path the platform begins to jiggle rapidly and kurt sinks in to it". **Root cause:** a render-path mismatch, not gameplay. The frontends drew the objects BLENDED between the scripts' 1/30 s ticks (`obj.transform_at(runtime->tick_blend(pending))`, `main_3ds.cpp` and `mdk_linux/src/main.cpp` object pass) but Kurt and the camera at the last 1/60 s STEP (`kurtSprite.draw(..., player.feet, ...)`, the camera from `follow.update` only) -- FrameBlend's Kurt half was "deferred" (the old `frame_blend.h` header said so). So the platform was drawn up to a whole tick BEHIND the Kurt standing on it, by `(1 - tick share) x its speed per tick`, and the tick share changes every frame. At the 3DS's uneven 20-35 fps it takes any value from 0 to 1, so the platform jiggles under a steady Kurt and camera, and while it moves down (or toward the camera) his feet are drawn inside it. Linux has the same code (at a 60 Hz vsync it alternates between two shares: a smaller 30 Hz shimmer). The gameplay is not involved: Kurt's per-step position on the platforms already equals the C# oracle (goldens L3_plat_keeper, L6_plat_gun, L7_plat_tank, all PASS before and after).
**Evidence:**
- C# oracle: `tests/scripts/blend_probe` (FrameBlend.cs itself, built against upstream C# 1.2.6, `git archive 1094e273`) and its C++ twin `tick1 dump blend` (`kurtBlendDump`), frames at 33,41,29,37,52,34,31,45 ms. The C++ equals the C# at 1/64 unit on L7's tank (127 frames on it, 0 differing lines: now golden `L7_blend_tank.txt`), L3's hover ship (309/310 lines) and L6's lift (294/300); the few others are the carrier's place 1/64 apart (`frame_blend::lerp`'s twice-rounded arithmetic, frame_blend.cpp's documented 1-ULP gap), never Kurt.
- Kurt minus his carrier as drawn, frame to frame (`tick1 dump blend-legacy` = what the frontends drew before): L6 lift: legacy Kurt drawn from 3.0 above the lift's origin down to -1.0 (4 units into it), changing by up to 18.8 units from one frame to the next; after: 3.000-3.031, at most 1/64 a frame (C#: the same). L3 hover ship: legacy offset z -0.14..0.78 and x -1.30..0.08, up to 1.16 units a frame; after 0.344-0.359, 1/64 (C#: the same). L7 tank legacy up to 1.03 a frame, after 1/64. L6 flying gun legacy up to 1.63, after 1/64.
- Regression tests: tick1 `FrameBlend L6 lift` / `FrameBlend L3 hover ship` (Kurt slips at most 2/64 on his carrier; the legacy draw must slip more, so the check sees the defect: 1201/64 and 74/64) and `L7_blend_tank` (byte-equal to the C# probe); `tests/scripts/frontend_frame_blend_test.sh` (both frontends draw Kurt at `frameBlend.feet()`, objects/board at `transformOf`, `follow.blend` with the blend's feet, `record` after the step's `follow.update`, `turn`, `reset` per level) -- fails on main d033cac4's frontends, passes now.
- Cross-reference (coordinator): not the class of the LEVEL4 ride-end fixes. eaef0d79/d4438bb5/fad0feab are arena depth-ordering (the camera arena drawn over an overlapping one); a5e477b2 is the board's nudge through `shove`; a81659cc (stand on platforms' triangles, upstream e1fde558) is complete for moving platforms -- its one upstream follow-up, 7f0dfca8 (a kept Kurt over his platform in the air), is already ported (`ScriptRuntime::carryKurt`), and the per-step platform goldens equal C# 1.2.6. None of them touches when Kurt is drawn against the objects; this does. Kurt "sinking into geometry while walking" is a separate cause (next entry).
- Linux headless, the L6 lift at real frame times (`--level=6 --arena=OLYM_8 --at=-1658,3381,-1869.9,0`, frames 120/125/130): Kurt drawn standing on the lift, the frame otherwise as before (looked at frame 130).
- Checks: Linux build 0 warnings; 3DS player build 0 compiler warnings; `make -C tests/scripts test` rc 0 (1022 PASS, 0 FAIL); `tests/formats` 200,944 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (gates_frames unchanged -- the fixed-step captures are Blending.Off; smdh SKIP, no .cia).
- Independent read-only review: the 3DS `frameBlend` was used inside `spawnPlayer` before its declaration (moved up beside `follow`; now `reset(player)` after the spawn and the save's restore, which also draws Kurt where he stands before the first step instead of at the origin), a driven object's rope moved both ends by the lag (now only the carried ends, as `FrameBlend.Carried`), the source gate's order check now also needs the record inside the step loop, the legacy dump draws the board blended as the old frontends did. Found fine: the port against FrameBlend.cs, both frontends' order, paused/strike/cutscene/sniper/bomber/XD2/board, reloads (no dangling carriers), `--fixed-step` byte-identical.
**Not verified:** no hardware run and no emulator run (the appliance lock was held by the mirror work all session; Mandarine was occupied by other projects' instances, and the one-instance rule kept it off): the jiggle's absence on a 3DS is shown by the per-frame arithmetic and the C# oracle, not on a screen; the frame-rate cost is a handful of lerps a frame (unmeasured). The yaw half of `kurtAt` (a turning carrier) is compared with the C# on L3's hover ship (yaw columns equal) but not pinned by a golden.
**Commit:** fix/kurt-platform-steady (this commit). Player build (no harness) `hw-logs/mdk-kurt-platform-steady.3dsx`, md5 in `hw-logs/mdk-kurt-platform-steady.md5` (not committed).
## 2026-11-27 -- Kurt's sprite cut by geometry while walking: root cause found, NOT fixed (owner decision; branch fix/kurt-sprite-depth)

**What:** investigation only, no code change. The owner (New 3DS): "kurt/kurts sprite needs to not sink in to geometry at all. I noticed that when he walks through some areas that happens."
**Root cause:** the C# port's depth rule for Kurt's sprite, which the C++ copies exactly. Kurt is a camera-facing sprite depth-tested at his feet's depth; the ONLY thing that brings it in front of the world is `KurtSprite::floorDepth` (`mdk_core/src/game/kurt_sprite.cpp:1154-1186`, `kFloorBelow` at :40): it pulls him in front of a surface only when it is a FLOOR (ArenaSpace::floorCrossing) at most 0.5 units above his feet. Walls are never considered and higher floors are rejected. The sprite is ~3 units wide at the follow camera's distance but his collision box is +-0.6, so walking along a wall his gun arm or side goes into the wall and is hidden; stepping down a ledge higher than 0.5 the edge he left hides his legs. Same rule in the C# (`src/Mdk.Game/Kurt/KurtSprite.cs:236-256`, FloorDepth) and upstream C++ (`origin/main:src/game/kurt/KurtSprite.cpp:275-290`). The original (MDKD3D.EXE, per the C#'s own comments; not re-checked in Ghidra, the ReVa connection was down) has no depth buffer: Kurt is drawn after his BSP leaf's floor, so those surfaces never cut him.
**Evidence** (Linux headless, a temporary per-frame probe ray-casting the eye to every second opaque sprite pixel against the drawn arenas, confirmed against the renderer by capturing each frame normally and with Kurt on top; kept, with the pictures, in `.git/mdk-review/kurt-sprite-depth-2026-11-27/`):
- 36 scripted walks on levels 3-8 (3000 frames each) plus 3000 random floor starts with 260 frames of walking and turning.
- Not gameplay: his feet are at most 0.5 below the floor while walking (the walk's 0.5 lift, C# and C++ alike; two single frames at 0.85/0.79).
- Walls hide him in ~80% of the affected on-floor frames (491/605 L3, 498/499 L5, 494/686 L6, 496/631 L8); sloped and floor edges most of the rest. Ledges: L3 HMO_5 near (-193,2106,-450) 1820 hidden pixels at 640x480; L4 MEAT_3 near (-18,2242,-181); L5 MUSE_5 near (558,184,-2168).
- Places: L3 HMO_1 (ramp wall, x~93.4, y 449-491), HMO_4/5/6, CHMO_8; L4 MEAT_1 (start tube: both arms in the walls); L5 MUSE_2/3; L6 OLYM_4/7; L7 DANT_1; L8 GUNT_1.
- The C# oracle does the same: `--level=3 --at=93.0,452,145,80 --walk=1 --wait=1` ends with Kurt at (93.39,467.25,125.4) in both, the wall cutting his gun arm (`wall_cs.png` C#, `wall_cpp_hid.png` C++, hidden pixels magenta); the ledge case likewise (`ledge_cs.png`, `ledge_cpp_hid.png`).
- A model of the original's BSP draw order says most of those frames would show him whole (486/605 L3, 409/499 L5, 557/686 L6, 421/631 L8); the ledge and raised-block cases are real occlusion there too.
- Not the moving-platform jiggle (fix/kurt-platform-steady: a render-blend mismatch), not the LEVEL4 ride-end arena layering (no affected case had Kurt and the camera in different arenas), not a 3DS-only depth issue (same shared draw call; the PICA depth map's precision is negligible at these distances).
**Recommended fix (needs the owner's go -- it moves the picture away from the C# on both targets):** replace the "floor at most 0.5 above his feet" test with the original's draw order: a surface on a ray from the eye to the sprite may hide Kurt only if a BSP splitting plane separates it, on the eye's side, from Kurt; everything else is pulled behind him. In `floorDepth` terms: consider every face (walls too), choose by that BSP test instead of the 0.5 rule. A few segment walks a frame; one open question is which point of Kurt orders him (feet, or feet + 3).
**Not verified:** no fix, so no regression test or gate run for this entry; no emulator run (other projects' Mandarine instances were running) and no hardware run; the original's behaviour is from the C#'s comments.
**Commit:** fix/kurt-sprite-depth (this commit, docs only).

## 2026-11-27 -- cleanup: the C# original, the ralph loop and their leftovers leave the tree

- **What:** removed `src/`, `Directory.Build.props`, `MdkSdl.slnx`, `publish.bat`, the HLSL
  `shaders/`, `assets/` (the C# icon), the C# test projects and `tests/Shared`, the 26
  `tests/*_test.sh` that drive the C# binary, the C# probes `tests/scripts/*_probe/` (with
  `blend_probe`, merged in from main at `c9705c80`; its golden and tick1 checks stay), the C#
  CI workflow, `tools/{publish.sh,gen_icon.py,gen_opcodes.py,godot-reference/}`, upstream's
  `docs/architecture.md` and `docs/media/`; `ralph/`, `ralph-pi.sh`, the loop's service,
  watchdog, retired Muse script, qwen-slot reclaimer, review-state machine, model resolver and
  their test, `.kilo/`, `docs/KILO_RALPH_LOOP_POLICY.md`, two Qwen handoffs and the
  2026-11-05 loop directive. `tests/frames/capture_oracle.sh` builds the C# from `d5bb66ec`
  in history by itself; `gates_batch_integrity.py` drops the loop's markers and the
  parked-Muse check. AGENTS.md §0 and SPEC.md (header, G6, §1.3, §3, §6.2, §11,
  §12, §13, risks) say the C# is upstream 1.1.1 and keep the implement / gate + independent
  review / fix / commit discipline without the loop's scripts. README says where C#
  citations (`Player.cs:123`, `tests/Mdk.Game.Tests/...`) and the probes now live.
- **Why:** the owner (2026-11-27): the C# original is gone from the project, upstream is the
  reference, and the ralph loop, `publish.bat` and `Directory.Build.props` are not needed.
- **Evidence:** no C++ test ran the C# (the host suites compare against pinned goldens);
  `src/`, `shaders/`, `assets/`, the props and the C# tests were byte-identical to
  `d5bb66ec`. Linux `cmake` build 0 warnings, its L3 frame equal to the pinned `cpp=` hash;
  `make -C tests/formats` 0 failures; `make -C tests/scripts test` green; `tools/check.sh` all
  gates passed (SMDH skipped, no CIA); `make -C mdk_3ds` built `mdk.3dsx`; an independent
  read-only review of the diff found no blockers (its doc nits fixed).
- **Kept, owner to decide:** `SPEC-COMPLETION.md` (the loop builder's brief, but the ledger,
  SPEC 7.9 and the frame gate cite it; protected), `.github/FUNDING.yml` (upstream author's
  sponsor link). Kept on purpose: `docs/HANDOFF_MUSE.md`, `docs/CONTINUATION.md`,
  `docs/PROGRESS_LOG.md` (C++ code and tests cite them), `docs/formats.md`,
  `docs/original-engine.md`, `docs/modding.md` (the 3DS HD tools cite it).
- **Commit:** branch `chore/remove-legacy` (not merged, not pushed).

## 2026-11-27 -- SPEC-COMPLETION.md folded into SPEC.md §15 and removed; upstream's C++ is the reference

- **What:** `SPEC.md` §15 (new): references (upstream's C++ 2.x on `origin` is the behavioural
  oracle from now on -- owner 2026-11-27; C# citations are provenance for upstream 1.1.1
  `d5bb66ec`; the original MDKD3D.EXE for what upstream never implemented), the ground rules
  (never weaken a gate/test/golden; goldens and reference frames only from the reference source;
  no blind ports; no Old-3DS timing claims without hardware; honest reports; commit verified
  batches), the left-alone list (alarm, opcodes 240/241/244, 248, 5), the remaining work (RE gap
  sweep, Linux P6 leftovers, hw.sleep-resume, hw.cia-boot, P8's closing sweep) and what "done"
  means. §12's fidelity dimension and §14's drift risk now name upstream's C++. The
  `gates_batch_integrity` mission markers moved from SPEC-COMPLETION.md to SPEC.md, and it
  leaves the protected list; citations in the frame gate/tests/docs point at §15.
  `.github/FUNDING.yml` (upstream's sponsor link) removed.
- **Why:** owner: "what is missing from our current spec?" -> fold the parts that still matter,
  drop the loop brief; "dont need" FUNDING.yml; "moving forward, if we need to cross reference
  upstream, its going to be upstream's C++ code since its newer".
- **Evidence:** `gates_batch_integrity.py` PASS and `--self-test` PASS with the markers in
  SPEC.md; checks below.
## 2026-11-27 -- Mirror cubes: 512x512 ETC1 faces baked at build time (branch feat/3ds-mirror-cubes-512)

- **Owner decision:** mirror cube faces at 512x512 ETC1 (the sky's full source resolution),
  baked at BUILD time into the build's data and read whole at level load; one size for both
  console models.
- **What:**
  - `mdk_core/src/render/mirror_cube.{h,cpp}`: THE BAKED CUBES -- the file format (64-byte
    header: magic, version, size, ETC1, row shift, face bytes, stamp; six faces in the
    PICA's tiled ETC1 order), `mirrorPanoramaStamp` (FNV-1a 64 over the panorama, palette,
    wrap/horizon/offset, size, version), `mirrorBakedHeaderWrite/Accepts`, `mirrorBakedPath`.
  - `mdk_3ds/tools/arena_etc1/arena_tex_export.cpp`: `exportMirror` writes each shift's six
    512x512 faces (RGB, row 0 = the face's first memory row) from the console's own
    `mirrorCubeCells`/`mirrorCubeFace`; `arena_etc1_convert.py convert_mirrors` encodes each
    face with tex3ds (`-f etc1 -q high -z none`, no mips), checks and strips tex3ds' header,
    writes `build-arena-etc1/mirror/level<L>_<shift>.bin` (incremental on the faces' digest);
    `stage_romfs.sh` links them to `romfs:/orig/mirror/`. 11 cubes: LEVEL3 2, LEVEL5 3,
    LEVEL6 5, LEVEL8 1 (786,496 bytes each, 8.3 MiB of RomFS).
  - `mdk_3ds/src/level_load_3ds.cpp buildMirrorCubes3ds`: each shift's baked cube read whole,
    checked (whole size, header, this level's stamp) and copied into an ETC1 cube
    (`mdk_render_create_mirror_cube(r, shift, 512, true)` +
    `mdk_render_set_mirror_cube_face_etc1`, 05_resources.inc); a missing/stale/refused file
    falls back to the old runtime 128x128 RGB565 build for that shift, said once per shift.
- **Tests:** `tests/scripts/mirror_cube_tests.cpp` `PASS MirrorBakedCubes`: the header written
  and refused field by field; LEVEL6's five baked cubes (when the worktree has staged the
  RomFS) decoded with an independent PICA-layout ETC1 decoder against the runtime formula's
  colours at 512: mean |error| 1.3-2.2 of 255 per face, the same faces read upside down
  13-54 (the orientation check). Prints SKIP, not PASS, when no baked cube is present.
- **Evidence (Old 3DS appliance old3ds-lan167, 268 MHz, stereo on, lighting + edge smoothing on):**
  - ETC1 cube sampling on the PICA: harness frame readback in OLYM_7 (`hw-logs/tour-j2-*`,
    both eyes): the panels show the panorama the right way round, much closer to Linux than
    the 128x128 RGB565 cube (`hw-logs/j2-vs-before-vs-linux.png`); OLYM_6 platforms likewise
    (`hw-logs/olym6-a.png`, `olym6-b.png`).
  - HD on (LEVEL6 HD pack staged into the RomFS, HDROMFS=1, 405 textures with an HD copy),
    PROFILE A/B in OLYM_7 (walk and turns, ~3400 frames each), main vs this branch:

    | | main (128 RGB565) | 512 ETC1 baked |
    |---|---|---|
    | cubes' linear | 960 KiB | 3840 KiB |
    | linear free after the cubes | 18,012,416 | 15,063,296 (-2.81 MiB) |
    | HD window room / largest set | 10,672,384 / 5,134,912 | 7,723,264 / 5,134,912 (fits) |
    | linear free in play (min) | 10,818,688 | 7,869,568 (-2.81 MiB) |
    | cube build/read at load | 436.8 ms (CPU build) | 479.6 ms (5 reads, 3.75 MiB) |
    | level load (run start -> loop) | 12.27 s | 12.68 s (+0.41 s; +43 ms is the cubes, the rest run-to-run SD variance: identical reads before the cubes differed by 137 ms) |
    | steady frame period | 26.246 ms (p95 36.0) | 26.355 ms (p95 35.9) |

  - Not moved to the core-1 streaming worker: the read costs what the CPU build cost (+43 ms);
    a worker hand-off is complexity without a measured payoff.
- **Review (independent, read-only):** no blocking defects; acted on -- the stamp comment no
  longer claims to catch a formula change (bump kMirrorBakedVersion and MIRROR_VERSION
  instead), a skipped baked test prints SKIP, a refused face is not counted as a cube, the
  per-shift log says what the shift got instead, the converter checks its manifest's column
  count; recorded -- MIRROR_VERSION duplicates kMirrorBakedVersion in Python.
- **Job 1 (fix/3ds-mirror-zfight, the owner's "the mirrored room has z-fighting") -- folded
  in here, no commit of its own:** census of LEVEL6's mirror arenas (OLYM_7: 388 mirror
  triangles, 263,776 sq units of layered coplanar overlap, 118 at the same layer -- three
  small mirror/dark pairs at the layer cap 3, as upstream's Layers; OLYM_6: 112, no coplanar
  overlap; OLYM_5: 52, none). On the Old 3DS (frame readback, single frames in OLYM_6/OLYM_7,
  consecutive frames walking in OLYM_7 with the pre-fix white panels) the mirror tiles and
  the dark floor halves do not trade places; a reversed depth map gave pixel-identical frames
  (precision is not it). The flicker reproduced is on BOTH the 3DS and Linux: the XS
  enemy's BIGBOLT shot (2 parts, 48 vertices, scale 1.5) flying through the camera -- 2.1-2.7
  units from it in frames 193-196 of the walk, the camera 5 units above the OLYM_7 floor --
  until it hits the floor (frame 201). Upstream's C++ (origin/main src/game/Viewer.cpp:1061)
  draws every visible object with no near-camera cull either: parity, not a port bug.
- **Job 1, the owner's high camera and the grazing slope (follow-up, 2026-11-27):** no
  3DS-only coplanar fight, so the owner-approved general fix (arena-local vertex
  coordinates) was NOT built -- no payoff to measure. Old 3DS, frame readback, both eyes,
  FIXED steps, pre-fix (white panels, the owner's video build) and current tree, against
  Linux `--fixed-step`:
  - High camera: OLYM_7, `AT=-2250,2950,-2400,0` (Kurt dropped ~530 units; the air pitch
    tilts the camera down onto the layered mirror floor), frames 140-145. Frame-to-frame
    differences are edges from the camera's motion only; no area trades colour. The one
    standing difference from Linux is a mirror panel's CONTENT (the 3DS cube shows the
    panorama, Linux the dark wall it faces): the cube design, steady, not a fight.
  - Grazing slope: `AT=-2200,2611,-2800,0` beside the stepped pyramid, frames 20-25: steady,
    matches Linux.
  - Near: the camera 5 units above the floor (the walk above, frames 198-203): steady apart
    from the BIGBOLT.
  - The dark "beams" in the owner's video are the black gaps between white placeholder
    panels (geometry; the pre-fix frames show them steady), and the one-frame blue sweep is
    the BIGBOLT.
  - A host float24 model of the vertex path predicted layer losses that the console does
    not show: the model is not the PICA's arithmetic, and it decided nothing.
  - Evidence (untracked, throwaway worktrees): `mirror-zfight-hw/hw-logs-hicam/`
    (`hicam-prefix-main-linux-140-145.png`, `consec-diff-main.png`),
    `mirror-sky-before-hw/hw-logs-hicam/consec-diff-prefix.png`,
    `mirror-zfight-hw/hw-logs-pyr/pyr-main-LR-linux-20-25.png`,
    `mirror-sky-before-hw/hw-logs-pyr/pyr-prefix-LR-20-25.png`.
- **Checks:** Linux build 0 warnings; 3DS build 0 compiler warnings; `make -C tests/scripts
  test` rc 0; tests/formats 200,944 checks, 0 failures; `tools/check.sh` ALL GATES PASSED
  (smdh SKIP).
- **Not verified:** the New 3DS; LEVEL3/5/8 baked cubes on hardware (host-decoded only for
  LEVEL6); the stale-file fallback on hardware (host-tested header refusals only).
- **Commit:** this one.

## 2026-11-27 -- Kurt's sprite hidden only by surfaces between the camera and him (owner-decided fork divergence; branch fix/kurt-sprite-occlusion)

**What:** the root-cause fix for "Kurt sinks into geometry" (fix/kurt-sprite-depth, 30caebea, found and measured it): upstream's floor-only depth pull (origin/main `src/game/kurt/KurtSprite.cpp` `FloorDepth`, `FloorBelow = 0.5`; this port's `KurtSprite::floorDepth`) is replaced, on both targets, by the original's draw-order rule: an arena triangle can hide him only when its own BSP plane has the camera on one side and his middle (feet + 3.0, the walking collision box's centre) on the other. Everything else is drawn under him. Recorded as docs/DIVERGENCES.md D8 (SPEC.md §15.1: an owner-decided divergence in its own commit).
**Why:** owner, 2026-11-27: "kurt/kurts sprite needs to not sink in to geometry at all ... fixes that arent individual band-aids but root cause solutions", then "I am good with departing from the C# version at this point as its a fork ... as long as its under its own commit for this with documentation as to why we are doing it". The full painter's walk was modelled and rejected: its unrelated splitting planes still cut him in 1701 of the 20036 cut frames.
**How:** `mdk_core/src/game/kurt_cover.{h,cpp}` finds the drawn arenas' triangles in the pyramid from the eye through his sprite (a Morton-order box tree over the arena scene, built a slice a frame), keeps the ones the rule draws him over (front faces for the Solid pass; glass separately), clips them to the pyramid; `KurtSprite` draws them as stencil marks (render_types.h `KurtPass` Mark/MarkGlass), then his sprite depth-tested where unmarked and with no depth test over the marks (Tested/Over; the muzzle flash too). Arena glass of his own space is not drawn over him (Glass). His passes run after the mirror bucket and before the glass on both backends (draw_queue.h `kurtAfterMirrors`; 3DS 06_queue.inc, Vulkan 12_draw.inc). Vulkan's scene depth gained a stencil (D32S8/D24S8, D32 fallback = depth-tested only, logged). The 2-unit pull of his feet rows stays (his shadow over a ridden platform); the floor pull is gone. Objects and effects still decide by depth.
**Evidence** (`.git/mdk-review/kurt-sprite-occlusion-2026-11-27/`: tools, tables, pictures, hardware logs). The kurt-sprite-depth detector re-run on this base: 36 scripted walks (L3-L8, 3000 frames) + 3000 random floor starts (500 a level, 260 frames of walking), every second opaque sprite pixel ray-cast against the drawn arenas, Linux headless (lavapipe, `DISPLAY=:99`):
- Before: 20036 probe frames with Kurt cut (>= 5 samples) by surfaces of his own space (L3 3558, L4 1959, L5 3126, L6 3796, L7 3798, L8 3799); 5792 hidden by a surface between camera and him.
- Rendered (the worst frame of each of 1689 episodes, before and after builds, normally and with Kurt on top; differing pixels = Kurt hidden): of 1257 own-space episodes the before build hid him in 919, the after build shows him whole in 824 of them. The 95 left: 41 hidden by a surface between (the rule), 11 random starts under the level, 16 the first frames of a run (the box tree is built over a level's first frames), 9 within 5 pixels, 18 objects and effects in front (looked at: laser beams, an explosion, the snowboard, enemies, landing dust). One newly hidden episode, by 1 pixel. **Own-space cuts left: 0** outside the build's first frames.
- Real occluders (432 episodes where a surface between hid him): 257 hidden before and after; 7 visible after -- Kurt fallen under L4's ice, where a glass surface between overlaps a glass surface of his space (known limit, D8).
- Looked at: the HMO_1 ramp wall (`pictures/wall_pair_hid.png`, his gun arm), the L3 HMO_7 glass room (`glass_pair.png`), real occluders both ways (`occluders_both.png`), every unexplained still-hidden frame (`rest.png`, `own_still_hidden.png`, `own_after_set1.png`), the lost-occluder set (`occ_lost.png`), a glass box seen from outside (`g8_pair.png`).
- Old 3DS (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on; one throwaway harness build `throwaway/kurt-occlusion-hw` over the mirror-zfight-hw harness, LEVEL3 HMO_1 at the ramp wall, PROFILE A = cover off vs B = cover on, the final code): steady frame period 18.12 -> 19.36 ms (+1.24 ms); CPU 7.19 -> 7.77 ms; GPU 12.51 -> 12.99 ms; Kurt's draw 51 -> ~360 us (~48 triangles tested, ~4 marked a frame). Measured and replaced on the way: unclipped marks (+2.1 ms GPU: a wall's whole screen area) and a one-frame median-split tree (~8 ms in one frame); the sliced Morton build's first slice costs ~0.7 ms over the baseline's first Kurt frame.
- Old 3DS frame readback (the same throwaway build with CAPTURE=400, left eye): Kurt at the HMO_1 ramp wall drawn whole over the wall (`pictures/hw_old3ds_hmo1_wall_frame400.png`).
- Golden: `tools/check.sh` gates_frames PASS (the pinned L3 frame 1 is unchanged): nothing re-blessed.
**Review (independent, read-only), acted on:** a one-leaf tree's build walked off the node array (fixed, host-tested); the 3DS glow drew under whatever Kurt stencil mode was left installed (stencil off at the glow); the clip buffers capped; the stereo pyramid grown per side; per-triangle batch table dropped (binary search); comments corrected; R2/R3 pins added. Recorded, not changed: a glass pane between in front of his own glass does not tint him; an arena's first frames are depth-tested only while its tree builds; the tree is matched by pointer and size (a rebuild that reuses the same buffer at the same size while Kurt is hidden would keep a stale tree); 3DS memory: ~(48 B x leaves + 4 B x triangles) per drawn arena, plus 8 B/triangle transient while building.
**Checks:** Linux build 0 warnings; 3DS build 0 compiler warnings; `make -C tests/scripts test` rc 0 (new `KurtCover` host test: floor, wall, step, ledge, pillar, back face, glass, aside, beyond, one-leaf and many-leaf trees, clipping); tests/formats 200,944 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (smdh SKIP).
**Not verified:** the New 3DS; Mandarine (the appliance was used instead); the glass rule and stereo on hardware beyond the HMO_1 scene; the first-frames gap in a big arena at a level start on hardware.
**Commit:** fix/kurt-sprite-occlusion (the behaviour commit, with the D8 entry and this one).
## 2026-11-27 -- 3DS: MIRRORS off draws the white panels, not see-through holes (branch fix/3ds-mirrors-off-white)

- **What:** `prepareDraw` sends a mirror the cube path cannot draw (toggle off, no cube, no
  program) through the general path, which draws the resolver's flat white surface; mirror
  lines stay skipped (upstream draws no colour for them). Comments in 06_draw.inc and
  render_c3d_mirror.h and the LEVEL6 checklist item updated.
- **Why:** owner, 2026-11-27: "ensure that I can turn on and off mirrors (off being white
  panels)" -- to A/B the mirror panorama against the pre-fix look in the same spot.
- **Evidence:** 3DS player build 0 compiler warnings, uploaded to the owner's New 3DS as
  /3ds/mdk.3dsx (243,544,036 bytes, md5 a959e215). Full checks on the branch: Linux 0 warnings,
  tests/scripts 1023 PASS 0 FAIL, tests/formats 200,944 / 0, check.sh ALL GATES PASSED.
- **Not verified:** MIRRORS off has not been run on a console or in the emulator; the owner's
  test is the first.

## 2026-11-28 -- Coplanar surfaces never share a depth layer: the layer cap lifted (branch fix/3ds-coplanar-fight; D9)

**What:** `kArenaHighestLayer = 15` (`mdk_core/src/render/arena_scene.h`; upstream's `Layers::Highest` and this port's `kHighestLayer` were 3), and `KurtSprite::kMarkRuns` sized from it (it was 8: two runs for each of four layers). Two host tests (`tests/scripts/layer_tests.cpp`: a six-deep stack keeps six layers; the retail pairs that shared layer 3 are apart, the smaller above). `docs/DIVERGENCES.md` D9. Both targets: the layers are shared code.

**Why:** the owner's New 3DS report from LEVEL6 OLYM_7, "it is z-fighting or something similar" (three photographs of the current build, a video of the white-panel build), and the direction for the fix: one rule for geometry in the same place, not a mirror patch. The search for a 3DS-only depth fight found none; what it found is where the layer rule itself stops:

- **The owner's toggles are known:** the video's pause menu shows every effect ON and 30 FPS CAP OFF (`owner/owner-video-pause-menu-toggles.png`). All-on is what every appliance run here and before used, so no toggle was swept one at a time: there was no off-state of the owner's to reach. The two things the earlier runs did not have were added: the frame between steps (FrameBlend, main since 6dc1255f, applied to the harness tree) with variable steps and the cap off, and the raised boxes' glass tops.
- **What the photographs show (Linux `--fixed-step` at the same kind of view, and the Old 3DS):** photo 1's "dark floor with speckles" and photo 3's "dark floor" are the tops of the raised boxes: glass (PEN_1027, Blended, layer 1) on a mirror (PEN_990, layer 0) with the same two triangles, and the dots are the panorama's stars through the glass. Photo 3's dashed bright lines are the 4-unit gaps between box tops, under a pixel wide at that distance. Photo 2's floor is the mirror tiles with the 4-unit dark gaps between them. Kurt's speckle is the two eyes' columns in one photograph (3D on). The Old 3DS draws all of it as Linux does, both eyes, consecutive frames, fixed and variable steps (`hw/glass1_cmp_a.png`, `glass1_cmp_b.png`, `glass1_zoom160.png`, `floor2_LR.png`).
- **Not reproduced:** no surface trades places with the one it lies on in any of those frames. The harness's left-eye readback looks one frame older than its right (it is read straight after `C3D_FrameEnd`, which does not wait for the GPU; in the fixed-step turn the left picture is ~10 pixels, one 2-degree step, behind the right): a left/right difference in a turning frame is read as that, not as the picture.
- **The real coplanar fights (all backends, upstream's rule):** past the cap, a triangle gets the same layer as the one it lies on. Census of LEVEL3-8's arenas (`census2.txt`; tool `tools/census2.cpp`): 8,714.7 square units of overlapping same-facing triangles of one plane on one layer -- LEVEL5 MUSE_4 8,538.7 (the glass floor; needs layer 9), LEVEL6 OLYM_7 118.3 (three mirror/dark pairs at the pyramid's corners; needs 4), LEVEL5 MUSE_3 47.0, LEVEL8 GUNT_5 10.7; 7,511.5 of them between different materials. The review's sweep adds the corridor COLYM_7 (4.9; needs 5). With the cap lifted: 0 at-cap (`census-cap-lifted.txt`); 10.0 square units remain in MUSE_3/MUSE_5 between triangles 0.004-0.006 units off one plane, which the plane key (1/64 unit) tells apart.

**Evidence** (`.git/mdk-review/coplanar-fight-2026-11-28/`; appliance payloads and logs also in the throwaway worktree `mirror-zfight-hw/hw-logs-cf/`, which was reused in place: `README-coplanar-fight.txt` there says what was changed):
- Linux, before/after, `--fixed-step`, 400x240: LEVEL5 MUSE_4 `--at=390,100,-1618,90`: the dark ring on the glass floor is cut into pieces before and whole after (`linux/muse4_before_after_100.png`; 1,678-1,845 pixels differ a frame). LEVEL6 OLYM_7 `--at=-2040,2700,-2930,200`: the corner's dark sliver is under the mirror before and on it after (`linux/olym7_corner_before_after.png`; 530-534 pixels). Linux elsewhere is unchanged: every triangle below the old cap keeps its layer, and the pinned frame gate passes.
- Old 3DS (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, all toggles on; harness tree = the 512-cube build without D8, plus FrameBlend), frame readback, both eyes, OLYM_7 at the same place, FIXED steps: before, the mirror panel's edge against the sliver is a ragged comb of single pixels, different in each eye -- the per-pixel fight the PICA makes of a tie Linux resolves cleanly; after, the sliver is drawn on the mirror in both eyes (`hw/hw_olym7_corner_before_after.png`; 686-892 of 192,000 target pixels differ a frame).
- Frame cost, Old 3DS, PROFILE A/B in LEVEL5 MUSE_4 (the one arena past layer 5; the review counted 53 -> 65 batches), FIXED steps, the same walk then standing, 75 s each: steady frame period 23.086 ms (3,220 frames; vblanks 1: 2,299, 2: 921) -> 23.468 ms (3,170 frames; 1: 2,121, 2: 1,048): +0.38 ms, one run each. A variable-step pair before it (27.78 vs 23.37 ms) is not a comparison: its walk is frame-counted, so the two runs looked at different things.

**Review (independent, read-only), acted on:** Kurt's mark runs were sized for four layers (`kMarkRuns = 8`; MUSE_4 needs 11, the highest glass layers' marks were dropped) -- now `2 * (kArenaHighestLayer + 1)`; D9 missed the corridors (COLYM_7 added, from the review's sweep); the retail test now pins which triangle is above. Recorded, not acted on: the Linux enhanced look's sun pass pulls layered casters towards the camera (D9, "Not looked at"). The review reproduced the census within 0.05% and ran both new tests at cap 3 (they fail) and 15.

**Checks:** Linux build 0 warnings; 3DS build 0 compiler warnings; `make -C tests/scripts test` rc 0; `make -C tests/formats` 200,944 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (smdh SKIP).

**Not verified:** the New 3DS, and so whether this is what the owner sees there -- the corner slivers are small, and nothing else in OLYM_7 fights on the Old 3DS. MUSE_4, MUSE_3, GUNT_5 and COLYM_7 on hardware (Linux only; MUSE_4 on hardware was profiled, not captured). Mandarine was not run (three instances of another project held the one-instance limit; the appliance was used). The harness tree is not main: no D8, so `kMarkRuns` ran only in host tests and on Linux. Frame cost in OLYM_7 itself (its batch count was not measured; MUSE_4 is the worst case). The estimate in D9 of how much of an object's foot a layer-9 floor hides.

**Commit:** this one (fix/3ds-coplanar-fight; not merged, not pushed).

## 2026-11-28 -- Removed script objects are freed once nothing points at them: the CIA's out-of-memory in LEVEL6 OLYM_7 (branch fix/3ds-play-heap-growth)

**What:** `ScriptRuntime`'s objects move from `std::deque<MdkObject>` (removed objects kept in their slots for ever) to `scripts::ObjectList` (`mdk_core/src/scripts/object_list.h`: one heap object per entry, the same newest-first tick order, an entry erasable from the middle without moving any other). `ScriptRuntime::reclaimRemoved` (`script_runtime_combat.inc`) frees every object `remove()` took out that nothing points at: no object (live or removed: `linked`, `leader`, `cow_target`, `attached`), no arena controller/hit-scripts, no runtime field (sniper target, bar, cutscene target, items' bomb and decoy, alien target, boxes, followed voices), not the effects, ride/board/XE, twisters, air strike, sniper rounds, strike scene, not Kurt (`Player::objectRefs`), and nothing the frontend lists in `outsideRefs()` (the frame blend's carriers, the sniper view's loaded rounds; both frontends fill it before each `runtime->update`). `runTick` runs it first, when something was removed since the last pass and every 32 ticks. This is upstream's lifetime: upstream's C++ holds the objects by `shared_ptr` (origin/main `src/game/scripts/ScriptRuntime.h` `Objects`), so a removed object goes when its last holder does.

**Why (the crash):** the owner's production CIA (`.git/mdk-review/crash-2026-11-28/`, the third session of `mdk.log`) ran with the CIA's 64 MiB system mode (`cia/mdk.rsf` `SystemModeExt: Legacy`), main heap `cap=33476608`. `mem[loop]` 20.6 MB at the level's first frame, `mem[OOM]: used=31649744 free=1794096` about six minutes later in OLYM_7, then `FATAL: operator new failed`. The owner's earlier `.3dsx` sessions on the same New 3DS had a 96 MiB main heap, which hid it. Crash dump 42 is this crash's aftermath: its 0x60 code bytes match `coplanar-fight/mdk_3ds/mdk.elf` (the packaged build); a data abort (DFSR 0x805, write) at `ndspiReadChnState`'s first `push` (pc 0x26b278, lr 0x269f9c `ndspThreadMain`) to FAR 0x09235ec0 = sp-0x28 -- the ndsp thread's heap-allocated stack unmapped under it after `onHeapExhausted`'s `abort()`.

**Root cause:** `mdk_core/src/scripts/script_runtime.h` (base 8251b406) `std::deque<MdkObject> objects_;` with `removed_` "still in their deque slots", since the port's first runtime (8c4293e4): every bolt, missile and explosion a level fires is an object, 1272 bytes plus its strings, and none was ever freed. Not one of the 2026-11-27/28 merges: none of them allocates per frame in play (KurtCover's trees are dropped with their arena; the renderer's main-heap holdings, measured, stay ~2 MB).

**Evidence** (`.git/mdk-review/play-heap-2026-11-28/`; harness worktree `.claude/worktrees/play-heap-hw`, throwaway/play-heap-hw = main 8251b406 + throwaway/mirror-sky-hw's harness, `hw-logs/`):
- Old 3DS (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, all toggles on, HD from RomFS), LEVEL6 OLYM_7, `AT=-2143,3040,-2912,270 ARENA=OLYM_7 GOD=1`, a 40 s walk then standing, `mem[play]` every 300 frames: before (8251b406 + harness) 22.18 -> 22.76 MB over 4500 frames and still climbing (16-24 KB every 300 frames to the end); after 22.18 -> 22.50 MB, flat from frame ~1800, `objects: 19-24 in the list, all live`.
- Linux `--headless --level=6 --fixed-step --at=-2143,3040,-2912,270 --arena=OLYM_7`, standing 10,800 frames (Vulkan validation off; with it the layer's own allocations swamp the heap): the list grew to 1054 objects with 27 live (BOLT 263, XT_MISS 105, EXPLODE 86, BIGBOLT 32 dead by frame 6000), heap 34.5 -> 36.2 MB; after, 23-33 objects all live, 34.5 -> 34.9 MB. valgrind massif's growth between a 1200- and a 4800-frame run was `std::deque<MdkObject>::push_front` (548 KB of 738 KB).
- An arena tour on the Old 3DS (each LEVEL6 arena in the owner's order, 400 frames each, twice round, noclip): the level's first visit of its arenas costs ~5 MB that stays (20.25 -> 25.3 MB; the arenas' own objects and caches, upstream's too) and the second lap stays within 24.6-25.9 MB; with the fix the second lap's peak is 25.57 MB (25.94 before). That growth is bounded by the level; the dead objects were not.

**The fix's own safety:** the reclaim never frees an object any of the listed holders names (they are upstream's `shared_ptr<MdkObject>` holders, one for one; an independent review found no other cross-tick holder in mdk_core, mdk_3ds or mdk_linux), and frees only `remove()`'s objects. A pickup and its chute, or two linked partners, removed together keep each other, as upstream's `shared_ptr` cycle does. `tick1`'s probes that key objects by address, or read one after its removal (four probes that key objects by address, the walker, board and XE probes, and the frame-blend probe) pin what they hold through `outsideRefs()`, as the frontends do; all goldens still match the oracle, and `tick1` and `vm_tests` run clean under AddressSanitizer.

**Regression test:** `vm_tests` `RemovedObjectsAreFreedWhenUnreferenced`: removed objects held by a removed referrer, a runtime field and the frontend stay at their addresses in order; the unreferenced go, the referrer-only one on the next pass; a stream of 1000 spawned-and-removed bolts leaves the list at its two live objects.

**SystemModeExt (not changed):** asking for 124MB would give the owner's New 3DS the `.3dsx`'s large heap again, and it would have hidden this leak exactly as the `.3dsx` did; the Old 3DS has only the 64 MiB mode, and one architecture serves both. Keep `Legacy` until a whole-level Old 3DS playthrough measures the main-heap peak with margin; then 124MB is a free safety margin on the New 3DS only, not a fix.

**Checks:** Linux build 0 warnings; 3DS build 0 compiler warnings; `make -C tests/scripts test` (all goldens match the oracle); `make -C tests/formats` 0 failures; `tools/check.sh` ALL GATES PASSED (smdh SKIP); ASan `tick1` + `vm_tests` clean.

**Not verified:** the owner's New 3DS and a real six-minute LEVEL6 playthrough on the CIA (the Old 3DS runs above are 150-420 s harness runs); the arena-first-visit ~5 MB is measured, not attributed object by object.

**Commit:** this one (fix/3ds-play-heap-growth; not merged, not pushed).
## 2026-11-28 -- 3DS: the depth pull is a depth offset, so two layers' shared edge stays closed (the mirror room's dashed seams; branch fix/3ds-depth-pull-seams)

**What:** `drawRecorded` (`mdk_3ds/src/render/c3d/06_draw_submit.inc`) pulls a layered (or Lines) draw by adding one constant to its matrix's z translation (`composed[14] += pica::depthPullOffset(eyeVp, pullEye, depthPullShare(...))`, `mdk_3ds/src/render/pica_matrix.{h,cpp}`) instead of composing the oracle's scale about the eye (`world * buildDepthPullMatrix(eye) * eyeVp`, ad997c4f). `depthPullShare` is the share `buildDepthPullMatrix` already used (`mdk_core/src/render/depth_pull.{h,cpp}`; the Vulkan backend and the oracle keep the matrix).

**Why:** the owner, on LEVEL6's mirror room: "it feels exactly like the same issue that was solved for the decals". It is the same mechanism, one step on. Every 3DS draw path does apply the layer (audited: the scene, lit, lit+shadow, pass and mirror programs all take the position from the one `mvp` at c0-c3 and the geometry shaders pass it through; the uniform dedupe compares against citro3d's own register copy, so it cannot keep a stale matrix; scene insets swap `eyeVp` and `pullEye` together; the queue does not fold different layers). But the pull scaled the corners about the eye: the same screen position on paper, a different matrix in the PICA's 24-bit floats. Where a layer-1 triangle shares an edge with a layer-0 or layer-2 one -- the mirror room's glass box tops (PEN_1027, layer 1) on the mirror floor (PEN_990, layer 0), and D9's deeper stacks -- the two sides of the edge round to different pixels, and what is behind shows through the crack as a dashed line that crawls as the camera moves: the owner's photo 3 ("dashed seams"), and probably photo 1's speckle rows. Clip-space algebra: the scale gives clip(p) * s + clip(eye) * share with clip(eye).w = 0, which divided by s is clip(p) plus a constant z (share / s * z_eye): the oracle's depth, the unpulled draw's x, y and w. In a stereo eye the oracle's form also slid pulled layers sideways by share / s * the eye's offset; that slide is what is dropped (the PC oracle is mono).

**Evidence** (`.git/mdk-review/play-heap-2026-11-28/seams/`): Old 3DS (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, all toggles on, HD from RomFS), `FIXED=1 LEVEL=6 GOD=1 AT=-2143,3040,-2912,270 ARENA=OLYM_7 WALK=turnright@100-200 CAPTURE=105,118,150`, the same tree with and without this change (harness worktree `play-heap-hw`; payload md5s in `play-heap-2026-11-28/hw/payload-md5.txt`). The left-eye frames differ only along triangle edges (frame 105: 539 pixels, 118: 610, 150: 254); `seams118zoom.png` (4x): before, dark dashes along the glass tops' shared edges where the floor beneath shows through; after, those edges closed. A few dashes remain at one box's far edge in both: not a layer seam (left as found).

**Regression test:** `tests/scripts/pica_matrix_tests.cpp` `testTheDepthPullIsADepthOffset`: for layers 1, 4 and 15, triangles and lines, an identity and a rotated world, mono and a converged stereo eye, the pulled matrix's x, y and w columns are the unpulled draw's bit for bit (the old composed form fails this), its depth equals the oracle's matrix within 1e-5 and is nearer, its mono screen position equals the oracle's, and a different eye gives a different offset (a projection whose depth varies with distance; the suite's `kProjection` collapses depth to a constant after the PICA remap).

**Checks:** Linux build 0 warnings; 3DS build 0 compiler warnings; `make -C tests/scripts test` rc 0; `make -C tests/formats` 200,944 checks, 0 failures; `tools/check.sh` ALL GATES PASSED (smdh SKIP); independent review: math, sign, index 14 and every pulled path confirmed; its test findings (degenerate projection, convergence, wrong-eye blindness) fixed above.

**Not verified:** the owner's New 3DS, and whether the owner's flicker was only this (photo 1 and 3's lines match it; BIGBOLT at the camera, found by the coplanar-fight run, is a separate flicker); a per-draw matrix log on the console was not taken -- the host test pins the columns, and the A/B frames show the edges.

**Commit:** this one (fix/3ds-depth-pull-seams; not merged, not pushed).

## 2026-11-28 -- 3DS log: never written by core 0, config toggle, heap line at each arena change

- **What:** `log3dsPrintf` only queues (32 KiB); a full queue drops the line and the next write
  counts the drops, where the caller used to write the file; boot lines wait for the core-1
  worker. config.ini `enableLogging` (default 1, read at boot): 0 = no file, no lines. The OOM
  handler drains first. `mem[arena NAME]` logged when Kurt's arena changes.
- **Why:** owner 2026-11-28: "logging is asyncronous on core 1 so we dont stall the main thread
  at all ... all of our logging should be that way and gated by an config toggle"; the arena
  line locates any further main-heap growth in a CIA run (~2.5 MB of the crash unexplained).
- **Not covered:** the worker's fallback core (when core 1 is refused) is still not core 1; if the
  worker cannot be made at all, lines past the first 32 KiB are dropped until close.

## 2026-11-29 -- LEVEL6 main heap: play gives back the poses and layouts it no longer uses (docs/TODO.md item 1; branch fix/todo-level6)

**Knowledge base:** Obsidian MCP (`10-projects/mdk-sdl/findings/2026-11-27-overnight-findings.md`, `hardware-loop-old3ds.md`, `30-architecture/patterns/a-boolean-residency-pin-outlives-its-owner-refcount-it.md`, `3ds-heap-fragmentation-from-level-scoped-data-in-run-long-owners`) and Cognee recall (nothing on the pose caches). No prior attribution of the growth existed.

**Attribution (Linux, valgrind massif, `--tour` of LEVEL6's 13 arenas, 400 frames each, first lap then the start again):** +7.4 MB of which 2.5 MB pose caches (`scripts/pose_cache.cpp`: baked frames and the decode buffers of bakes never finished, every model x animation ever posed), 0.35 MB object layouts (`game/object_view.h`, one per model per arena look), 3.7 MB index pixels read back from the MTO (a Linux-only path: no orig pack; the 3DS census shows `arena pixels 0K` throughout), the rest arena views/effects scratch released already or small. The script decoder, objects, models and animations are script state and stay (upstream keeps them for the level; save/restore depends on them).

**What:**
- `scripts/pose_cache.{h,cpp}`: every entry stamped with a clock that ticks once per SIMULATION STEP (both frontends' step loops; a pause or strike scene ages nothing); `trimPoseCaches(idle, budget)` frees entries unread for 600 steps (10 s of play), resuming from a cursor key, about 256 heap blocks a frame (an idle bake larger than that is shrunk -- decode buffers, then frames from the last down -- across frames); a trimmed or shrunk entry is rebuilt from the animation's bytes on the next read, frame for frame. Running totals (`poseCacheStats`) and a recount witness (`poseCacheStatsCounted`).
- `game/object_view.{h,cpp}` `forgetPalette`, `render/surface_cache.{h,cpp}` a 32-entry log of released palettes: the frontends drop the layouts of every palette `ArenaViews` releases.
- `game/play_memory.h`: the policy constants and why. A `census[ARENA]` line on the 3DS at each arena change (poses, layouts, decoded instructions, objects, models, animations, arena pixels); Linux `--tour=A,B,...@frames` (the 3DS harness's TOUR) prints the same.

**Evidence -- Old 3DS** (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, HD from RomFS), `AUTOQUIT=420 LEVEL=6 HDROMFS=1 GOD=1 NOCLIP=1 TOUR=<LEVEL6's 13 arenas> TOUR_FRAMES=400`, the same harness tree with and without this change (throwaway worktrees `todo-level6-hw` / `todo-level6-hw-base`, both FRESH): main heap used at each arena entry, base -> fix: first lap end (OLYM_7) 23.12 -> 21.39 MB; second lap 23.60-24.60 -> 20.93-22.18 MB; peak 24.60 -> 22.18 MB (-2.42 MB; -2.7 to -3.1 MB at most stops of the second lap). The census on the console: poses 0.08-0.90 MB at any stop (trimmed 128 entries), layouts 3-28. Frame pacing per 300-frame window is the same within noise for the first lap; the second lap's windows run a few fps lower with the fix (31-43 vs 34-43): the trim's rebuilds -- on Linux the same tour makes 2,032 frames with the trim against 1,032 without, i.e. ~1,000 frames re-baked over 26 arena visits at 400 frames each, a lap far faster than a player's. Not measured per frame on the console (no PROFILE run).

**Evidence -- Linux** (same tour, 10,800 frames): heap at the second OLYM_7 57.92 -> 55.46 MB; poses 2.53 MB (40 rest + 27 baked, 992 frames) -> 0.70 MB.

**Tests:** `tests/formats` `PoseCacheTrimFreesIdleEntriesAndRebuildsThem` (LEVEL3-8, every arena animation x the models it moves; every other pair read each tick, up to 120 kept -- past one call's 64-entry walk: nothing read is freed, every idle entry goes, no call frees more than max(budget, one bake's decode buffers) by the trim's own block count, the running totals equal the recount after every call, a bake shrunk but not erased and a bake trimmed whole rebuild bit for bit); non-vacuity: a trim restarting at `begin()` each call fails 4 checks, a missing track-bytes update fails the recount, a trim that erases idle bakes whole ignoring the budget fails 271. `tests/scripts` `ObjectWarmKeys` now also checks `forgetPalette` drops exactly one look's layouts and the rebuild has the same batches.

**Checks:** Linux and 3DS builds 0 warnings; `make -C tests/formats` 0 failures; `make -C tests/scripts test` rc 0 (all goldens match the oracle); `tools/check.sh` ALL GATES PASSED (smdh SKIP); two independent reviews (first: S1 clock while paused, S2 budget not a cap, S3 test strength; second: overshoot comments, the per-call check's units, phase 4's fragility, an empty bake never erased at a budget of 1 -- all fixed above).

**Not verified:** the owner's New 3DS CIA, a real LEVEL6 playthrough with combat to OLYM_8 (the owner's route reached 30.5 MB; this frees ~2.5-3 MB of it, which may not be all the margin needed: the rest of the first-visit growth is arena-entry data upstream also keeps), and a PROFILE run for the rebuild cost.

**Commit:** this one (fix/todo-level6; not merged, not pushed).

## 2026-11-29 -- LEVEL6 mirrors: the baked cubes de-dithered as the sky is (docs/TODO.md item 2; branch fix/todo-level6)

**Knowledge base:** Obsidian MCP (no note on the mirror bake or a mirror de-dither); Cognee recall unavailable for this (HTTP 409).

**Cause:** the owner's "mirrors look like 8-bit indexed colour" is the panorama's error-diffusion dither. The sky slices are blurred before ETC1 (`SKY_SIGMA`, `gauss_wrap`); the mirror faces were not, and a 512 face samples the panorama at ~1.8 texels a cell (LEVEL5/6), nearest, so the dither showed crisp and ETC1 blocked it. Not a fallback: the cubes were the baked 512 ETC1 ones.

**What:** `arena_tex_export.cpp` also writes each level's mirror panorama (wrapped part, RGB) and each face's cells; `arena_etc1_convert.py` blurs the PANORAMA (sigma 1.0: columns wrapped, rows clamped -- the art is not continuous across the row seam: mean |row 0 - last row| 51/11/183/25 in LEVEL3/5/6/8 against 5-7 between adjacent rows), cuts the faces by `mirrorCubeFace`'s rule, refuses a cube whose unblurred cut is not the exporter's face byte for byte, and encodes. `MIRROR_SETTINGS` v2 re-encodes every cube; `kMirrorBakedVersion` unchanged (the stamp covers the data and geometry; `mirror_cube.h` now says build post-processing is versioned by the settings).

**Evidence:** host decode of LEVEL6 shift 0 (`.git/mdk-review/todo-level6-2026-11-29/mirror/m_cmp_f4.png`, `m_cmp_f0.png`: exported face | shipped ETC1 | new ETC1); shared cube edge +Z/+X mean |difference| 1.6 with the panorama blurred against 8.5 had each face been blurred alone. Old 3DS (old3ds-lan167, 268 MHz, L2 off, stereo on, HD from RomFS) `AUTOQUIT=60 LEVEL=6 HDROMFS=1 GOD=1 NOCLIP=1 AT=-2200,2440,-2900,0 ARENA=OLYM_7 CAPTURE=300,301`, same harness with old and new cubes: frame 300 differs in 10,501 pixels, all on mirror surfaces; their texel-to-texel roughness 35.6 -> 14.9 (`hw_mirror_cmp.png`: old | new | changed in red). Load cost unchanged (same file sizes, 786,496 bytes a cube).

**Tests:** `vm_tests` `MirrorBakedCubes` now also requires each decoded face's roughness under 0.75 of the raw formula's (measured 0.29-0.56); with the old v1 cubes in place it fails 30 checks. Mean |error| against the raw formula 4.2-6.5 (limit 8: blur plus ETC1), upside-down still 2x away.

**Checks:** `make -C tests/scripts build/vm_tests` PASS MirrorBakedCubes; converter incremental (re-run: 0 encoded, 11 kept); independent review: no defect; its comment/test points fixed (row clamp kept, with the measurement).

**Not verified:** the owner's New 3DS; LEVEL3/5/8 mirror cubes only by the converter's cut check and host decode, not a console capture.

**Commit:** this one (fix/todo-level6; not merged, not pushed).

## 2026-11-29 -- Coplanar draws: one rule written down; Linux sun shadow from the unpulled world (docs/TODO.md item 4; branch fix/todo-level6)

**Knowledge base:** Obsidian MCP (`30-architecture/patterns/coplanar-layers-of-one-object-must-take-the-same-transform-path.md`; turok `s7-shadow-decal-seam.md`, `native-depth-state-seam.md`: polygon offset as the N64 decal knob -- not adopted, the ledger's earlier rejection of a depth-map bias stands); Cognee recall HTTP 409.

**Audit** (independent explorer, both backends, every coplanar draw that does not use depth layers): glow halos (3DS world-space nudge, additive, no depth write; Linux screen bloom), bullet holes (stamped into the texture: no coplanar draw), scorches (none in the port), sniper sparks (camera-facing, 1 unit off), Kurt's feet rows (D8, 2 units), his surface marks (a layer, stencil), muzzle flash (0.05 behind Kurt), the ridden board (`boardPull`, 98% of the floor's depth), script objects on surfaces (no layer: a gap, unmeasured), end-of-level torn pieces (lose their layer for a few ticks), the sun shadow map (acne guards). The rule and its exceptions are now written once in `mdk_core/src/render/depth_pull.h`.

**Fix:** the Linux enhanced look cast the sun shadow from the PULLED position of a layered caster (`11_shadow_post.inc`) and lit/shadowed/hazed a layered receiver at its pulled position (`10_enhanced.inc` push+16). The oracle uses `command.World` for both (`Renderer.Enhanced.cpp` `DrawDepth`, `EnhancedVertexUniforms{transform, command.World}`); the 3DS already did. Both now use the draw's own world; the camera's clip transform keeps the pull. D9's "Not looked at" note closed.

**Evidence:** Linux `--enhanced --level=5 --arena=MUSE_4 --fixed-step --size=400x240`, frame 100, `--at=390,100,-1618,90` and `--at=390,100,-1600,180`, before/after: 6 and 63 pixels change, at layered edges (`.git/mdk-review/todo-level6-2026-11-29/zfight/muse4_shadow_before_after.png`). The original look and the 3DS are untouched (`gates_frames` unchanged).

**Checks:** Linux build 0 warnings; `tools/check.sh` ALL GATES PASSED (smdh SKIP); independent review: upstream claim confirmed, the shader uses that matrix only for shading, no other caller; its comment corrections applied.

**Not done (recorded in TODO):** a census of script objects flush with arena faces before deciding whether they need a layer; carrying the layer into the end-of-level torn pieces. No 3DS change, so no console readback.

**Commit:** this one (fix/todo-level6; not merged, not pushed).

## 2026-11-29 -- LEVEL6 pyramid black triangles: named; the data puts them there (docs/TODO.md item 3; branch fix/todo-level6)

**What:** investigation only, no code change. A throwaway census of OLYM_7 (`.git/mdk-review/todo-level6-2026-11-29/pyramid/olym7.csv`: every triangle's colour, flags, layer, plane; `pairs3.txt`/`pairs15.txt`: every same-plane overlap at cap 3 and 15) and Linux captures from eight viewpoints at cap 15 and at upstream's cap 3 (a scratch build from 7b687711; `sbs_all.png`, `faces_cap3_vs_cap15.png`).

**Found:** the pyramid's faces are authored as black base (colour 16, palette (0,0,0), layer 0), mirror tiles (PEN 1005, layer 1) and smaller black stripes over the mirrors (layer 2, because a smaller overlapping triangle goes one layer above a bigger one). The black-over-mirror triangles and areas are listed in docs/TODO.md item 3. Cap 3 vs 15 differs in three slivers only (0-580 px a view); the mirror shift -40 has its cube; the Old 3DS frame at the TODO's viewpoint (`hw_olym7_todo_view.png`, from the item-2 baseline payload) shows the same black. So not D9 and not a missing mirror draw: cause 2.

**Lead, not verified:** each face's triangles sit in one BSP node with the black ones first in the file (node 66: 519-542, mirrors 535-542 last; node 73: 597-613, mirrors 609-613 last; 287 of 325 OLYM_7 dark-over-mirror pairs). If MDKD3D.EXE paints a node in file order, the original shows mirror there. Not checked in Ghidra; upstream's floor test assumes the opposite. Put to the owner as a choice (TODO item 3).

**Commit:** this one (docs only; fix/todo-level6; not merged, not pushed).

## 2026-11-29 -- LEVEL6 heap: the pose caches held to a size cap, least recently used first (replaces the idle timer; docs/TODO.md item 1; branch fix/todo-level6)

**Why:** the owner, on the idle timer of 91a045e1: ten seconds is not long to keep the cache warm, and the preferred rule is a fixed budget with least-recently-used eviction. So nothing is given back until the caches are actually over budget.

**What:** `scripts/pose_cache.{h,cpp}` `trimPoseCaches(capBytes, inUseTicks, maxFrees)`: while the caches hold more than `kPoseCacheCapBytes` (1 MiB, `game/play_memory.h`), evict the entry read longest ago (rest poses and bakes in one order), at most 16 evictions and ~256 heap blocks a frame, shrinking an entry larger than the budget across frames. An entry read within `kPoseInUseSteps` (11 = `kMaxStepsPerFrame` + 1, both frontends' step clamp now read from the same constant) is never evicted, even over the cap: the trim stops and counts it (`capBlocked`), so a scene whose live poses exceed the cap holds over it rather than thrash. A bake's frame table now counts toward its bytes, so a bake shrunk to nothing is erased. The idle cursor walk is gone. Census lines: `evicted`, `made`, `blocked at cap`.

**Evidence -- Old 3DS** (old3ds-lan167, CFGU model 0, 268 MHz, L2 off, stereo on, HD from RomFS), the same LEVEL6 tour payload as the A/B above (`AUTOQUIT=420 LEVEL=6 HDROMFS=1 GOD=1 NOCLIP=1 TOUR=<13 arenas> TOUR_FRAMES=400`), FRESH, 18,686 frames / 25,102 steps. Main heap at each arena entry, no fix / idle timer / cap: first lap end (OLYM_7) 23.12 / 21.39 / 22.01 MB; second-lap peak 24.60 / 22.18 / 22.30 MB (the cap 2.30 MB under no fix, 0.12 MB over the timer). Pose caches at arena entries 0.31-1.23 MB (over the cap only on the frame a busy arena is entered, before the trim), 90 entries evicted, 1,990 poses made, 0 frames blocked at the cap. Frame rate per 300-frame window, mean / first lap / second lap: no fix 47.4 / 53.9 / 41.0, timer 46.5 / 54.0 / 38.5, cap 46.8 / 53.9 / 39.4.

**Evidence -- Linux** (same tour, 10,800 frames): poses 0.72-1.23 MB at arena entries (uncapped: 2.53 MB), 94 evicted, 2,079 made (timer 2,032; uncapped 1,032), 0 blocked.

**Tests:** `tests/formats` `PoseCacheCapEvictsLeastRecentlyUsedAndRebuilds` (LEVEL3-8, every arena animation x the models it moves, rest poses interleaved, each read at its own tick): under the cap nothing goes; over it exactly the oldest prefix goes, no more than needed (the last evicted was still over), ending at or under the cap; ages 0-10 never evicted and age 11 may go; every call within max(budget, one bake's decode buffers) and making progress; running totals equal the recount after every call; a shrunk bake and an evicted one rebuild bit for bit. Non-vacuity: evicting newest first fails 413 checks, ignoring the in-use guard 24, evicting at age 10 19, evicting past the cap 23, ignoring rest poses' age 599,361; ignoring the cap 24 (an earlier form of the test).

**Checks:** Linux and 3DS builds 0 warnings; `make -C tests/formats` 0 failures; `make -C tests/scripts test` rc 0; `tools/check.sh` ALL GATES PASSED (smdh SKIP); independent review: no blockers; its should-fix points (a vacuous "no more than needed" check, rest poses untested, the age-10 boundary, an unbounded scan count, stale TODO wording) and nits (old comments, the step clamp's literal 10, `inUseTicks == 0`, census label) fixed above.

**Not verified:** the owner's route with combat on the CIA; a PROFILE run for the eviction scan and rebuild cost per frame.

**Commit:** this one (fix/todo-level6; not merged, not pushed).

## 2026-11-29 -- LEVEL6 mirror room: the missing mirror panels (paint order, D10) and the distant flicker (3DS reversed depth); branch fix/3ds-reversed-depth

**Report:** the owner's photos (New 3DS, CIA of d52b3b7e; `.git/mdk-review/mirror-room-2026-11-29/photos/`): dark triangles where mirror panels belong in OLYM_7's mirror room, and floor tiles flickering in the DISTANCE only ("on the mip maps"), much less than before the layers' cap was raised. The same missing panels show on this port's Linux build and on upstream's v2.0.0 binary (`--at` views side by side, `upstream/cmp2.jpg`, run on display :99).

**Knowledge base:** Obsidian MCP (`docs/MIP_GLITCH.md` is the earlier, unrelated non-square mip bug; `GX-to-PICA200/02-pica200-hardware-model.md` on the f24 depth path; `60-references/3ds-platform/citro3d/01-overview-and-init.md`: citro3d's default map is the reversed one); Cognee recall errored (HTTP 409).

**1. The missing panels are a paint-order error inherited from upstream (D10).** Ghidra on `MDKD3D.EXE` (`ghidra-findings.md`): no depth buffer (ZENABLE 0 in its only render-state block, 0x470dc0); the arena is a back-to-front BSP walk (0x40b9fc) that paints a node's list in increasing triangle index, unsorted (0x40b7f0); mirrors are ordinary triangles in that stream. So the later of two overlapping coplanar triangles is the one seen. Upstream ranks a plane by area, smaller on top. Census over LEVEL3-8 (`census_order.cpp`): 2,031 overlapping coplanar pairs, 2,009 in one node list; the two rules disagree on 421, 296 of them involving a mirror; the other 22 are same-material repeats across lists. Fix: `DepthLayersBuilder` stacks a plane in file order (`render/arena_scene.cpp`); deepest retail stack 4 (was 9). Linux before/after (`linux/before_after.jpg`): the pyramid's faces and the room's panels are mirror where they were black.

**2. The distant flicker is depth precision on the PICA, 3DS only.** The PICA keeps the interpolated depth in f24 (16 mantissa bits) and the old map stored `z + 1`: far fragments' z/w is just under 0, +1 rounds it to a 2^-17 grid (~128 buffer units), and a depth layer's pull is 1/256 of the distance (66 units at 500), so a layer TIED its base past a few hundred units and the LEQUAL winner changed pixel by pixel, frame by frame -- the "only on the far mips" picture. Model (`f24_depth2.py`): layer 1 ties on 16% of pixels at 300 units, 52% at 500, 84% at 1200; on the reversed map 0% to 8000. Fix: the eyes' map is reversed (`pica_matrix.h`: scale -1, offset 0, near 1, far 0), the test GEQUAL, the clear 0; the sun-shadow map keeps its own convention (`kShadowDepthMap*`, `DepthState::sunMap`). Host test `testADepthLayerStaysNearerAtEveryDistance` (f24 model of the PICA's arithmetic over 20..18000 units: 0 ties; the old map ties 48/64 at 1000 units); with the old constants the suite fails 17 checks.

**Evidence -- Old 3DS** (old3ds-lan167, 268 MHz, L2 off, stereo on, HD from RomFS), `AUTOQUIT=60 LEVEL=6 HDROMFS=1 GOD=1 NOCLIP=1 AT=-2143,3040,-2700,240 ARENA=OLYM_7 CAPTURE=300,302,304`, the merged main (dd23cdd6) with and without both fixes, FRESH both: the boot log states the map (`depth: map z*1.0+1.0 ... test=LEQUAL` / `z*-1.0+0.0 ... clear=0x000000 test=GEQUAL (reversed)`); frame 300 differs on 10,438 pixels; the pyramid face that read as black-and-white speckle (the dark stripes fighting their mirror) is a clean mirror after; mirror panels drawn where they were dark. The extra frame-to-frame change in the after run is the level's blue crystal effects drifting through the view (present in the Linux frame too), not geometry. The distant flicker cannot be captured as a still (the owner, 2026-11-29): its evidence is the model and the host test, and the owner's eye on the console.

**Census (corridors included):** over every arena and corridor of LEVEL3-8, 6,478 overlapping coplanar pairs, 6,436 in one node list; the area rank disagrees with file order on 765 (421 in arenas), 296 with a mirror; file order's deepest stack is 4 (MUSE_4 triangles 147-149).

**Upstream:** the same fix against nautilusbits/mdk-sdl main 367cc6fc (`src/game/level/Layers.cpp`: the plane sorted by index; its test `AFloorHalfUnderAMirrorTileIsOverIt` flipped and renamed, a synthetic case added), built and tested with their CI's own toolchain (zig 0.16.0, dxc v1.9.2609; game tests 617/617, the 2 formats failures are movie files missing from this install), before/after from their binary at the OLYM_7 views (~31-34k px of 1280x960 changed) -- pushed for the owner to show the maintainer as branch `pr/layers-file-order` on colbyshores/mdk-3ds (3657ee35; 1 commit ahead of their main, 0 behind). The history shows the area rule is upstream's own (97872332, 2026-10-07, ported here on 2026-10-21); nothing of this port is in their tree.

**Checks:** 3DS and Linux builds 0 warnings; `vm_tests` rc 0 (PicaMatrix, ArenaLayering, DepthLayersAndDepthPull, MirrorBakedCubes); `c3d_frame_test.sh` PASS (67 checks, 168 arms red) with the new `depth-maps-paired-by-target` and its two arms; `tools/check.sh` ALL GATES PASSED. Independent review: no blockers; fixed its findings -- the depth cache now tracks the sun map's LEQUAL (a draw after castShadows reinstalls), the inset reset quad stores exactly the far value (-1e-8: it stored ~17 units and would have rejected inset geometry past ~19,200 units), the new depth-map gate, the fog-table and toF24 comments, D9's stale figures, OPEN_ITEMS' closed depth entry marked superseded, D10's side effect (large surfaces listed after a detail now carry a layer).

**Not verified:** the owner's New 3DS (the deciding check for the flicker: Mandarine draws depth through OpenGL, not the PICA's f24, so an emulator cannot show it); a capture of the flicker itself (a still cannot).

## 2026-11-29 -- LEVEL6 out-of-memory closed on the owner's New 3DS (docs/TODO.md item 1)

**Evidence:** the owner's session on the CIA of 1bcbb80d (md5 7c5c5945295c3d12dfcb1b4c0b3d80ae; New 3DS, 804 MHz + L2, 64 MiB mode, stereo on; log pulled over ftpd from 192.168.4.90, kept as `.git/mdk-review/mirror-room-2026-11-29/owner-run-2/mdk.log`). Boot states `depth: map z*-1.0+0.0 ... GEQUAL (reversed)`. LEVEL6 played through to `special_event ended the level in OLYM_10`, statistics, a save, LEVEL3 loaded; `exiting after 62045 frames` by the system (aptMainLoop), no `mem[OOM]`, no new crash dump. Main heap at arena entry: OLYM_7 24.6 MB, **COLYM_7 25.3 MB** (the run of 2026-11-28 reached 30.5 MB there and ran out at 31.36 MB), OLYM_8 25.0, OLYM_10 24.6; the level's peak 25.27 MB of the 33.43 MB heap. Pose caches 0.6-1.0 MB at every stop (evicted 173, blocked at the cap 325 frames, all in OLYM_7/COLYM_7).

**Seen in passing, not looked at:** `flow: the fall of level 3 did not load (the renderer refused the fall's ground or meshes)` after the save; level 3 itself loaded and ran.

## 2026-12-01 -- the CIA ran out of main heap in LEVEL4 and LEVEL7: the updater held 4.4 MB (branch fix/updater-heap)

- **What:**
  - `mdk::updaterRelease()` (`mdk_3ds/src/updater/mdk_updater.{h,cpp}`) tears the self-updater down: worker joined, AM/SOC/curl closed, the 4 MiB socket buffer and the 128 KiB worker stack freed. It is called before every level load (`main_3ds.cpp`, after the front screens), and from the main menu as soon as a check settles as up to date, failed or cancelled. Once released it stays down for the session (one check per boot, as before).
  - The main menu starts no game while an update downloads or installs (`updaterBusy()`, owner): accept/back wait until it completes, is cancelled (B) or fails. Without this, the level load's release would cancel a download or stop an install mid-write.
  - Submodule `3ds-updater`: a `CURLOPT_XFERINFOFUNCTION` aborts the check and the download when cancel is set. Before, only the download's write callback saw cancel, so a shutdown during a slow check blocked on the 30 s `CURLOPT_TIMEOUT` per source.
- **Why (measured, the owner's New 3DS at 192.168.4.90, CIA 1.0.3, 64 MiB mode on purpose, the Old 3DS budget):**
  - `mdk.log` ends `FATAL: operator new failed -- the main heap is exhausted` at LEVEL7 CDANT_5 (`used=31252472` of `cap=32653312`); `mdk.prev.log` has the same abort at LEVEL4 spawn (`used=31095792`). Every `.3dsx` session (124 MiB) survived; every CIA session since the switch has `avail=64110592`.
  - `mem[renderer]` (main heap in use at boot, before any level) was 707,232-710,912 bytes in the 11-28/11-29 logs (`.git/mdk-review/crash-2026-11-28/`) and is 5,117,512 now. The only new boot step is `updater: check started`; the library memaligns a 4 MiB `socInit` buffer from the main heap at init and keeps it until exit.
  - The main heap itself is also 0.82 MB smaller than on 11-28 (`avail` 64,933,888 -> 64,110,592: the bigger image, curl/mbedtls linked in).
  - Without the updater, the same runs peak at about 26.9 MB (LEVEL7) and 26.7 MB (LEVEL4) against 32.65 MB.
- **Review (AGENTS.md 0, a fresh read-only reviewer):** no blockers. Fixed from it: the B press that cancels a download no longer also reaches the menu as "back" (the lock is read before the prompt); Y followed by A within the worker's 25 ms poll no longer starts a game (`updaterBusy()` counts a taken offer); the submodule's comment no longer claims DNS is cancellable (devkitPro curl has no threaded resolver; a cancel lands after `getaddrinfo`), and the check no longer starts the GitHub source once cancelled. Left as is: an `updater: state -1` line after a release; the updater stays up through the briefing and fall when the player leaves the menu while a check runs or an update is offered (the level-load release is the guarantee, owner 2026-12-01).
- **Not this bug:** Luma dump 43 (2026-11-30, CIA) is a null read (`far=0x18`) on core 1 from an earlier build; this abort writes no Luma dump (it is `abort()` after the FATAL line).
- **Evidence:** `make -C mdk_3ds mdk.elf` builds with `THREEDS_UPDATER` live (no new warnings; `cancel_xferinfo_cb`, `updaterRelease`, `updaterBusy` linked). `tools/check.sh`: the three contract gates PASS; `audit_r11_idiv` flags `menu_screens_3ds.cpp` `done * 100 / total`, which fails the same way on `main` (pre-existing). No hardware run yet: the confirming run is a CIA on the owner's console showing `updater: released (...)` and a `mem[level-data]` about 4.4 MB below today's.
- **Commit:** this entry's commit on `fix/updater-heap` (and the submodule's).

## 2026-12-01 -- a pre-level main-heap budget, so a resident leak is loud on the first boot

- **What:** `kPreLevelMainHeapBudgetBytes` (1 MiB) and `preLevelHeapOverBudget()` in `mdk_3ds/src/platform/heap_split_policy.{h,cpp}`; `heapUsedNow()` in `heap_probe_3ds`; `main_3ds.cpp` probes `mem[menus-done]` after the updater's release and logs `WARNING: main heap holds N bytes before the level loads, over the ...-byte budget` when over. Host test `testThePreLevelBudget` (tests/scripts/heap_split_tests.cpp).
- **Why (owner, 2026-12-01):** the updater's 4.4 MB sat in the main heap from 1.0.0 to 1.0.3 and was visible at boot to anyone who compared `mem[renderer]`/`mem[menus-done]`; nobody did, and the CIA crashed in LEVEL4/LEVEL7. Measured: 5,042,792-5,043,256 bytes at `mem[menus-done]` on boots into levels 4-7 (CIA 1.0.3), ~0.64 MB of it the game's own. Owner: keep it in code only for now (no runbook change).
- **Cost:** one `mallinfo()` and a compare per level entered from the front screens; nothing per frame.
- **Evidence:** 3DS build clean; standalone heap tests 0 failures; full host suite (`make -C tests/scripts test`) exit 0; fresh read-only review: no defects. Contract gates as before (the R11 screen's pre-existing `done * 100 / total` hit is unchanged).
- **Commit:** this entry's commit on `main` (not pushed).

## 2026-12-01 -- "PRESS A TO RESTART" did nothing after an update installed

- **What:** `menu_screens_3ds.cpp` acts on the relaunch press (exitReason `updater relaunch`, break to the ordinary exit) before the loop's no-event `continue`, instead of only after a menu event; `updaterBusy()` also covers `ReadyToRelaunch`, so the menu stays locked after the install and A belongs to the restart alone (owner).
- **Why:** owner's New 3DS, CIA `mdk-1.0.3-newcode` updating to 1.0.4 from archive.org: the install completed, the prompt showed, A did nothing. `relaunchQuit` was set by A but checked only after `if (next == Event::None) continue;`, so it took a menu event in the same frame (A also selecting an item) for the quit to happen -- which is how the 11-30 Old 3DS validation passed. The rest of the update flow worked (owner: "other than that it looks good").
- **Note:** the updater that runs is the installed build's, so this reaches players from the release after the one that carries it. Workaround until then: HOME, close, restart (the install is complete).
- **Evidence:** 3DS build clean; gates as before (pre-existing R11 hit only); fresh read-only review: nothing blocking (START maps to the same `keys.accept`, so it is locked too).
- **Commit:** this entry's commit on `main` (not pushed).

## 2026-12-01 -- the boot log names the build's version

- **What:** `main: MDK 3DS version X.Y.Z` right after `main: heap split`, from `mdk::buildVersion()` (the updater's local triple, bumped with `cia/VERSION` every release).
- **Why (owner):** the 1.0.5 smoke log could not prove which build ran -- 1.0.4 and 1.0.5 log identically on that path.
- **Evidence:** 3DS build clean; gates as before; fresh read-only review: nothing (C++ linkage resolves with and without `THREEDS_UPDATER`; logged after `log3dsOpen`).
- **Commit:** this entry's commit on `main`, before the 1.0.5 CIA is rebuilt (not pushed).

## 2026-12-01 -- release 1.0.5 on archive.org, after an appliance soak

- **What:** the 1.0.5 CIA built from `3638349d` (version 1029, 245,818,304 bytes, SHA-256 `8f87362125944f15f8a97f0a75c17ff7d2f9a2ff93447b19ff8073b0116bf0b1`, md5 `1077956bbb2b23b20ac922ae74fd85c0`) is `mdk.cia` on archive.org item `mdk-3ds`, live 21:35 UTC; the item description's SHA-256 was swapped to it. GitHub not updated (owner to decide).
- **Soak (Old 3DS appliance `old3ds-lan167`, throwaway `throwaway/soak-hw`, harness tag + a `MAINCAP` knob clamping main to the CIA's 32,653,312):** 9 FRESH cycles -- level routes 3-8 with HD, doubled L4 and L7, and a menu-to-New-Game run with the updater live. No FATAL, no `WARNING: main heap`, no new Luma dump (newest stays #37). Peak main 22.8-25.5 MB (margin 7.2-9.8 MB); lowest linear free 4.01 MB (L8). `mem[menus-done] used=713568` with the updater released. Gap: the L7 route does not reach CDANT_5; covered by the owner's 1.0.4/1.0.5 runs (1.0.5 LEVEL7 peak 27.38 MB).
- **Found, not fixed:** the appliance's update check failed `BADCERT_EXPIRED`; archive.org's chain verifies against the embedded bundle from the workstation (Go Daddy G2, to 2037), so the appliance clock is the likely cause (the leaf expires Feb 2027). The embedded bundle does NOT verify api.github.com/github.com today (code 20), so the GitHub fallback is dead until the library's CA bundle is regenerated.
- **Evidence:** public download SHA-256 equals the local build; `modify_metadata` 200 (task 5783684022). Soak logs: session scratchpad `soak/`.
- **Commit:** this entry's commit on `main` (not pushed).

## 2026-12-02 -- the heap's out-of-memory evidence: the refused size, the largest block, every refused texture

- **What:** `operator new` is replaced (`platform/heap_probe_3ds.cpp`): on a refusal it logs `heap: operator new REFUSED: N bytes asked, largest block M, free F in an arena of A (cap C)` before the FATAL line. `heapLargestFree()` bisects `_malloc_r`/`_free_r` under newlib's recursive malloc lock (~13 pairs, 4 KiB resolution) and every `mem[...]` line now carries `big=`. The renderer's three main-heap pixel buffers (`expandIndices`, `expandRgba`, the chunked `startExpansion`) log each refusal with the same numbers (first 64, then every 64th). New probes: `stats-open`/`briefing-open`, `stats <page>` on each statistics page, `stats-close`, `fall-open`, `fall-refused`, `fall-close`.
- **Why (owner, 2026-12-02):** on the owner's New 3DS (CIA 1.0.5, 64 MB mode) level 6 -> stream -> level 3 -> stream -> statistics aborted on the briefing with `FATAL: operator new failed -- the main heap is exhausted` while `mem[OOM]` read used 5.0 MB, **free 25.7 MB**, arena 30.76 of 32.65 MB: a fragmented heap, not a full one -- and the log could not say what was asked for. The same session's fall before level 3 had been skipped as "the renderer refused the fall's ground or meshes" with no reason (a silently refused pixel buffer). Owner: the better logging goes to main with the fix.
- **Review (fresh read-only):** one blocker, fixed -- GCC deleted the bisection's `malloc`/`free` pairs as builtins at -O2 (every trial "succeeded", `big` read the whole heap); now `_malloc_r`/`_free_r`, disassembly shows both calls under `__malloc_lock`. Also fixed: the nothrow comment (`std::stable_sort`'s buffer uses nothrow new, which reaches this operator new and aborts as before), a duplicate first-page probe, the refusal limiter.
- **Evidence:** `make -C mdk_3ds mdk.elf` clean (no warnings); `operator new(unsigned int)`, `heapLargestFree`, `logPixelsRefused` linked. `tools/check.sh`: three gates PASS, `audit_r11_idiv` only its pre-existing `done * 100 / total` hit. Full host suite (`make -C tests/scripts test`): every suite green except `frame_gate_test.sh`'s live arm -- `tools/runner/gates_frames.py` renders `L3_f1` from the prebuilt `build-linux/mdk` (Nov 30; `linux_binary_fresh_test` says it is current) through lavapipe on `:99`, and its hash is now `3e3242b9aa8facab`, not the recorded `bd89590432e89a1e`. This diff touches only 3DS sources the Linux binary never builds, so the gate reads the same with or without it: an environment change on this workstation since 2026-12-01, left open (docs/OPEN_ITEMS.md). The suite's last step (`tick1`, skipped by make after the failure) was run by hand: all cases match the oracle.
- **Commit:** this entry's commit on `fix/level-end-hang`.

## 2026-12-02 -- the main heap no longer fragments level by level (the black statistics screen and the abort after level 3)

- **What:**
  1. **The HD copies table is a level's** (`mdk_render_forget_hd_records`, `render_c3d_hd_set.h` / `04_streams.inc`): between levels -- after the level's teardown frames, after the stream's, and before each load -- the unlinked resident copies are freed (the GPU waited out), in-flight HD reads discarded and the channel settled (up to 500 ms), and the records, their path strings, the path map, the queue and the eviction scratch freed. Refused with a log line while a texture links a copy or reads will not settle; asked again at the next point.
  2. **The draw queue's back buckets are reserved with the front ones** (`DrawQueue::reserve`): the renderer's reserve(256, 64) at creation never reached them, so the second arena's buckets grew mid-level.
  3. **A refused texture pixel buffer falls back to the linear heap** (`pixelsFromLinear`/`freePixels`, `04_textures.inc`) when 8 MB of it would remain free -- between levels always, in play practically never.
- **Why:** owner's New 3DS, CIA 1.0.5: level 6 -> level 3 -> statistics -> black screen for a long time -> abort to HOME. The chain harness (`throwaway/chain-hw`: the campaign on routes at the CIA's heap cap, every malloc/free and newlib `_r` call wrapped and mapped by caller and generation) reproduced it in two levels and showed why: hundreds of 20-130-byte blocks made DURING play and kept for the session -- 44 of 48 sampled were the HD table's path strings and map nodes, the rest libctru's linear-heap rbtree nodes and newlib's `_Balloc` -- scattered through the heap's middle. After level 7, 23.8 MB free gave a largest block of 5.9 MB; the fall's 1024x1024 ground (5.6 MB) was refused ("the renderer refused the fall's ground"), then a 1 MB / 2.3 MB `operator new` aborted. The statistics' black screen is the same refusal for its 2.8 MB picture buffer.
- **Measured (appliance, Old 3DS, chain harness):**
  - before: cycle 1 aborted after level 6 (`big` 5.9 MB from the first level on, fall refused); cycle 2 aborted loading level 3.
  - after fixes 1-2 (cycle 3, ALLOCMAP, 30.76 MB cap): levels 7, 6, 3, 4, 8 back to back, every fall loaded, no FATAL, `big` steady at 8.1-8.3 MB after every level; the HD table's blocks gone from the map. The level-8 stream killed Kurt (no steering), which ended the chain at the menu.
  - final code: see the commit's follow-up entry (cycles 4-5, no ALLOCMAP, the CIA's 32.65 MB cap).
- **Reviews (two fresh read-only):** no blockers. Taken: the forget settles the reader itself (a read in flight at a level's end would otherwise have kept the table through the fall); pins are cleared before the settle (a timeout would have re-read the level's set); the fallback is bounded by a linear-heap margin (scratch blocks beside textures fragment the linear heap in play).
- **Evidence:** `make -C mdk_3ds mdk.elf` clean; `tools/check.sh` as before (three gates PASS, the R11 screen's pre-existing hit only); full host suite green but the frame gate's live arm -- the same `3e3242b9aa8facab` with the rebuilt `build-linux/mdk` (the draw-queue change does not move the frame; docs/OPEN_ITEMS.md); `c3d_frame_test.sh` re-run on the final renderer files.
- **Still open:** libctru's linear-heap rbtree nodes (one 20-byte main-heap block per live linear allocation, made wherever malloc finds room) and newlib's `_Balloc` cache still leave a few tiny pins a level; `big` holds steady with them (docs/OPEN_ITEMS.md).
- **Commit:** this entry's commit on `fix/level-end-hang`.

## 2026-12-02 -- the heap fix verified across the whole campaign on the appliance

- **What:** the chain harness (`throwaway/chain-hw` a6d44774: `CHAIN=1` without `ALLOCMAP`, main heap at the CIA's 32,653,312) on `old3ds-lan167` with the committed fix (`edf4e42e`).
- **Cycle 4** (Kurt not kept alive): levels 7, 6, 3 -- the owner's crash stretch -- and the fall before level 4: 0 REFUSED, 0 linear fallbacks, 0 FATAL, `big` 9.67 MB at every transition; a missile killed Kurt in that fall (nobody steers), which ended the run at the menu.
- **Cycle 5** (the harness lands Kurt / ends the stream survived when nobody steering kills him; it did once, in the level-8 stream): levels 7, 6, 3, 4, 8, 5 in order, every fall loaded, the end reached at the main menu (`exiting after 58561 frames: harness chain done`). 0 REFUSED, 0 linear fallbacks, 0 FATAL, no new crash dump; `big` 11,352,128 and `arena` 21,266,400 at EVERY level-teardown, stream-teardown, stats-close, fall-close and menus-done -- the heap left by the sixth level is the heap left by the first. Peak used 26.08 MB of 32.65. The HD table forgotten at each level end (127/100/124/101/189/103 records), never kept.
- **Before the fix, same harness:** an abort after the second level (cycles 1-2).
- **Logs:** session scratchpad `chain/run4/`, `chain/run5/`.

## 2026-12-02 -- release 1.0.6: the heap fragmentation fix

- **What:** `mdk_3ds/cia/VERSION` 1.0.6 and `updater_host_local_version` 1.0.6 (moved together; AM refuses a same-version install). Carries `3bb3f93e` (the OOM evidence logging) and `edf4e42e` (the heap no longer fragments level by level), verified across the whole campaign on the appliance (entry above).
- **Why (owner, 2026-12-02):** push to the fork and build; the CIA goes to the owner's 3DS over FTP for a local test first, and to archive.org and GitHub only after that test.
- **Evidence:** the CIA's hashes and the FTP push below; publication after the owner's test.

## 2026-12-02 -- the bottom screen's backlight is off while MDK runs

- **What:** `platform/bottom_screen_3ds.{h,cpp}`: gsp::Lcd opened after `gfxInitDefault` and the bottom backlight powered off; lit again at the HOME menu (the APT suspend hook, main thread), dark again where the three frame loops take the resume flag (main thread, the game in front), lit before every `gfxExit` (the ordinary exit and both early failures) and in both out-of-memory abort handlers. Sleep needs nothing (the LCDs go off with it).
- **Why (owner, 2026-12-02):** MDK draws only on the top screen; the bottom one sat black with its backlight on. Rolled into the 1.0.6 build.
- **Review (fresh read-only):** no blockers. Taken: the wake hook runs on APT's own thread and fires while MDK sits suspended behind HOME, so it only sets the flag and the darkening moved to the frame loops; the header names the real threads. Open to check on hardware: lid sleep/wake in game and from HOME, and an original 2DS (one panel).
- **Evidence:** 3DS build clean; gates as before (the R11 screen's pre-existing hit only); full host suite green but the frame gate's known environment hash (docs/OPEN_ITEMS.md); `tick1` by hand: all cases match. Test CIA `mdk-1.0.5-heapfix-bottomoff.cia` (numbered 1.0.5 so the updater offers 1.0.6) pushed to the owner's 3DS over FTP for the local test.
- **Commit:** this entry's commit on `main`.

## 2026-12-02 -- 1.0.6 published (after the owner's test), and the docs refreshed

- **What:** owner tested the 1.0.5-numbered test CIA on their New 3DS ("yes its fixed") and said go. The 1.0.6 CIA from `900a0e8c` (version 1030, 245,822,400 bytes, SHA-256 `fdef11f4d8fb2a637f29b7375c0493202edf95dc22654ea93a088f073824e421`, md5 `87a30b4e2cfdbd510e82a9a821e3cd95`; no texture re-converted; SMDH gate clean) is `mdk.cia` on archive.org `mdk-3ds` (live 18:40 UTC; the public download's SHA-256 matches; the description's SHA-256 swapped, task 5784818081) and GitHub release `v1.0.6`, Latest, target `900a0e8c` (the latest-download link serves 245,822,400 bytes).
- **Docs:** README (the `.cia` and its 64 MB mode, the updater and its packages and files, the dark bottom screen, the log's OOM line); docs/3DS_ARCHITECTURE.md section 3 (the `.cia`'s heap; "no level leaves a block behind"); vault incident `40-incidents/2026-12-02-main-heap-fragmentation-level-pins.md`; the release runbook's owner-tests-first step.

## 2026-12-02 -- cleanup: the R11 screen, the frame golden, the updater's CA bundle

- **R11 (owner's list):** the updater's download percent was `(int)(done * 100 / total)`, a 64-bit divide (`__aeabi_uldivmod`) and the R11 screen's only candidate. Now the counts go to 32 bits (the CIA is far under 4 GB; u32 -> float is one VFP instruction, where u64 -> float is `__aeabi_ul2f`), a float ratio, and 100% only once the last byte is in (float rounding could show 100% one byte short). `menu_screens_3ds.o` references no 64-bit helper; the screen reports no candidates. Review: the first version's comment ("needs none") was wrong -- it called `__aeabi_ul2f` twice; fixed.
- **The frame golden -- A CORRECTION.** The 2026-12-02 entries above call the frame gate's failure "an environment change on this workstation since 2026-12-01". That was wrong. A diagnosis (deterministic captures, a build of the golden's commit, a bisect) found the run/walk HUD badge (28b8811d/f2f38ed9, 2026-11-29): its 140 pixels are the whole difference, the golden was never re-recorded for it, and the 12-01 "pass" was a skip. Re-recorded with `regenerate_reference.sh`: oracle unchanged `fd0d5dce`, `cpp=3e3242b9`, gap 0.051% -> 0.233% (the badge; accepted, docs/DIVERGENCES.md D11). The first regeneration measured 2.645% because `capture_oracle.sh` defaulted to C# 1.1.1 (`d5bb66ec`), without the sky fix the golden was recorded from; the default is now `5f9ea5f2`. `gates_frames.py`: CONTRACT CLEAN; `frame_gate_test.sh` 15 checks pass (the fidelity arm now runs).
- **The updater's CA bundle (3ds-updater 797ecad, 052751b):** 2 roots -> 19, generated by `tools/make_ca_header.sh` from `tools/ca_roots.txt` (the system store; refuses a root within 5 years of expiry) and checked by `tools/check_ca_bundle.sh` over TLS 1.2 (what mbedtls 2.28 speaks): api.github.com/github.com chain to Sectigo E46 and GitHub's release-asset hosts to ISRG Root X1, so the GitHub fallback failed TLS; 2 of 6 hosts verified before, 6 of 6 after. The bundle is rewritten at every init, so it reaches consoles with the release that carries it. The CA file's write now checks `fclose` (a full SD card left a truncated bundle). Review: no blockers; the 19 roots are RSA or ECDSA P-256/P-384, all parsed by the 3DS mbedtls config. On-console proof of the GitHub path waits for an archive.org outage or a test that forces the fallback.

## 2026-12-02 -- main_3ds.cpp split: the level moves verbatim into level_3ds.cpp

- **What (owner's cleanup list):** `main_3ds.cpp` (3,496 lines, one 3,300-line `main()`) keeps the boot, the session loop and the teardown (521 lines); the level -- load, frame loop, end, teardown -- is `runLevel3ds` in `level_3ds.cpp`. The 2,921 moved lines are byte-identical but for the loop's two exits (`continue`/`break` -> `LevelEnd::Again`/`Exit`). The session's state comes in through `LevelLoop3ds` (15 references, bound to `main()`'s names); the function is global, as `main()` is, so every name resolves as before; the APT hook's flag stays one variable. The source checks follow the code (main_3ds_flow_test reads main_3ds.cpp then level_3ds.cpp as one text; run_end, solid_pin, frame_blend read level_3ds.cpp; arm_compile_check's flow subject is the two files; the hot-path corpus lists level_3ds.cpp as cold_always beside main_3ds.cpp, so the R11 screen's filter counts are identical before and after).
- **Review (fresh read-only):** no blockers -- the byte-identical claim re-verified; no escaping `break`/`continue`/`goto`, the only `return`s are inside lambdas; bindings, constness, lifetimes and function-local statics unchanged; the same `-Wshadow` set as before; the tests not weakened. Nit taken: main's comment names the split.
- **Hardware (cycle 7, the chain harness with the same split applied by markers, `throwaway/chain-split`, CIA cap, no ALLOCMAP):** levels 7, 6, 3, 4, 8, 5 and the menu; 0 FATAL, no new crash dump, every fall loaded, the HD table forgotten at each level end, `screen: the bottom screen's backlight is off`. `big` 7.69 MB at every transition (steady; cycle 5's run of the pre-split code held 11.35 MB, cycles 3-4 8.3-9.7 MB: the steady level varies run to run with where the remaining tiny pins land, docs/OPEN_ITEMS.md); 5 fall texture buffers (600x360, 1024x256) refused by the main heap and taken from the linear heap by the fallback.
- **Pre-existing, unchanged by the split:** `arm_compile_check.sh` (not in `make test`) has 40 mutants that do not compile, identically before and after (docs/OPEN_ITEMS.md).
## 2026-12-02 -- the circle pad steers the snowboard (as it moves the bomber's target)

- **What:** on the snowboard the 3DS circle pad moves Kurt as X, Y, A and B do (owner): its x steers like the turn/strafe keys (`Snowboard::turnInput`, magnitude kept: a full tilt is a held key), its y pushes or brakes like forward/back (`Snowboard::speedInput`) when the stick is held more up or down than sideways, the harder of stick and keys winning (`dominantAxis`, moved from bomber.cpp into `game/input.h` and shared). While Kurt rides the board the circle pad does not look or (swapped) walk (`HidFrame::boardSteers`, from `runtime->rides().onBoard()`); the C-Stick keeps its job. README controls and docs/DIVERGENCES.md D12 (the bomber's stick, bc990900, recorded with it).
- **Why the pad never steered before:** the board's C# steer reads the mouse, but `Player::mouseLook` drains `mouseX` every frame before the steps, so the circle pad's look never reached the board; and up/down had no path at all.
- **Review (fresh read-only):** no blockers. Taken: the circle pad stops looking on the board (it would have tilted the camera to its clamp while pushing); the push needs the stick held more up than sideways (accelerate() takes any non-zero input as a full push, so steering would also have pushed); the comment's reason corrected; the docs. Parity: with the stick centred every path is the C#'s (the Linux frontend never sets the stick).
- **Evidence:** `snowboard_stick_tests.cpp` (new) and `input_3ds_tests.cpp`'s board-mode checks pass, `bomber_cursor_tests` unchanged; host suite and gates: see the commit. Feel on the console: the owner's test build.

## 2026-12-02 -- the 40 mutants arm_compile_check.sh could not compile, re-anchored

- **What:** every mutation arm and probe that `tests/scripts/arm_compile_check.sh` could not build now compiles for the 3DS target and still turns the check it names red. Test scripts only, no product source.
  - `main_3ds_flow_test.sh` (4 arms):
    - arm 00 (the in-loop refresh deleted) removes the whole `if (runtime) {...} else {...}` pin refresh, using the new brace-matched `pin_branch_span`. The old line-by-line strip left a dangling `} else {`.
    - arm 15 (batch 99's single-name pin) replaces that if/else with `setSolid({runtime->currentArena()})`.
    - arm 16 (the frozen pin added as the last writer) now lands in the runtime branch, as a one-name list.
    - arm 18 (objects before the arena) moves the arena-draw block below the object pass. Moving the pass up had put it ahead of the `layeredBack`/`roundWatching` it reads.
    - Check 6's `frozen` pattern now also matches the brace-initialised one-name list (`setSolid({runtime->currentArena()`). This widens the refusal. Without it, the batch-137 spelling of the defect would pass.
  - `c3d_frame_test.sh` (29 arms, 7 probes):
    - 18 arms append a write after the index expansion's helper call. Each now declares the `uint8_t* pixel = pixels + slot * 4u;` that expandIndexRows no longer has, and the `out[(size_t)x * 4 ...]` spellings became `pixels[slot * 4u ...]`.
    - 9 third-filler arms and 3 probes take the `mipLevels` that the rewired call site passes.
    - Arm 15 records a `PreparedDraw` (what `drawRecorded` takes now).
    - Arm 101 is re-anchored on the column-0 `void mdk_render_begin_frame`.
    - Probe 04 passes `levels` to both expansions.
    - Probe 08 puts its `using mdk::pica::texelBytes;` after the includes, ahead of every call it unqualifies.
    - Probe 14 is re-anchored on the RGBA call, whose `row` it reads.
    - Probe 27 hoists its local above the braceless `if (!prepacked)`.
  - No arm was obsolete and none was deleted.
- **Why:** an arm that cannot build is a mutant of nothing (review-14 F3). The mutations had gone stale as the code moved on (docs/OPEN_ITEMS.md, closed).
- **Evidence:**
  - `arm_compile_check.sh`: PASS, 287 mutants, 0 diagnostics.
  - `c3d_frame_test.sh`: PASS, 67 checks, 168 arms red, 29 probes green.
  - `main_3ds_flow_test.sh`: PASS, 22 checks, 64 arms red, 24 probes green.
  - `make -C tests/scripts test`: rc 0.
  - `gates_batch_integrity.py --staged`: PASS.
  - A fresh read-only review found nothing material, and it judged the check-6 change a strengthening.

## 2026-12-02 -- the last heap pins, and Kurt's sprite archive read once per session

- **What:** (1) the session's small GPU objects are made at renderer creation and the dtoa caches at thread start (320db059, d665a6a3); (2) the renderer's per-frame lists are reserved at creation at their measured sizes (56b02c61); (3) `TRAVERSE/TRAVSPRT.BNI` (2,333,436 bytes) is read in `main` before the first level and kept for the session, and its decode caches are given back at each level's end (`Bni::forgetDecoded`).
- **Why:** (3): chain cycle 10 (ALLOCMAP build, Old 3DS) died at level 3's load with `operator new` 2,333,436 refused, largest block 1,997,690 of 14.4 MB free; a libctru free-list node had halved the main heap, and this was the load's largest contiguous request.
- **Cost:** the archive stays resident between levels (main heap `used` at teardown 1.04 -> 3.52 MB).
- **Evidence:** cycle 8 (ALLOCMAP) found the pins; cycle 9 (CIA cap) 0 main-heap refusals, `big` 8.7-16.6 MB; cycle 11 (CIA cap, final code) levels 7,6,3,4,8,5 and the menu, no FATAL, no crash dump, `big` 9.7-13.6 MB at the level teardowns, 4 screen pixel buffers taken from the linear heap by the fallback. Host suite, gates and arm_compile_check exit 0. Reviews: no blockers (the sprite read's placement and the caches were the review's findings, both taken).
- **Owner test:** test CIA (numbered 1.0.6) on the owner's 3DS, `/cias/mdk-1.0.7-test.cia`; production waits for the owner.

## 2026-12-02 -- the emergency reserve: a level's ending no longer aborts on a full main heap

- **What:** 256 KB of the main heap held from boot (at its base); the replaced `operator new`, when malloc refuses, gives it back once (under malloc's lock) and retries before it aborts; `main` re-arms it before every level, only where it lands near the heap's base. The pre-level budget leaves it out (`heapReserveHeld`). No borrowing from the linear heap (owner: an antipattern, kept only as a last resort).
- **Why:** the owner's level 8 on the 1.0.7 test CIA (after level 4) aborted to HOME at the level's real ending -- the arena breaking up, Kurt rising (`ScriptRuntime::endTheLevel`, which allocates the break-up while the whole level is loaded): main used 29.1 of 32.6 MB, `operator new` 198,852 refused, largest block 215,028. Every owner crash to HOME has been at a level's end.
- **Why testing missed it:** the chain harness ended each level at a short noclip route's end and never ran the real ending. A temporary TOUR harness (`throwaway/chain-v2`, never on main: every arena in order, then the real ending) now does.
- **Evidence:** appliance cycle 12 (CIA cap, TOUR=20): levels 7,6,3,4,8,5, every arena, all six real endings -> stream, stats, fall; no FATAL, no crash dump, the reserve never needed; level 8 peaked at 27.6 MB (the owner's play 28.9). Owner: the last two levels played through on the test CIA without a crash. Two fresh reviews (the borrow, then the reserve): findings taken. Gates, arm_compile_check and the host suite: see the release commit.
- **Next (1.0.8, docs/PLAN_1.0.8.md):** make level 8 hold less in play -- the arena views churn at a door's bubble edge (GUNT_2 built and released ~40 times in the owner's log), and the other arenas could be released when the ending starts.


## 2026-12-03 -- 1.0.7 published

- **What:** v1.0.7 (commit 43c0b34f: the emergency main-heap reserve, Kurt's sprite archive once per session, the renderer reserves, the snowboard stick) published as `mdk.cia` on archive.org `mdk-3ds` (history kept; description SHA-256 swapped, one occurrence) and as GitHub release v1.0.7 (latest).
- **Evidence:** SHA-256 5ed7be71f83f584eac9a65739195a5fa8286ef52a8e94484dbee18266f58ae40 (245,838,784 bytes, title version 1031); the public archive.org download hashes to the same value. Before publishing: Linux build, gates, arm_compile_check (287 mutants) and the host suite exit 0 on 43c0b34f; no harness strings in the ELF; appliance TOUR cycle 12 and the owner's playthrough of the last two levels (see the entry above). Cycle 13 (the squeezed level-8 ending) was stopped unfinished at the owner's call.

## 2026-12-03 -- 1.0.8 candidate campaign: C1 (prebuild draws) wins, measured on the appliance

- **What:** every `docs/PLAN_1.0.8.md` candidate was branched as `throwaway/108-*` off `throwaway/chain-v2` (+ the `hwcap_600.bmp.log` capture-name fix, `throwaway/108-00-harness-fix` 52b621d9, selftest 19 PASS) and profiled serially on `old3ds-lan167` (Old 3DS, 268 MHz, stereo) under the adopted bar: steady mean AND p95 must beat the interleaved baseline by more than the run-to-run spread, pixel diff 0, no light-scene regression.
- **Baselines re-taken** (L8 GUNT_2 combat, `LEVEL=8 AT=-200,53,-7,0 ARENA=GUNT_2 GOD=1 AUTOAIM=1 HDROMFS=1 PROFILE=1`): 35.996 / 35.985 ms steady mean, p95 <=42.0/41.7 -- spread 0.011 mean, 0.3 p95, so the win bar was >0.3 ms on both. (The 2026-11-27 41.79 ms figure is stale.)
- **C6 (sub-span timers, c19f6e1e, throwaway only):** `hwendsub: prepare 0.01 shadows 0.34 queue 0.72 eyes+book 6.73 frameEnd 0.37` -- the end span is per-eye replay, which no backlog candidate addresses; C7-C15 stayed unbuilt except C13's count (shadow-lit enters=leaves=10040, 4.0/frame, immaterial) and C15 (deferred: needs Kurt/HUD build-draw splits).
- **C1 (prebuild draws): WINNER.** Steady 33.755 ms / p95 <=34.9 vs baseline 35.99/42.0 (mean -2.24, p95 -7.1); 3-vblank frames 127 -> 49. L4 FIXED `CAPTURE=600` left-eye captures byte-identical (md5 5f2944849cc5b35fd2cabc1cd38f8d4b). The L8 combat capture is not frame-deterministic even FIXED (5799 px in the central action blocks), so the diff-0 evidence is the L4 capture plus identical object-stream corner/draw counts. Host: tick1 + vm_tests goldens unmoved; `main_3ds_flow_test.sh` gained an `object_fill_pass` resolver for the skip pin (the fill and the draw are two `if (runtime)` blocks now). Promoted as `perf/108-prebuild-draws` (1f323b78 + 8b112121) by re-applying the move on main, not cherry-picking the throwaway (chain-v2's level file carries harness windows main does not).
- **C2 (late-frame no-SYNCDRAW): numbers win, HELD.** Steady 34.959 / p95 <=37.6, skips on 2568/2570 frames. It changes pacing, so per PLAN TODO 5 it ships only on the owner's panel verdict for tearing; staged clean on `perf/108-late-frame-nosync` (ca1cc01a), NOT merged.
- **Rejected under the bar:** C3 cull-before-transform (36.369/42.3, worse), C5 spark-one-draw (35.875/41.9, inside spread; host probe had shown a real 34-colour share at storm peak), C4 pose-part-boxes (alone 35.743/39.4; combined with C1 33.609/34.6 vs C1's 33.755/34.9 -- inside spread both ways, though `poseBounds` is 6.44% of tick1's instructions: the combat frame is GPU/vblank-bound, so the sim saving does not reach the period).
- **Not run:** L7 bomber / L8 route baselines were not re-taken as separate scenes; the soak (below) covers levels 7,6,3,4,8,5 in order.
- **Soak:** C1 in harness form (`soak-108` at a35fc5c5, `AUTOQUIT=3300 CHAIN=1 LEVEL=7 GOD=1 NOCLIP=1 HDROMFS=1 MAINCAP=32653312`, 298 MB push): levels 7, 6, 3, 4, 8, 5 each ended at their route's end, `harness chain done (the main menu)` after 58,099 frames, 0 FATAL/REFUSED/FAILED, `mem[chain-end] big=9,837,448`. Merged to main as 1f323b78 + 8b112121 after the full host suite and `tools/check.sh` passed on the promotion branch.

## 2026-12-03 -- 1.0.8 published

- **What:** v1.0.8 (commit fa10285e: C1 prebuild-draws, version pair 1.0.7 -> 1.0.8, title version 1032) published as `mdk.cia` on archive.org `mdk-3ds` (history kept; description SHA-256 swapped, one occurrence; upload + metadata both 200 via the internetarchive Python API -- the `ia` entry point is broken on this machine, `PackageNotFoundError`) and as GitHub release v1.0.8 on colbyshores/mdk-3ds. Code and tag pushed to `fork` (main fa10285e, `v1.0.8`); origin never pushed.
- **Evidence:** SHA-256 69d703672ef7d2c0eeabb5c40b69eae86acf9897d7e6493b6891348de7227b33 (245,842,880 bytes); live checks: archive.org metadata lists mdk.cia at 245,842,880 with the new SHA in the description, GitHub release asset at the same size. SMDH gate CONTRACT CLEAN on the built CIA. Appliance: candidate campaign above (C1 measured win, pixel-identical L4 capture, CHAIN soak of all six levels clean). The owner's own-device test CIA step (PLAN TODO 8) was superseded by the owner's direct production instruction for this release.
- **Held:** `perf/108-late-frame-nosync` (C2) -- measured win, awaiting the owner's panel verdict on pacing/tearing. `refactor/108-level-loop` and C15 deferred.

## 2026-12-29 -- 3D STYLE (issue #2) and 800PX MODE (issue #1), plus the wide-frame eye-plan guard

**What:**
- **3D STYLE** -- pause-menu row 28, `config.ini stereoStyle`, `EnhancedToggles::stereoStyle`, default DEEP. CLASSIC keeps the pause menu's 3D DEPTH / 3D SCREEN DISTANCE values exact; DEEP puts the screen's glass twice as far back and pushes the eyes to 1.28x the set separation, so foreground stands in front of the panel while the far scene falls to 0.64 of its set depth. The terms are n2o-remastered's (`n2o-remastered/n2o_core/src/game/view.c`: `DEEP_GLASS 2.0f`, `DEEP_PARALLAX 0.64f`); the eye factor is their PRODUCT (0.64 x 2 = 1.28) because n2o's parallax scales the whole convergence-doubled shift and MDK's separation is the physical eye base one step earlier in that chain (`mdk_core/src/render/camera_builder.h stereoStyleSeparation` / `stereoStyleConvergence`, derivation in the comment there). Applied at both entry points: the pre-level screens (`mdk_3ds/src/main_3ds.cpp`, `desc.stereo`) and every level frame (`mdk_3ds/src/level_3ds.cpp frameStereo`).
- **800PX MODE** -- pause-menu row 29, `config.ini wideMode`, default off. With the physical 3D slider at its bottom the top screen runs its 400x240 WIDE mode (the picture across 800 physical columns, half-width pixels, one mono target) instead of the narrow stereo pair. Gated by the CFGU model in `main_3ds.cpp`: the Old 2DS has no wide mode, so there the row is HIDDEN and the wish is never formed (`mdk_render_set_wide_available` -> `pica::wideModeWanted`); every other model offers it, and an unanswered CFGU hides it too. The slider always wins over the option. The renderer's entry is `mdk_3ds/src/render/c3d/03_eye.inc applyDisplayTargets` (wide-vs-narrow first, then the smoothing ladder of whichever mode runs: `buildWideLadder` 2x1 -> 1x1, `enterWide`/`exitWide`, `kWideDebounceFrames = 3`). The bloom is a narrow-mode path, so a wide frame keeps the glow through the billboards path and says so once.
- **THE WIDE-FRAME EYE GUARD** (DeepSeek review HIGH, fixed). The eye loop's `installEye` call had been rewritten as `(eye == 0 || !r->targetRight) ? ... ` split over two lines. That form broke four literal pins in `tests/scripts/c3d_frame_test.sh` -- `install-eye-per-eye-target`, `install-eye-target-order` and `install-eye-offset-sign` all read the call as ONE line through `call_sites`/`call_args`, and a two-line call gives them a truncated first line -- and silently disarmed three mutation arms (`install-fixed-target-for-both-eyes`, `install-targets-swapped-between-eyes`, `install-offset-negated`): a `str.replace` that finds nothing mutates nothing, so those arms reported green without reddening anything. The call is restored to the pinned physical form `installEye(r, eye == 0 ? r->targetLeft : r->targetRight, r->eyes.offset[eye]);` and the guard moved to where the frame's eye plan is made: `const float slider = (gfxIs3D() && r->targetRight) ? (float)osGet3DSliderState() : 0.0f;`, so a frame with no right target is planned mono and the replay loop never runs a second pass into a null target. The loop's own bound stays `eye < r->eyes.passes` unchanged on purpose: `c3d_frame_test.sh` pins that header exactly (`eye-loop-bound-is-the-eye-plan`, `eye-loop-uses-the-unchanged-plan-count`), and narrowing it there is the defect those pins exist to catch.
- Comment nits (DeepSeek LOW). `03_eye.inc` now says plainly that in the libctru this links (2.7.0) `gfxSetWide` is a store of the wanted mode into the gfx config byte and `gfxIsWide` reads that byte back -- `arm-none-eabi-objdump -d gfx.o` from the linked `libctru.a`: `lsl r0,r0,#1; strb r0,[r3]; bx lr`, no service call -- so the readback confirms the request and does not audit the panel, and the Old 2DS is kept out by the CFGU gate rather than a runtime refusal. `enhanced_menu.cpp`'s row-order comment names SWAP STICKS (27), 3D STYLE (28) and 800PX MODE (29). This ledger's 2026-11-27 SWAP STICKS line was corrected in place: row 27 is no longer the last setting row.

**Why:** owner 2026-12-29, GitHub issues #1 (the 800-column top screen) and #2 (the 3D "doesn't pop"). The eye-plan guard closes a review finding, not a shipped defect: `enterWide` already puts `gfxSet3D(false)` on the way in and `buildEyeTargets` builds the pair all-or-nothing, so no reachable state had a two-pass plan with a null right target -- the guard is the desync case, and it is placed where it cannot weaken a pin.

**Evidence (host, 2026-12-29):**
- `tests/scripts/c3d_frame_test.sh`: `PASS C3dFrame (67 checks, 168 arms adjudicated red, 29 probes green)`, exit 0. The three installEye arms name above are among the 168 adjudicated red, which is the direct proof that restoring the pinned call line re-armed them.
- `tests/formats`: 209,782 checks, 0 failures, exit 0 (includes the new `lighting_tests.cpp` rows for the 3D STYLE pair and the 800PX row).
- `tools/check.sh`: `CHECK: ALL GATES PASSED`, exit 0 -- audit_c_with_classes 0 violations, gates_vfp 0 blockers, audit_arm11_math contract clean, audit_r11_idiv no candidates, gates_core_parity both targets link the same core, gates_smdh SKIP (no built .cia), gates_frames deterministic and unchanged, gates_batch_integrity intact, gates_completion backed.
- `python3 tools/runner/audit_c_with_classes.py`: `VERDICT: CONTRACT CLEAN -- 0 violations` (413 files). `python3 -m tools.runner.gates_vfp`: `PASS blockers=0 reviews=0` (staleness clocks still waived by the 2026-10-21 freeze; substantive rules ran).
- Linux build rebuilt first so `LinuxBinaryFresh` is honest after the `enhanced_menu.cpp` edit: `cmake --build build-linux -j6` exit 0, 0 warnings; `linux_binary_fresh_test.sh` PASS.
- 3DS build: `DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM make -C mdk_3ds -j16` exit 0, `mdk_3ds/mdk.3dsx` 244,411,260 bytes, 0 compiler warnings (the only two `warning:` lines are make's jobserver notice from the `tools/*_etc1` sub-makes). Logs: `/tmp/mdk-emu-wide/{3ds_build,build_linux,formats,check_run,c3d_frame_test}.log`.
- Host unit tests added with the two options: `tests/scripts/menu_tests.cpp` (rows 27/28/29 labels and kinds), `tests/scripts/pica_matrix_tests.cpp` (`wideModeWanted`: slider dead zone 0.02/0.03, the Mandarine garbage value, NaN, disabled, Old-2DS unavailable, latched refusal), `tests/scripts/layer_tests.cpp` and `tests/formats/lighting_tests.cpp` (the DEEP/CLASSIC pair and the menu rows).

**Not verified (stated, not claimed):**
- **Emulator: not run in this session.** The shared Old 3DS was released to Turok by the owner on 2026-12-29, and the Mandarine pass over the wide/800px build is the next task, not this one. No emulator claim is made here.
- **Hardware: not run.** No Old 3DS or New 3DS capture, no wide-mode frame, no DEEP-vs-CLASSIC panel verdict. The wide mode's real panel behaviour (and whether `gfxSetWide` survives a frame swap on a console) is unverified on hardware.
- The 1.28x eye factor is derived from n2o's constants and arithmetic, not measured on a panel; the DEEP verdict is the owner's to make by eye.

**Commits on `fix/github-issues-2026-12-28`:** `b85471ca` (#2 3D STYLE), `4053a5df` (#1 800PX MODE), `12a325e6` (#3 Old-2DS backlight, below).


## 2026-12-30 -- Old-2DS shared-panel backlight guard (issue #3); the updater refresh (issue #4) is held back

**Issue #3 (`12a325e6`):**
- **What:** `mdk_3ds/src/platform/bottom_screen_3ds.{h,cpp}` now caches the CFGU console model from `bottomScreenInit()` called in `main()` before APT hook registration; `single_panel = query failed || CFG_MODEL_2DS (3)`. On a single-panel console `bottomScreenOff()` logs `stays on (one LCD panel)` / `stays on (model unknown)` and never calls `GSPLCD_PowerOffBacklight`; `bottomScreenLight(false)` skips re-darkening after suspend/wakeup; `bottomScreenRestore()`/`bottomScreenLight(true)` keep using the known-working transient `PowerOnBacklight(BOTTOM)`. Clamshells keep the old off/on behavior. `main_3ds.cpp` logs `screen: model N, bottom backlight ...` and reuses the cached query for the 800PX gate.
- **Not verified on hardware:** no physical Old 2DS (or 2DS) was available; compile/link passed (3DS build).

**Issue #4: NOT in this branch, still open.** The new engine (3ds-updater `e5022fe` and `753a5e4`) fails real installs on hardware, so the submodule stays at `052751b` and the link has no `--wrap=poll` (that library has no `__wrap_poll`). For the next attempt: plain `e5022fe` does not compile under MDK's `-Werror=format`, and `7a667dd6` on `fix/github-issues-2026-12-28` pins `8f7e823`, a local commit GitHub does not have.

**Commit branch:** `fix/review-2026-12-30`.

## 2026-12-30 -- 3ds-updater 85557ea (issue #4)

- **What:** `mdk_3ds/third_party/3ds-updater` from `052751b` to upstream `main` `85557eaff017123a2e805dab1aa801eb61275ff0` (`ea803fa` plus the larger log buffer MDK's `-Werror=format` needs), and `-Wl,--wrap=poll` for `THREEDS_UPDATER` builds. `mdk_3ds/src/updater/` is untouched. Never pin `e5022fe` or `753a5e4`: their multi-connection copy damages downloads.
- **Evidence:** compiles under MDK's `-Werror=format` and links with `__wrap_poll`; the library's own host tests pass. The engine was confirmed on hardware upstream as `ea803fa`.
- **Not run:** MDK's own check/download/install/relaunch on a console.
