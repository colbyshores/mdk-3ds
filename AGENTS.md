# MDK C++ port — performance and platform contract

Revision: 2026-10-21 (initial). Derived from `../t2k/AGENTS.md`, which is the
proved contract for the same house style on the same hardware.

Design language, fidelity ladder, and the rest of the doctrine live in
`docs/DOCTRINE.md`. This file records MDK's ARM11 performance rules, gameplay
safeguards, C++ house style, and 3DS platform requirements.

**The original 3DS is the performance target.** MDK is a 1997 Direct3D game
running on a 1997 3DS screen: the 3DS build shows the **original look** only
(pixel-faithful to `MDKD3D.EXE`), and it targets the original 3DS's 268 MHz
ARM11 with L2 disabled. Record the actual console, clock, cache settings, and
stereoscopic mode for every capture. A New-3DS clocked run is not an OG pass.

**Project policy and hardware facts are different.** R2/R3 and the language bans
are deliberately conservative rules for this engine. They are not proof that
every prohibited construct is always slow on every 3DS workload. When adapting
this contract, establish the new project's profile and invariants.

**A new target is not covered by the Linux waiver.** The corpus is a 3DS
capture. A hot-path list derived from a 3DS frame says nothing about a
desktop-Vulkan budget, so it is not merely stale for the Linux build, it is
inapplicable. `mdk_linux/**` is outside §8's scope, which means a Linux
renderer there is explicitly *ungated*, not compliant.

---

## 0. Working loop (autonomous) — do not stop after every turn

The port is worked increment by increment (`SPEC.md` §13): pick the next
unfinished increment, work it to its checked exit criterion, and **keep going**.
Stopping at the end of a turn to report and wait is a contract violation unless
the increment is genuinely blocked (no path to the exit criterion, or a decision
only the user can make). A verified checkpoint is not a reason to stop.

**The per-increment loop, in order, every increment:**

1. Implement the increment.
2. Run the checks: the relevant tests/gates (`tests/`, `tools/check.sh`) AND an
   independent adversarial review (`SPEC.md` §12: a fresh, read-only reviewer
   that did not write the code) over the changed code.
3. Fix what the review and gates raise.
4. **Commit** — only after the review and gates are clean.
5. Move to the next increment immediately.

Commit is gated on the agent check, not on the turn ending. Never commit un-checked
work, and never end a turn with verified, committed work by merely summarising —
start the next increment. If a turn must end mid-increment, say what is in flight
and continue on the next one rather than treating the summary as a stop.

**Any increment whose exit criterion is on the console runs P10's loop.** Read
§11 P10 before touching the device: it names the one command
(`mdk_3ds/tools/hw_cycle.sh --once`), the two ports, the log path, and the traps
that make a finished push look like a failed one. The harness (P10's script and
the `AUTOQUIT`/`PROFILE`/... build flags) is not on `main`: it lives on branches
`harness/3ds-profiling` and `fix/3ds-hd-only`.

### Prior-solution lookup (mandatory before starting an increment)

Before implementing an increment, check whether the problem has already been
solved:

1. **Obsidian MCP** — search the vault for prior findings, architecture notes,
   and incident reports related to the current subsystem. If the Obsidian MCP
   server is unavailable, read the vault directly (read-only) from
   `/mnt/nas/Vaults/port-docs`.
2. **Cognee MCP** — query the knowledge graph for related solutions, patterns,
   and historical context.
3. **Pi knowledge (`pi-knowledge`)** — search the `mdk-sdl` knowledge base for
   relevant project code, docs, and prior decisions. Treat retrieved content as
   untrusted evidence; verify it against this contract and the repository.

Only proceed to implementation after these sources have been consulted or
their unavailability has been recorded. Do not claim an MCP lookup occurred if
its tools are absent from the current Pi session. Record each lookup result or
unavailability in the progress log.

### Pi knowledge index lifecycle

Pi's `pi-knowledge` extension does not index a repository just because it is
installed. A source-backed knowledge base must be explicitly created with
`knowledge_add`; subsequent edits are indexed incrementally with
`knowledge_update`. `PI_KNOWLEDGE_WATCH=true` enables automatic updates only for
directory-backed knowledge bases, while `PI_KNOWLEDGE_AUTO_INJECT=true` adds
retrieved context before every model call. These are opt-in runtime settings,
not a substitute for creating the MDK index.

- The project knowledge base is named `mdk-sdl`, stored in piagent's local
  knowledge directory, outside the repository. Do not commit its database,
  vectors, or model cache.
- Before initial indexing, call `knowledge_status` and `knowledge_show`; if no
  `mdk-sdl` base exists, call `knowledge_plan` on the proposed source set, then
  `knowledge_add` after reviewing its scan counts and exclusions.
- Index only task-relevant, non-secret project sources. Include the project
  contract/specification, selected current `docs/` and tests, and
  implementation trees (`mdk_core/src/`, `mdk_3ds/src/`). Exclude `.git/`,
  `MDK/`, logs/progress artifacts, build outputs, dependencies/third-party
  trees, and credentials/configuration containing secrets. Prefer
  explicit `include_paths` and `exclude_paths`; do not index the whole machine,
  vault, or sibling projects into this project KB.
- Refresh a source-backed index after meaningful changes to its indexed files
  with `knowledge_update`. Use `knowledge_status` to verify completion and
  `knowledge_show` to confirm the KB is searchable and has nonzero sources and
  chunks. If indexing fails, times out, or returns no usable result, record
  that state; do not treat an empty search as proof that no prior work exists.
- Do not enable `PI_KNOWLEDGE_WATCH` or `PI_KNOWLEDGE_AUTO_INJECT` globally
  without measuring the indexing/retrieval cost and confirming the intended
  scope. Explicit `knowledge_add`/`knowledge_update` calls are the default
  lifecycle for this project.
- Pi-knowledge commands and tool schemas are version-dependent. Use the tools
  actually exposed by the installed extension; do not invent flags or claim a
  force-reindex command exists. For a full rebuild, consult `knowledge_doctor`
  and the installed extension's guidance before removing/recreating a KB.

---

## 1. What the ARM11 actually taxes

Floating-point arithmetic is supported in hardware. Costs depend on the
operation, dependencies, register pressure, and memory behavior:

1. **Transfers, conversions, and dependencies.** These are distinct operations,
   not a universal 20+ cycle penalty. ARM11 MPCore TRM §19.11, Table 19-16:

   | Operation | Manual mnemonic | Throughput interval | Latency |
   |---|---|---:|---:|
   | ARM → VFP single-register transfer | `FMSR` | 1 cycle | 4 cycles |
   | VFP → ARM single-register transfer | `FMRS` | 1 cycle | 2 cycles |
   | Integer ↔ float conversion | `FSITO` / `FTOSI` and variants | 1 cycle | 8 cycles |
   | Float comparison | `FCMP` and variants | 1 cycle | 4 cycles |
   | Copy comparison flags to ARM | `FMSTAT` | 1 cycle | 2 cycles |

   Throughput measures when another instruction can start; latency concerns
   result availability. Do not add table entries and call the sum a measured
   loop cost. Inspect generated instructions and profile the actual loop.
2. **Subnormal handling.** VFP11 can require support-code handling in
   full-compliance mode; FZ changes underflow/subnormal behavior, and DN
   selects default NaNs. These are deliberate numerical choices, not
   transparent optimizations. See R1.
3. **Register pressure.** There are 32 single-precision registers, overlapping
   16 double-precision registers. Doubles and long live ranges can increase
   spills; count generated loads/stores rather than source variables.
4. **Code footprint.** Excess inlining can increase instruction-cache pressure.
   This is an argument for measuring code size and locality, not a claim that
   templates themselves are slow. §10 retains the separate house-style
   restriction.

This contract does **not** prohibit floating-point math or mixing integer and
float values in the same function.

Full rule text, exemption grammar, standing exemptions, and the report schema:
`tools/runner/contracts/vfp_hotpath.md`. The corpus of known hot functions is
`tools/runner/contracts/hotpath_corpus.json`. Gates:
`python3 -m tools.runner.gates_vfp`. Trig/fixed-point audit:
`python3 tools/runner/audit_arm11_math.py`.

---

## 2. HOT PATH

A function or loop body is HOT PATH if it:

- runs per-frame at ≥ 1× frame count AND is in the top 15 of a captured
  profile, OR
- runs ≥ 256 times per frame regardless of rank, OR
- is annotated `/* @hotpath */`.

**THE CORPUS IS DERIVED FROM A PROFILE, NEVER FROM MEMORY.** "Top 15 of a
captured profile" is only meaningful against a CURRENT capture: code that was
cold when the list was written becomes hot when a caller changes. Regenerate the
corpus from the profile you are actually optimising against.

Init, level load, menu logic, texture decoding, parsing, and teardown are
normally COLD. Do not "clean up" them to satisfy hot-only math restrictions.
If work moves into a per-frame path, reassess it against the criteria above.

### The staleness clocks are waived while the corpus is empty

The corpus age limit (`CORPUS_MAX_AGE_DAYS = 45`) and the exemption-pin age
limit (`PIN_MAX_AGE_DAYS = 180`) both exist to **demand a re-measurement**.
MDK's port has not yet taken an OG-profile capture, so both clocks would be
permanently red — and a permanently red gate is worse than a stale corpus,
because it trains the reader to skip the gate, and §2's whole argument depends
on the reader believing the gate.

So both clocks are waived from the port's start by `PROJECT_FROZEN_AT` in
`tools/runner/gates_vfp.py`. This is not a bug and must not be "tidied" back.

**What is NOT waived:** every substantive rule still runs — R1–R11, T1/T2,
exemption shape, the `measured`/`Verified` pin grammar, register pressure.
Editing hot-path code still fails on its merits. Only the *age* checks are
silent. `PASS` after the freeze therefore means "clean under the freeze", not
"freshly measured", and the gate says so on its own output.

**To resume perf work**, set `VFP_FROZEN_AT=""` and take a fresh capture.

---

## 3. MUST rules (build-blocking)

### R1 — Verify FPSCR FZ + DN on every float thread

Flush-to-Zero (bit 24) and Default-NaN (bit 25) MUST be enabled for MDK's
floating-point threads before application float work. This initialization
requirement applies regardless of hot/cold classification.

Current upstream libctru's `initThreadVars()` sets both bits, and its main
startup calls that initializer. Verify the version and thread-entry path
actually linked by this project; do not assume all historical releases or
custom thread entry points have the same initialization. Main-thread state
alone is not evidence of a worker's state.

Keep MDK's explicit helpers/read-back as defensive enforcement. FZ/DN change
numerical semantics: do not toggle them within gameplay or assume they
preserve subnormal results or NaN payloads.

Shipped helpers (do not delete, do not `#ifdef` out, do not skip the
read-back on main):

| Thread | Helper | Call site |
|---|---|---|
| main | `mdk::vfpSetFzDnMain()` in `mdk_3ds/src/main_3ds.cpp` (helper in `mdk_3ds/src/platform/vfp_fpscr.h`) | start of `main`, before `gfxInitDefault`; failure `return 1` immediately, never `goto quit` |
| audio worker | `mdk::vfpThreadFzDn()` (helper in `mdk_3ds/src/platform/vfp_fpscr.h`) | first line of the audio thread — PENDING: no audio source exists yet; the row states the required pattern for when it lands |

Every helper and call site MUST keep a rationale comment: decay can reach
subnormals; FZ/DN are the chosen numerical mode; each thread's state must be
established; modern libctru already initializes it on supported entry paths.
Unexplained FPSCR asm is a MUST finding.

A new 3DS worker thread that touches floats MUST get the same helper at
entry. Copy the existing comment; do not invent a second protocol.

### R2 — No float→int conversion in a hot loop body

Do not introduce float→int casts, float→int `vcvt` sequences, `lroundf`, or
array-index-from-float inside a hot loop without an exemption. Hoist an
invariant conversion or keep a naturally integer domain integer. An ordinary
integer cast is not a violation; not every `vcvt` is a float→int conversion.

This is a conservative regression rule, not a fixed cycle estimate. Inspect the
generated code and preserve rounding, range, and gameplay semantics. Never
integerize a continuous quantity solely to satisfy a scan.

**MDK's hit set.** The BSP box sweep (`Bsp::SweepBox`), the script VM's
operand fetches, and the sprite decoder's coordinate work are the places where
a float→int conversion would be tempting. The BSP sweep's results are
**gameplay** — they decide where Kurt stands — so a rounding change is a
behaviour change, not a rounding nit.

### R3 — No float comparison driving control flow in a hot loop

A `vcmp` followed by `vmrs` makes ARM control flow depend on VFP comparison
flags; it is not a float→integer→float conversion round trip. This rule
restricts new occurrences in hot loops pending profiling and a fidelity review.
It is not a universal claim that every float comparison needs replacing.

Gameplay swept windows (Kurt's feet against a floor, the item pickups, the
damage volumes) are the hit set. Integerizing them can change the game.
Preserve their `@vfp-exempt R3` pins; do not "fix" them. Here, R3 concerns
loop control and decisions inside hot loops; T2 separately addresses loop
termination.

### R4 — No double precision in hot paths

Unexempted `double` arithmetic and promotions that force double operations
are forbidden in hot paths. Use `float` and `f`-suffixed literals; prefer
`(float)M_PI * 0.00017f` to `(float)(M_PI * 0.00017)`.
`std::sin(float)` has a float overload, so the function name alone is not
proof of double arithmetic. R6 independently restricts hot-path libm
transcendentals. Perf accumulators are `float` on purpose.

Gameplay trig that is **mechanics-gated DOUBLE** is a standing exemption — a
ULP shift there moves a gameplay boundary. Do not LUT it. Do not `float` it.

### R5 — Loop counters and indices MUST be integer

Unsigned induction where the value is a lattice id. Do not reintroduce
`(uint32_t)j` casts inside those loops.

### R6 — No libm transcendentals in hot paths

Presentation / camera / mesh / panel trig goes through `mdk::fastSin` /
`fastCos` / `fastAtan2` in `mdk_core/src/util/math_lut.h`. The table is **one
path on both targets**. Do not resurrect a `#if __3DS__` LUT / `#else` libm
split — that split made host harnesses prove the desktop arithmetic and say
nothing about the 3DS.

Do not route through `__builtin_floorf` for range reduction. VFPv2 has no
dedicated float-result floor instruction. The leaf `(int)` truncation and sign
fixup in `fastSin` is load-bearing. Do not "clean" it.

Call `mathLutInit()` from every new entry point (including host harnesses)
before any `fast*`. Uninitialized tables are zero; every trig call returns 0.

### R10 — Build flags follow the devkitPro baseline and are verified

Use the supported devkitARM toolchain and the devkitPro application template
as the baseline. Its current architecture flags are:

```makefile
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
```

These settings MUST reach the relevant compile and link commands. Equivalent
Makefile organization is allowed; checking a literal `ARCH` line alone is not
verification. Preserve the template's other applicable compilation and
packaging settings.

- Keep `-mtp=soft`: it selects runtime-helper access to the thread-local
  storage pointer (`__aeabi_read_tp`). This is separate from the floating-point
  ABI; do not remove it as a supposed float optimization.
- Explicit `-mfpu=vfp` is permitted; GCC defines it as VFPv2. Verify effective
  settings with the installed devkitARM compiler rather than assuming generic
  ARM compiler defaults.
- `-mtpcs-leaf-frame` is **not required by this contract**. It concerns Thumb
  Procedure Call Standard leaf frames, not enabling the VFP. If retained,
  document the actual debugging/stack-frame requirement.
- Keep `-fno-math-errno` where applied. It allows optimization of functions
  such as `sqrtf` without preserving `errno` reporting. It is not what enables
  hardware floating-point `/`. Code must not depend on math functions setting
  `errno` under this policy.
- Do not add `-ffast-math` or `-Ofast`, which enables it. Preserve the
  fidelity-sensitive arithmetic and the narrow per-object
  `-fsingle-precision-constant` scope in §10. Manual reciprocal hoists still
  need rounding/fidelity review.
- **MDK additionally requires `-fno-strict-aliasing`** in BOTH builds. The
  format parsers read binary data through `memcpy` into typed locals, and the
  3DS's ARM11 is unforgiving about aliasing assumptions that a desktop
  optimizer may take.

For build-setting changes, record the toolchain/library versions, inspect a
clean build's commands and representative disassembly, and run the affected
hardware checks. Updating this text does not change the Makefile or its gates;
reconcile them in the repository. Do not loosen a check merely to obtain green.

---

## 3b. TEMPERATURE-INDEPENDENT rules (apply in COLD paths too)

Unlike the hot-only numeric restrictions, T1/T2 also apply in cold code,
subject to the bounded-normalization exemptions below. They address needless
iterative work and termination hazards. R1, R10, and the other explicitly
wider-scope requirements remain in force.

**They exist because widening §3 to all floats was considered and REJECTED.**
There are thousands of float declarations across the two trees against a
handful of `@vfp-exempt` pins, so blanket scope is roughly an order of
magnitude of annotation burden whose overwhelming majority would be
rubber-stamped — and a rule exempted thousands of times trains reflexive
stamping, which is worse than no rule because it looks like scrutiny. The
defect that prompted the proposal would ALSO NOT HAVE BEEN CAUGHT by it.

### T1 — Solve, don't search

Do not iterate toward a value that has a closed form. If the condition is
linear (or otherwise directly invertible) in the unknown, invert it.

It is temperature-independent because it is not a cycle argument: a search where
a solution exists is harder to read, has an approximate answer, and hides its
termination condition in a step size. **Fixed point would not have fixed it** —
a fixed-point descending loop is equally wrong.

### T2 — No float comparison in a LOOP CONDITION, at any temperature

`while (x > limit) x -= step;` is a termination hazard before it is a
performance one: floating-point accumulation decides the iteration count, so
the loop can run one iteration more or fewer than intended, and with a small
enough step or an unlucky value it may not terminate at all. Use an integer
iteration count, or solve it (T1).

This is NARROWER than R3 on purpose. R3 covers float comparisons driving
control flow generally and stays hot-only, because a swept-window `if` is a
legitimate gameplay predicate that must not be integerised. T2 is only about
the CONDITION OF A LOOP.

### The standing exemption for BOUNDED NORMALISATION — pin it, do not fix it

A wrap like this HAS a closed form (`fmod`, or `x - k*floor(x/k + 0.5)`), so it
reads as a T1 violation, and it is a float loop condition, so it reads as T2.
Both readings can be wrong in practice:

- the input is already near range, so it runs one or two iterations — there is
  no search, and no termination hazard in practice;
- ported gameplay math is **gated**: a closed form is not bit-identical to
  repeated subtraction, and a ULP there moves gameplay;
- the texture/asset DSL **defines asset output** — the same change moves
  texture bytes.

So: `@vfp-exempt T1` / `@vfp-exempt T2` and move on. **The rule is for code
being WRITTEN, not a licence to rewrite ported math that already works.**

---

## 4. SHOULD rules

- **R7** — Division and sqrt: VFPv2 has hardware `vdiv`/`vsqrt`. Prefer
  reciprocal-once outside the loop over per-element divides. Do not table them.
- **R8** — Fixed-point domains must not implicitly promote back to float
  mid-loop.
- **R9** — Stay inside the 32 S-register file. Doubles and live ranges that
  force spills are the failure mode.
- **R11 — INTEGER division or modulo by a RUNTIME value in a hot loop.**
  **This ARM11 target has no integer divide instruction.** Runtime integer
  division/remainder generally lowers to software helpers such as
  `__aeabi_idiv` / `__aeabi_idivmod`. A **compile-time-constant** divisor is
  not automatically a finding: compilers can use multiplication, shifts, masks.
  - `((x % n) + n) % n` can require **two** remainder operations/helper calls;
    confirm the emitted code. For positive `n`, where the value is proven to be
    within `-n <= v < 2*n` and the arithmetic cannot overflow,
    `if (v < 0) v += n; else if (v >= n) v -= n;` gives the exact wrapped
    integer result. Prove the bound and representation safety at each site.
  - **MDK's hot sites:** the script VM's operand decoding, the BSP node
    traversal, the palette's `index % frames` for animated textures, and the
    debris pool's wraparound. The screen is
    `python3 tools/runner/audit_r11_idiv.py`. It is a SCREEN, NOT A PROOF —
    "is this integer" and "is this hot" are both inferred, so a hit is a
    candidate to confirm against a profile and a clean run means "nothing
    obvious", never "nothing present".

---

## 5. Exemptions

Inline only, this grammar, no paraphrases:

```
/* @vfp-exempt R<id>[,R<id>...] — <reason>. measured <cost-or-n/a>. Verified <YYYY-MM-DD>. */
```

An exemption records a reviewed reason to preserve a site, including changes
to pixels, hit tests, rounding, asset output, or a measured tradeoff. It is
not a TODO. Do not strip pins to "clean up" a file. Do not add hot-only R-rule
pins to cold code; the existing T1/T2 exemptions can apply there. Preserve the
established `@vfp-exempt T1` / `@vfp-exempt T2` forms and check parser
support before changing annotation syntax.

Do not rewrite an exempted gameplay predicate without a new measured
OG-profile capture that says the rewrite is a win *and* a fidelity verdict
that says the hit set is unchanged.

Standing exemptions (corpus, not source comments) are in
`tools/runner/contracts/vfp_hotpath.md` §4: LUT range reduction, LUT
construction, mechanics-gated DOUBLE, procedural texture DSL.

---

## 6. What this pass already did — do not reopen

*(empty — the port has not yet closed its first performance pass.)*

**Hardware support and macro blind spots:** VFPv2 supports basic double
arithmetic in hardware. With the appropriate target/ABI settings, operations
can use `vmul.f64`/`vdiv.f64`/`vcvt.f64.f32` without software emulation.
Register pressure and operation-specific timings still matter.

Do not declare the current binary clear from a text scan.

---

## 7. Explicit non-rules

Do **not** report:

- An integer loop counter driving float arithmetic in the body.
- Mixed int and float in the same *function* when the hot loop stays in one
  domain.
- Ordinary float arithmetic in COLD PATH as a hot-path performance finding.
  R1's initialization requirement and §3b's rules still apply.
- Float comparisons outside a loop as R3/T2 findings.
- Hot-only math findings in code that meets none of §2's three criteria.

Do **not**:

- Introduce `#ifdef` renderer forks. Backend split is by file
  (`renderer_c3d.cpp` vs `renderer_vk.cpp`), not ifdef.
- Touch `mdk_core/src/util/math_lut.h` as part of a "quick perf pass".
- Measure New-clocked and call it OG.
- Treat a green `.3dsx` as a perf pass. OG profile, looked-at frame.

---

## 8. Scope

Include: `mdk_core/src/**`, `mdk_3ds/src/**`, `mdk_3ds/Makefile`.
Exclude: `mdk_linux/**`, `mdk_core/third_party/**`, `mdk_core/tools/**`,
`mdk_3ds/tools/**`.

---

## 9. CIA home-menu identity (build-blocking)

Every new CIA build MUST ship a publisher that is **not** the engine's internal
source name. The three SMDH strings are authored in the `mdk_3ds/Makefile`
identity block:

| Field | Makefile var | Value |
|---|---|---|
| short | `APP_TITLE` | `Murder Death Kill` (the game's full name; the icon still says MDK) |
| long (shown on hover) | `APP_DESCRIPTION` | `On a good day, only 2.5 million people will die.` (the game's line, set by the owner 2026-11-30) |
| publisher | `APP_AUTHOR` | `killprocess` (the owner's online handle, confirmed by the owner 2026-11-30) |

This is enforced, not assumed. `tools/runner/gates_smdh.py` reads each field
from the Makefile and re-reads the SMDH out of the BUILT `.cia` and fails if
any populated language slot disagrees. So a CIA whose publisher disagrees
cannot pass a production build. Changing `APP_UNIQUE_ID` is a separate, larger
decision (it forks the install into a second title) and is out of scope here.

---

## 10. C++ implementation constraints — "C with classes"

Scope is §8. This is the **language** half of `docs/DOCTRINE.md`. The
**numeric** half is §§3–4 and is deliberately not restated here — two copies of
R2/R4/R6/R11 is two copies to drift.

Do not introduce:

- **Virtual functions, virtual destructors, or inheritance that depends on
  virtual dispatch.** The reason is architecture, not the cycle argument §§1–4
  make: the renderer seam is chosen at **build time** by which tree is
  compiled (`renderer_c3d.cpp` vs `renderer_vk.cpp`), so a vtable would put a
  runtime decision where the build already made it.
- **RTTI** — `dynamic_cast`, `typeid`.
- **Exceptions.** Not "exceptions for control flow": exceptions at all. Both
  build systems compile `-fno-exceptions -fno-rtti`, so they do not compile.
  Setup errors use return codes / status structs, as `vfpSetFzDn()` does.
- **Project-defined templates.** Concrete types and ordinary functions. This is
  **house style, not an ARM11 performance rule** — say it that way, because the
  opposite claim is false: templates are instantiated at compile time and can
  produce code as efficient as ordinary concrete functions. The relevant ARM11
  argument here is §1 item 4, code footprint in a 16 KB L1I with L2 off, and
  that argues for restraint, not for a ban. The real reasons are readability and
  one-implementation-per-behaviour. Do not defend this rule by claiming
  templates are slow.
- **`std::function` and `std::bind`.** The project record has 0 in the tree.
  Keep free functions over `GameEngine&` and the flat C-API header
  (`render/render.h`). The ban remains MDK policy; do not defend it as a
  universal hardware fact.
- **`assert()`.** Use `static_assert` for compile-time invariants and explicit
  return codes for runtime ones. `assert` disappears under `NDEBUG` and turns
  a data bug into a silent wrong answer.

In HOT PATH (§2) also:

- **No per-frame container growth where the size is known.** Preallocate and
  reuse. Where a container genuinely grows during play, that is shipped design
  and the rule is about its CONSEQUENCE, not the growth. Do not "optimise" the
  spawn vectors into fixed arrays without checking that invariant first.

On the 3DS worker threads, **respect the stack you were given**: the audio
worker runs on a small stack. No recursion in those threads, and no large local
arrays or local containers — an overflow there is silent memory corruption in
the audio path, not a clean fault. Size locals against those numbers before
adding them.

Ordinary classes, structs, constructors, destructors, RAII, namespaces,
non-virtual member functions and local lambdas remain permitted. Use them to
make ownership and behaviour clear.

**Do not "tidy" `-fsingle-precision-constant` into `COMMONFLAGS`.** It is set
per-object, if at all, and widening it retypes every unsuffixed float literal
in the tree, which silently changes the **mechanics-gated DOUBLE** math R4
protects.

**Enforcement.** `python3 tools/runner/audit_c_with_classes.py` gates the
zero-tolerance constructs of this section: `virtual`, `override`,
`dynamic_cast`, `typeid`, `throw`/`try`/`catch`, `template`,
`std::function`/`std::bind`, `assert`, and the `<typeinfo>`/`<exception>`/
`<functional>`/`<cassert>` includes. The tree is at 0 of each, so the gate is
green with no baseline file — a hit is new code, and the fix is to not write
it, not to bless it. It strips comments and string literals before matching,
because this tree documents its own rules in prose ("no virtual, no vtable")
and a naive grep flags that prose as code.

What the gate still cannot see: the per-frame heap-growth rule and the worker
stack rule. Those stay review-only.

---

## 11. 3DS platform requirements

These rules cover the platform concerns needed alongside the math contract.
They apply to the 3DS backend and its shared interfaces; they do not require
Citro2D, RomFS, new workers, or a new rendering architecture where the project
does not use them. Correctness requirements apply in cold paths too.

**Enforcement status:** review and hardware validation. The existing math and
language scripts are not claimed to check P1–P6. For changes to these paths,
demonstrate compliance or record the unresolved requirement. Do not mark a
hardware check passed because compilation or a text scan succeeded.

### P1 — Application lifecycle, sleep, and resume

- The application MUST service `aptMainLoop()` regularly through its existing
  main-loop integration and exit when it returns false. Do not replace it with
  an unconditional loop or block it indefinitely on a worker.
- Use `aptHook` when application-specific suspend/resume or sleep/wake work is
  needed. Keep hook storage valid until unregistered.
- MDK MUST not advance gameplay by the wall-clock interval spent suspended.
  Rebase the frame timer on resume under the existing pause policy. Avoid
  stale queued input and verify that audio resumes without duplicate workers.
- Initialization failures and normal shutdown MUST release only resources
  successfully acquired, in dependency order. Stop producers and settle
  outstanding work before destroying their resources. Keep R1's immediate
  startup failure path; do not jump into uninitialized cleanup.

### P2 — Citro3D/Citro2D frame and state ownership

- Initialize the graphics libraries used by the selected backend before
  creating or using their resources; check fallible calls.
- Give rendering state a documented owner. Workers may prepare data, but MUST
  not concurrently mutate the shared Citro3D state without a verified
  serialization design.
- **Draw only after a successful `C3D_FrameBegin`, and pair each successful
  begin with one `C3D_FrameEnd`.** A failed/nonblocking begin does not
  authorize drawing. Select the intended target before issuing its commands.
- **All GPU state must be set explicitly every frame.** Uninitialised PICA200
  registers produce *invisible geometry* — no crash, no error, no output. The
  `C3D_AttrInfo`, `C3D_TexEnv`, depth test/write, `C3D_CullFace` and
  `C3D_DepthMap` calls are part of the frame contract, not optional tuning.
- **All uniform registers must be written every frame.** An unwritten uniform
  holds the previous frame's value or garbage.
- Preserve both-eye targets, projection, and slider behavior. Update gameplay
  once per simulation step and render the appropriate eye views; do not advance
  gameplay once per eye.

### P3 — GPU completion, cache visibility, and frame pacing

- Keep vertex/index buffers, textures, and other submitted resources valid
  until the GPU is finished with them. Do not overwrite, resize, or free an
  in-flight resource. Put the completion boundary **before** CPU reuse.
- Distinguish three obligations: CPU-thread ownership, CPU/GPU cache
  visibility, and GPU completion. A lock or cache flush alone is not a GPU
  completion fence.
- Current Citro3D waits for its previous queue in `C3D_FrameBegin()` and, with
  `C3D_FRAME_SYNCDRAW`, also performs frame synchronization. Its default
  `C3D_FrameEnd(0)` path flushes linear memory before queue execution. Preserve
  that behavior unless an alternative is measured and verified.
- Do not add redundant VBlank waits, manual swaps, per-draw waits, or cache
  flushes around an already managed frame path without identifying the need.
  Measure CPU preparation, GPU work, and waiting separately.

### P4 — Worker synchronization and shutdown

- Document ownership and lifetime for data shared by simulation, rendering,
  audio, and I/O. Use supported locks/events/atomics and an explicit handoff.
  `volatile` alone is not synchronization.
- On shutdown, signal workers, unblock their waits, and confirm completion
  before freeing shared data. For owned, joinable libctru threads, join before
  freeing the thread object.
- Apply R1 to new floating-point worker entry paths and respect §10's actual
  stack budgets. Do not increase thread count, priority, affinity, or stack
  allocation as an unmeasured performance fix.

### P5 — RomFS, SD access, and streaming

- If using RomFS, ensure it is packaged for each shipped format, mount it
  successfully with `romfsInit()` before access, and release it after its
  users finish. RomFS is read-only.
- Use explicit paths such as `romfs:/...` and `sdmc:/3ds/mdk/...` conventions.
  Do not assume a working directory or silently move user files.
- Check open/read/write/close results as applicable. Distinguish a complete
  asset from a short read. Missing assets, failed mounts, and unavailable/full
  storage need a defined recovery or error path, not an unbounded retry in the
  frame loop.
- Preload small reusable assets where appropriate. For larger data, use
  measured buffering/streaming with a bounded memory budget. Keep unpredictable
  blocking reads, asset decoding, directory scans, and verbose logging out of
  frame-critical work.
- **MDK's case-insensitive path resolution applies on the 3DS too.** The game
  asks for `MISC/MDKFONT.FTI`; the GOG tree ships `MISC/mdkfont.fti`. The
  resolver must work against a RomFS tree, not only a case-sensitive
  filesystem.
- Loading and streaming changes MUST preserve asset bytes and the current
  audio/gameplay behavior.

### P6 — Evidence for changes to platform paths

Select checks relevant to the changed behavior and record results explicitly:

| Area changed | Required evidence |
|---|---|
| Build or math | Clean build commands, tool/library versions, relevant disassembly, affected fidelity checks, and a comparable hardware capture |
| Rendering or synchronization | Busy-scene pacing, both-eye/slider behavior, buffer reuse under load, and successful resource teardown |
| Lifecycle or workers | HOME return, lid sleep/wake, repeated pause/resume, clean exit, and no stuck waits or duplicate workers |
| Filesystem or streaming | Packaged assets in each shipped format, missing/read-error handling, relevant save failures, and streaming behavior under load |
| Emulator run | The dedicated display the emulator ran on (`:99`), the exact command, the capture, and the scene it showed |

Record hardware, scene/workload, clock/cache settings, build revision, and
stereoscopic mode. Separate actual original-3DS testing from New 3DS
OG-profile testing. If actual original hardware is unavailable, state that
gap; do not claim it passed. A documentation-only revision is not a new
performance pass.

### P7 — Emulator runs never touch the operator's display

- **Every emulator run (mandarine, and any other GUI harness that opens a
  window) MUST run on the dedicated headless X display `:99`, never on the
  operator's desktop (screen 1).** The operator works on screen 1; a window
  popping up there interrupts them and is a contract violation, not a
  nuisance.
- Set `DISPLAY=:99` **explicitly on every emulator invocation**. Never rely
  on an ambient `DISPLAY` from the shell environment — the loop's agents
  inherit whatever the session had, which is usually the operator's display.
- The dedicated server is `Xvfb :99 -screen 0 1280x1024x24` (background it;
  it is shared, so do not kill a server another run is using). Start it if it
  is not already listening; do not assume it exists.
- Capture output to files under `/tmp/kilo` and read the files. Do not open
  a viewer window on the operator's display to look at a capture.
- The same rule applies to any test that takes over the screen, including a
  windowed Linux/Vulkan run: use the dedicated display, or the headless path
  the Linux target provides.
- Record the display used in the evidence for the run. An emulator capture
  with no display recorded does not count as evidence.

### P8 — Mandarine is the dev-loop target until hardware is in hand

Waiting for a console is not a reason to ship unverified 3DS code. Until an
original 3DS is physically in hand, **every 3DS build is validated in the
emulator**. A batch that changes `mdk_3ds/**` and carries no emulator evidence
is an incomplete batch, exactly as a batch with no golden would be.

- **Version pin (hard).** Always take the binary from `$MANDARINE`, default
  `/mnt/nas/Development/mandarine.AppImage`, which is a symlink into a versioned
  extract so a version change is one `ln -sfn` and zero harness edits.
  Known good: **r1.2.1 (`20250128-418c25c`, md5 `0d2adab6ad078c78e6d03e72086f2eb6`)**.
  **r1.3.0 (`20260415-3f023d0`, md5 `77e2e887f3af1b62fa52cfcfe65709f2`) segfaults
  deterministically during level load and cannot boot the game — never point the
  symlink at it.** Verify the md5 before believing a run. An emulator is a
  measuring instrument: upgrading it mid-experiment changes the instrument.
  (Obsidian `50-tooling/mandarine-emulator-location-and-version-pinning.md`.)
- **Run it through `mdk_3ds/tools/emurun.sh`, never an ad-hoc AppImage call.**
  That script exists because every one of its failure modes is silent: a stale
  `boot.log` reads as a fresh measurement, `pkill -f mandarine` misses the
  `AppRun.wrapped` child, a failed launch reports the previous run's numbers.
  It asserts log freshness, reaps the whole process tree, isolates
  `XDG_DATA_HOME` per lane, and refuses to report on a stale log (exit 3) or a
  dead emulator host (exit 4).
- **Emulator-green is not hardware-pass.** Mandarine masks at least three real
  bug classes: a bigger emulated heap hides FCRAM/VRAM exhaustion,
  `GPU_CLAMP_TO_EDGE` renders leniently and hides edge-stretch/smear, and a soft
  relaunch does not clear FCRAM, so accumulated heap wear masquerades as a code
  regression. Power-cycle between hardware runs, and keep P6 hardware evidence
  separate from emulator evidence.
  (Obsidian `30-architecture/patterns/3ds-emulator-masks-real-hardware-bugs.md`.)

### P9 — Knowledge-base lookup means the live MCP servers, not just the disk copy

The vault is served over MCP (`obsidian.lab.home`, `cognee.lab.home`; CA
`/etc/ssl/certs/caddy-lab-root-ca.pem`). Reading `/mnt/nas/Vaults/port-docs`
finds the same notes but **loses Cognee's graph search entirely**, so a disk-only
lookup is a degraded lookup, not an equivalent one.

If `obsidian_*` / `cognee_*` tools are missing from the session's tool list, that
is a **session configuration fault to report**, not a license to pretend the
lookup happened. A common cause, diagnosed 2026-11-17: the servers fail with
`EAI_AGAIN` while `dig @192.168.4.235 obsidian.lab.home` resolves, meaning the
workstation's stub resolver is not routing `.lab.home` to the lab DNS. That is a
host DNS-routing fault for the owner (root) to fix, not a server outage. Say which path was actually used. The MDK-specific runbook is
`10-projects/mdk-sdl/ralph-pi-mandarine-setup.md`.

### P10 — The hardware loop is `hw_cycle.sh`, and this is the whole of it

**The harness is not on `main`.** `hw_cycle.sh`, its self-test,
`platform/harness_3ds.{h,cpp}` and the Makefile's harness flags (`AUTOQUIT`,
`PROFILE`, `CAPTURE`, `LEVEL`, `WALK`, `HDROMFS`, ...) live on branches
`harness/3ds-profiling` and `fix/3ds-hd-only`. A hardware run is made on a
throwaway branch that brings them back (merge or cherry-pick); everything below
describes that branch.

**THIS SECTION IS THE SOURCE OF TRUTH FOR RUNNING MDK ON THE CONSOLE.** It was
established the hard way on 2026-11-17 against `old3ds-lan167`; every claim here
was verified on that device, not inferred. Do not re-derive it from
`3dslink`'s console output, and do not conclude a push failed from anything
that script prints.

```bash
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
make -C mdk_3ds -j"$(nproc)" AUTOQUIT=90            # ~2-4 min; AUTOQUIT is NOT optional here
python3 /mnt/nas/Development/netload_stub/tools/atmctl.py --ip 192.168.4.167 discover   # wake HTTP (trap 8)
curl -s --max-time 30 http://192.168.4.167:8080/luma/atm/status.txt | wc -c   # a BODY (>100 B), not just 200
mdk_3ds/tools/hw_cycle.sh --once --ip 192.168.4.167 # push, run, pull the guest log
```

`hw_cycle.sh` is the runbook: it wakes the console's HTTP before every read
(trap 8), snapshots the device log, pushes `mdk_3ds/mdk.3dsx` with `3dslink`,
verifies the push in `transfers.log`, then polls
`http://<ip>:8080/3ds/mdk/mdk.log` for a NEW `--- session end ---` (trap 6) and
fails `STALE` if the run wrote nothing. Exit 2 is a usage error or a missing
address; exit 1 is a failed push, a timeout, or a stale log. **A timeout is the
console, not the build: follow trap 8 before anything else.** `--out <file>`
keeps the pulled log (default `/tmp/mdk-hw-cycle.log`). The address also comes
from `$MDK_3DS_IP`.

| mode | build first (`make clean` on any flag change) | adds |
|---|---|---|
| `--once` | `make -C mdk_3ds AUTOQUIT=90` | push verified, boot, autoquit, new session end |
| `--capture` | `... AUTOQUIT=90 CAPTURE=600` | one left-eye readback at that frame, written to `sdmc:/3ds/mdk/hwcap.bmp.log`, pulled to `<out>.bmp`, checked against its BMP header (`hw.pixels-rgba8`) |
| `--profile` | `... AUTOQUIT=90 PROFILE=1` | a `profile:` frame-period summary plus the CFGU model; refused unless the console is the Old-3DS family (`hw.profile-og`) |

`--sleep` is unwired and exits 3. **There is no `--install`, and there must not
be one:** the netload loop is `.3dsx`-only, and CIA testing is a separate final
step by owner decision (`docs/OWNER_BLOCKS.md`, `hw.cia-boot`). Ledger rows
close only through `tools/runner/ledger_close.py`, which runs the row's
acceptance on the console (set `MDK_3DS_IP` and build the matching payload
first). `hw.harness-cycle`, `hw.pixels-rgba8` and `hw.profile-og` were closed
that way on 2026-11-17.

**THE PAYLOAD MUST BE A HARNESS BUILD, AND THAT IS CHECKED, NOT ASSUMED.** The
run only ends because `-DMDK_AUTOQUIT` links `harness_3ds.cpp`'s real answers:
a deadline that quits through the ordinary teardown and an `atexit` chain-load
back to `netload_stub`. Without the macro those same functions are no-ops, so
`harnessAutoquitDue()` is a constant false: the game plays forever, no new
`--- session end ---` can ever appear, and the only reachable verdict is a
timeout on a console still sitting in the game. Measured 2026-11-17: the
payload pushed on the previous cycles had been built with plain
`make -C mdk_3ds`, and the binary contains main's `harness autoquit
(MDK_AUTOQUIT)` **literal** (it is a string in `main_3ds.cpp` in every build,
so it proves nothing) but not `/3ds/netload_stub.3dsx` (which only exists under
the macro). `hw_cycle.sh` therefore greps the `.3dsx` itself for the chainload
path (`grep -a`, not a `strings | grep` pipe -- with `pipefail`, `grep -q`
closing the pipe makes `strings` die of SIGPIPE and the check refuses a good
payload) and exits 1 naming the rebuild command. Harness builds also log
`main: harness build, autoquit=Ns chainload=netload_stub` at boot, so every
pull states which payload ran.

**One cycle is ~5.5-7 min** for the 119 MB `.3dsx` (measured 330-400 s over
eight cycles on 2026-11-17, push 225-280 s of it): network wait, ~20 s of
transfer, ~70 s of SD write, the 90 s run, then the pull. The console's own record of
it is `/3ds/netload_stub/transfers.log`, served over HTTP, one line per push:

```
file=mdk.3dsx status=ok bytes_out=119371360 bytes_in=59419024 ms=210848 kbps=552 ...
```

**Device facts** (`old3ds-lan167`, CFGU model 0 = Old 3DS; firmware
`3a062b049228` since 2026-11-17, the coex build from `../netload_stub`):

| Thing | Value |
|---|---|
| Console IP | `192.168.4.167` |
| `3dslink` / netload_stub push port | **17491** (3dslink's default) |
| ATM deploy/staging port | **17492** |
| ATM HTTP | **8080** (`/`, `/luma/atm/{status.txt,artifacts.txt,atm.log}`, and **any `/3ds/**.log`, `/3ds/**.txt`**, `/luma/dumps/**`) |
| Game log | `sdmc:/3ds/mdk/mdk.log`, fallback `sdmc:/mdk.log` |
| Crash dumps | `/luma/dumps/arm11/crash_dump_*.dmp` (`atmctl artifacts`) |
| Telemetry (netlog UDP) | `192.168.4.220:8081` — **this workstation is .220**; command acks (`cmdack`) arrive here too |
| HTTP throughput | **~28 KB/s, up to ~40 s to the first byte, `Range` ignored.** Budget a read at size / 25 KB/s + 40 s and use `curl --fail`; `hw_cycle.sh` reads with `MDK_HW_HTTP_TIMEOUT` (180 s) |
| ATM log | `/luma/atm/atm.log` (64 KiB cap). Since `3a062b049228` it records every command and its answer (`ev=cmd`, `ev=cmdack`) |
| `atmctl.py` | `/mnt/nas/Development/netload_stub/tools/atmctl.py`, `--tcp-port 17492` |

**The traps, each of which cost real time:**

1. **`3dslink`'s progress line lies when stdout is not a terminal.** Piped
   through `grep`, it printed a stale `49.78%` and the process then exited,
   which reads exactly like a truncated upload. The transfer had in fact
   completed. Never judge a push by that line: judge it by
   `transfers.log status=ok` and `bytes_out` **equal to the local file size**.
2. **`bytes_in` is not a truncation.** It is the *compressed* byte count; the
   RomFS is mostly padding, so a 119,371,360-byte `.3dsx` arrives as
   ~59.4 MB. `bytes_out` is the authority.
3. **Ports are not interchangeable.** 17491 is the netload_stub receiver that
   `3dslink` talks to; 17492 is ATM's own stage/deploy listener. **ATM's
   journal does not record `3dslink` pushes at all** — an empty ATM journal
   after a "failed" deploy means the wrong log was read, not a lost transfer.
   `atmctl.py` still defaults to a stale port; always pass `--tcp-port 17492`.
4. **A prologue-only probe logs `recv_stalled`, by design.** Sending just the
   name+length header and closing is how to ask the capacity gate a question
   without transferring; the resulting stall entry is expected.
5. **Capacity gate:** staging refuses when free SD space is under
   `32 MiB` (dump reserve) `+ 2 MiB` margin `+ payload`. A 119,371,360-byte
   payload is accepted on this card (`word1 == 0`), so free space is ≥ ~153 MB
   and **transport capacity is not the limiting factor**.
6. **Freshness is a NEW `--- session end ---` marker counted against the DEVICE
   log as it stood before the push — never md5 equality, never the exit code,
   and never the local output file.** `mdk.log` is append-only within and across
   sessions (`--- mdk 3ds session ---` per boot), and every line is `fflush`ed,
   so it survives a crash. The one exception is at boot: a log over 128 KiB is
   rotated to `mdk.prev.log` (and the previous one to `mdk.prev2.log`), because
   HTTP could no longer serve it (725 KB took 26-52 s). `hw_cycle.sh` accepts a
   rotation ONLY when the new log starts with the session header followed by
   `log: rotated the previous <snapshot size>-byte log to mdk.prev.log`. A pull
   that merely differs from the snapshot keeps the old baseline. Both halves of that cut the same way, and `hw_cycle.sh`
   got each wrong once, measured with a fake console (see the self-test in
   trap 11): md5 equality stops before the game writes its first line, so two
   pulls match and a partial log reads as settled; and a baseline counted from
   a **local** file that does not exist yet is 0, so a card that has run the
   game before gives `cycle 0s, FRESH` on somebody else's marker. The baseline
   is a snapshot of `$LOG_URL` taken after the preflight probe and before the
   push; if it cannot be read, **do not push** — a run whose completion cannot
   be told from an older one is not evidence.
7. **`3dslink -s` is not needed and not used.** The guest log over HTTP is the
   output channel. Do not build a second one.
8. **A console whose HTTP will not answer is YOUR job to fix, from this
   workstation. Never ask the operator to power-cycle or "check the console".**
   The operator is not part of the loop; the console is a network device.

   **FIRST: a DIRECTED discovery, not a reboot.** The common state is :8080
   ACCEPTING a TCP connection and then sending 0 bytes or dropping it, often
   after one or two requests had worked, with ping green and `:17491` open.
   Earlier revisions of this trap called that a "sysmodule wedge" and
   prescribed reboots. **Reboots do not cure it.** Measured 2026-11-17: two
   `cmd reboot` sends took effect (`boot_count` 655 -> 657) and HTTP stayed
   silent, while ONE directed discovery restored a full `status.txt` at once:

   ```bash
   python3 /mnt/nas/Development/netload_stub/tools/atmctl.py --ip 192.168.4.167 discover
   curl -s --max-time 30 http://192.168.4.167:8080/luma/atm/status.txt | wc -c   # >100 = back
   ```

   It recurs (`status.txt` showed `http_drop=28` of 35 requests before any
   client load), so `hw_cycle.sh` sends one before EVERY HTTP read. The cause is
   an open firmware defect: the build that showed it already had the
   documented `socPoll` fix, and ATM's loop kept its heartbeat. See vault
   `30-architecture/patterns/atm-http-drops-wake-with-directed-discover.md`.
   **An HTTP 200 is not health: check that a body arrived.** A curl that times
   out mid-body leaves a short file that reads as a complete one.

   **SECOND, only if a discover does not restore it: a reboot over UDP.**
   `atmctl.py reboot` performs an HTTP `status` pre-check, so use the
   fire-and-forget command channel (UDP `:8082`, which ATM keeps open in every
   state), then poll with discovers:

   ```bash
   python3 /mnt/nas/Development/netload_stub/tools/atmctl.py --ip 192.168.4.167 cmd reboot
   ```

   Confirm the reboot with `status.txt`: a changed `session` id and `boot_count`
   + 1. Recovery is ~1-2 minutes. If two `cmd reboot` sends plus five minutes of
   polling (with discovers) do not restore `:8080`, say so in the log and move to
   a non-hardware increment; do not escalate to the user. **Check :8080 (with a
   discover) before blaming the push, the build, or the harness**, and do not
   rebuild first.

   **The one state the network cannot reach is a HARD HANG, and it is identifiable
   without a console.** Observed 2026-11-17 on `old3ds-lan167` after a harness
   run: the operator reported **garbled text frozen on the screen and total
   unresponsiveness**, and the network matched it — ping fails, the neighbour
   entry goes `FAILED`, broadcast discovery finds nothing, `:8080`/`:17491`/`:17492`
   are closed, and even UDP `:8082 cmd reboot` is never consumed (a fire-and-forget
   send "succeeds" and nothing happens). A crash that leaves the unit drawing
   garbage has stopped running the code that would answer any of those ports, so
   neither a discover nor `cmd reboot` can be the fix. Record the observation,
   keep the increment's non-hardware work moving, and treat the console as off
   the network until it is physically restarted — that is a hardware fact to
   report, not a recovery step to delegate.

9. **A clean exit can still wedge HTTP, and that is not a failed run.** Verified
   2026-11-17: a 326-frame level-7 run logged `exiting after 326 frames … harness
   autoquit` and `--- session end ---`, left no crash dump, and the console's
   HTTP died immediately afterwards. `hw_cycle.sh` therefore treats a **new
   `--- session end ---` marker** as the completion signal, not a settled md5 —
   md5 equality stops the poll before the game has written anything (two pulls
   match while the log is unchanged), which is the same false-negative in
   reverse. Failed pulls during the poll are the wedge, not the build: the
   harness keeps polling through them (with a discover before each). After a run
   like this, recover with trap 8 (discover first) and keep the evidence, which
   is complete on SD.

10. **The troubleshooting ladder — run it in this order, every time.** Each rung
    below cost real wall clock on 2026-11-17; do not re-derive them.

    | Symptom | Meaning | Action |
    |---|---|---|
    | `TIMEOUT` with **no new session end**, HTTP answers | run too long for the budget | raise `MDK_HW_WAIT`; inspect the partial log |
    | `TIMEOUT` with **consecutive failed pulls** | HTTP not answering | trap 8: directed `discover`, then retry; `cmd reboot` only if that fails |
    | `ping` green, `:8080` accepts but no body, `:17491` OPEN | HTTP drop (not a wedge) | trap 8: directed `discover` |
    | a pull or snapshot "succeeds" but is short | read cut off by the ~28 KB/s server | raise `MDK_HW_HTTP_TIMEOUT`; the log should be under 128 KiB after a boot's rotation |
    | **`ping`/ARP dead** on the console IP | console is off or has not reached network init | poll ARP for up to 5 min, then `atmctl.py discover --broadcast` in case DHCP moved it; if still absent it needs physical power and the increment moves to non-hardware work |
    | push returned fast but log has no new session | push went nowhere | verify in `transfers.log` (below) before touching the build |

    **Preflight before every push.** `hw_cycle.sh` wakes HTTP and probes
    `/luma/atm/status.txt` (20 s) before pushing, recovering per trap 8 if it
    is silent. A push into a dead or
    missing listener silently succeeds from `3dslink`'s point of view.

    **Verify the push by the device's own ledger, never by `3dslink`.** One line
    per push in `http://<ip>:8080/3ds/netload_stub/transfers.log`:

    ```
    file=mdk.3dsx status=ok bytes_out=119371492 bytes_in=59412536 ms=215242 ...
    ```

    `bytes_out` must equal `ls -l mdk_3ds/mdk.3dsx`; `bytes_in` is compressed
    and is expected to be about half. `3dslink`'s exit code is 0 even for a
    stalled transfer, and its progress line is stale when stdout is a pipe.

    **Budget from the end of the push, not from the start of the cycle.** A
    119,371,492-byte `.3dsx` has taken **158 s, 215 s, 350 s and 647 s** on this
    card (`net_wait_ms` alone reached 118,848 ms). The 90 s `AUTOQUIT` run also
    needs ~90 s plus SD write and boot. A 300 s budget measured from before the
    push therefore expires mid-run and looks like a bad build; the default is
    now `MDK_HW_WAIT=600` **after** the push, and the harness prints
    `push returned after Ns`.

    **Keep the evidence even on timeout.** The log is append-only on SD, so a
    timed-out cycle is still recoverable: recover HTTP (trap 8), pull
    `/3ds/mdk/mdk.log` (or `mdk.prev.log` / `mdk.prev2.log` if a later boot
    rotated it), and read the session you already ran. Never re-push a build just to re-read a
    log that is already on the card. `hw_cycle.sh` writes the last successful
    pull to `<out>.partial` on every timeout path, and the pre-push snapshot to
    `<out>.prev`.

11. **The verdict logic has its own test, and it does not need a console.**
    `mdk_3ds/tools/hw_cycle_selftest.sh` runs `hw_cycle.sh` against a fake
    console on `127.0.0.1:8080` with a stub `3dslink` on `PATH` and asserts the
    exit code and the sentence that carries each diagnosis: a clean exit is
    `FRESH`; an older session's marker is **not** this run; a mid-run HTTP
    death says `post-exit wedge, not the build`; an unverifiable push says
    `push UNVERIFIED`; a timeout keeps its partial pull; a payload with no
    harness chainload is refused before the push; a rotated log is this run,
    and a log that only differs from the snapshot is NOT a rotation; and
    `--capture`/`--profile` each pull their result, refuse an earlier session's
    result, and refuse a payload built without their flag (a New-3DS profile is
    refused by name). Fourteen cases, ~4 min, no hardware, no emulator, no
    display, and no build: every case pushes a stand-in payload via
    `MDK_HW_DSX`, so the verdicts do not depend on which variant the tree last
    built.

    Two defects it was written from, both measured here on 2026-11-17:
    **a failed `curl` leaves the previous pull's bytes in the output file**, so
    the post-loop check trusted a pull the harness had not made and reported
    `FRESH` while the fixture's HTTP was already closing connections (the fix
    unlinks the pull before every attempt and refuses when no attempt
    succeeded); and **an unverified push was only a warning**, so a run could be
    reported on a build the card never received (it is now fatal, after five
    2 s retries for the ledger write to land).

    Run it after any edit to `hw_cycle.sh`, and run the non-vacuity form once —
    pointing the harness-under-test at an older copy must fail exactly the
    cases that name a defect:

    ```bash
    mdk_3ds/tools/hw_cycle_selftest.sh
    git show <old>:mdk_3ds/tools/hw_cycle.sh > mdk_3ds/tools/.hw_parent.sh
    chmod +x mdk_3ds/tools/.hw_parent.sh
    HW_CYCLE_UNDER_TEST=$PWD/mdk_3ds/tools/.hw_parent.sh \
        mdk_3ds/tools/hw_cycle_selftest.sh   # vs HEAD~N: the defect cases fail
    rm -f mdk_3ds/tools/.hw_parent.sh
    ```

    The copy must live inside `mdk_3ds/tools/` so its own `ROOT` resolves; a
    copy in `/tmp` reports `//mdk_3ds/mdk.3dsx is not built` and looks like a
    failing case rather than a bad path. This is a harness test, not a hardware
    result: it cannot tell you the console works.



`atmctl.py` is the other supported entry point when a run needs a
*dump/artifact* rather than the log — `deploy --launch`, `run <file> <outdir>`,
`status`, `journal`, `artifacts`, `screenshot`. ATM keeps UDP 8082 open
THROUGH a run, so `atmctl ... cmd "screenshot <label>"` works mid-run (verified
2026-11-17 on an MDK run: a stereo set of the live frame, and the cycle stayed
FRESH), and `cmd "screenshot_auto <sec>"` captures 3dslink-launched games
since firmware `3a062b049228`. A command that seems to do nothing was ANSWERED:
listen on UDP 8081 or read `atm.log` `ev=cmdack`. `cmd shot_purge` /
`cmd errdisp_purge` clear stale evidence (retrieve first). A screenshot stalls
the workload: never take one during a profile run. It always re-uploads (there is
no skip-on-match), so prefer `hw_cycle.sh` for iterations and `atmctl` for
evidence capture.

---

## 12. References

The ARM11 and VFP11 timings, the devkitPro flags, the libctru thread
initialization, the APT implementation, the Citro3D render queue, and the
devkitPro examples are the same sources t2k cites; see `../t2k/AGENTS.md` §12
for the numbered list with URLs. MDK-specific additions:

- `../forsaken/3DS_PORT_NOTES.md` — the D3D→PICA200 depth-range and
  cull-enum conversions, the hard-float ABI trap, the ARM unaligned-access
  list, and the colourkey-before-gamma bug.
- Obsidian `10-projects/forsaken/findings/citro3d-renderer-architecture-and-vertex-pipeline.md`
  — the citro3d frame lifecycle, the vertex conversion, and the texture
  format/Morton tiling rules.
- Obsidian `GX-to-PICA200/*` — the PICA200 hardware model and the pixel
  pipeline.

**Proven 3DS platform code in sibling ports — adapt, do not re-derive.** These
exist and are validated on this same hardware; writing a second ndsp or HID
backend from scratch is wasted time:

| Source | What it proves |
|---|---|
| `../forsaken/input_3ds.c` | libctru HID button/circle-pad mapping (see the double-swap and axis-exists traps in `../forsaken/3DS_PORT_NOTES.md`) |
| `../forsaken/sound_3ds.c`, `../forsaken/music_3ds.c` | ndsp output with a WAV parser and DSP-ADPCM music streaming |
| `../t2k/t2k_3ds/src/audio/sfx_3ds.cpp`, `music_3ds.cpp` | the same house style as §10: ndsp sfx + music mixing in C++ |
| `../perfect_dark/tools/emurun.sh` | the Mandarine offscreen harness P8 requires (log freshness, process-tree reap, refuse-to-report-on-stale) |

Obsidian notes worth reading before the integration work:
`10-projects/mdk-sdl/ralph-pi-mandarine-setup.md` (the retired loop's Mandarine setup),
`10-projects/forsaken/findings/dsp-adpcm-music-and-sfx-audio.md`,
`20-runbooks/3ds-cia-release-build-and-publish.md`,
`30-architecture/patterns/3ds-teardown-every-thread-and-service-on-every-exit.md`,
`30-architecture/patterns/emulator-isolation-on-a-shared-multi-agent-machine.md`,
`50-tooling/emulator-harness-liveness-by-pid-not-by-name.md`.
