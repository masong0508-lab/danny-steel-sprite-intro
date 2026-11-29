# Source-Paced Cutscenes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans. Steps use checkbox syntax for tracking.

**Goal:** Restore the source clips' complete reveals and natural pace while improving opening motion and preserving the full game.

**Architecture:** Extend the insert clock using existing transient bytes. Keep measured actor/board tracks and expensive lighting in the offline sun painter. Encode complete traffic pictures independently and decode into the existing frame.

**Tech Stack:** C11 host tests, devkitARM C, indexed 240×160 rendering, existing CAM1/ROT3 and new TRF2 picture caches, mGBA 0.10.2.

**Spec:** `docs/superpowers/specs/2026-11-29-source-paced-cutscenes.md`.

## Global Constraints

- Story remains 62 bytes; save versions 1–5, workshop sidecar v2 and studio records are unchanged.
- IWRAM static limit is 24,576 bytes; EWRAM static limit is 196,608 bytes.
- Cache limits remain dance 1,258,291; camera 1,048,576; sun 786,432; traffic 409,600 bytes.
- No additional framebuffer, heap, source video, private matte or palette expansion in the cartridge.
- Preserve every campaign route, all three endings, Mara rescue, Spare Chair, Lending Shelf, all 28 workshop rooms and 192 worlds.
- Preserve original dance keys, contacts, release, crop, authored roll and seven complete dialogue pages.
- Main publication uses a normal fast-forward; deliver a new ROM only after exact-source main build, capture and rotoscope workflows pass.

## Review Focus

- A fast reader advances during either insert: no rewind, stranded insert or lost caption.
- A slow reader crosses 255 ticks or pauses at the boundary: no overflow or clock drift.
- The camera crops the early face and sign: no fabricated visible anatomy or print bleeding outside the card.
- Late glare and traffic motion preserve readable silhouettes, source continuity and protected subtitles.
- Malformed or out-of-order cached frame access fails safely without stale or out-of-bounds pixels.

### Task 1: Full-source insert clock

**Files:** `src/cinema.h`, `src/story.h`, `src/story.c`, `tests/potheads_open_test.c`, new `tests/opening_insert_clock_test.c`.

**Interfaces:** retain `story_opening_insert_elapsed`, `story_opening_insert_active`, `story_opening_film_tick`; add a small setter for valid elapsed ticks so tests/captures do not duplicate packed representation. Sun duration 180, traffic 206; total 386. Reuse the low bit of the cursor tag and the editor tab byte as a nine-bit elapsed counter.

- [x] Write and run a failing ordinary-input clock regression covering 255/256, pause, fast A, B, A+B, completed hold, replay and non-opening editor state.
- [x] Implement the packed clock without changing Story or persistent data. Update existing test/capture construction to use the setter.
- [x] Run clock and complete opening tests; expected zero failures and no lost dance ticks.
- [x] Commit the independent clock change.

### Task 2: Sign-first sun reveal and readable backlight

**Files:** `src/hd_montage_trace.h`, sun-only portion of `src/hd_potheads_montage.h`, new `tests/potheads_sun_reveal_test.c`.

**Interfaces:** retain `pot_montage_walk(uint8_t *, unsigned)` and 90 independent CAM1 pictures; use separate source-frame actor and sign transforms. Traffic is delegated in an isolated worktree and owns only its extracted header and traffic builder.

- [x] Add native-output regressions for the initial offscreen face, independent board/head movement, delayed flare, retained face under glare, final flash and 25-row subtitle guard; observe old painter failures.
- [x] Implement measured camera keys and sign transformation, with rotation bounded by actual source fits. Restore early sign crop and preserve existing canonical print.
- [x] Implement palette remapping for veiling glare, preserving sunglass/hood contrast before the final authored flash. Native review rejected concentric bands and face stipple in favor of an image-wide lens veil.
- [x] Render source-corresponding frames, review at native scale and enlarged nearest-neighbor, and bake all 90 exact pictures within 786,432 bytes.
- [x] Run focused tests and commit.

### Task 3: Smooth source-paced traffic

**Files:** new `src/hd_montage_traffic.h`, traffic section of `src/hd_potheads_montage.h`, `tools/build_potheads_cache.c`, new traffic cache/motion tests.

**Interfaces:** retain `pot_montage_traffic_reference`, `pot_montage_traffic` and `pot_montage_draw`; 103 independent pictures indexed by `tick/2`, final ticks clamp to source frame 102. TRF2 restores dictionary words directly to the provided frame; no new static RAM. LZ4 was rejected on measured GBA cost.

- [x] Write meaningful failing smooth-pan, noncycling vehicle, clipping/palette and independent decode regressions.
- [x] Implement source-tracked curb, cast shadow, dominant sedan entry/side-to-rear recession and late background vehicle; keep old art banks.
- [x] Bake all 103 pictures, verify reverse/random independent seeks and exact frame equality under 409,600 bytes.
- [x] Measure candidate-ROM cadence and frame bounds; expected approximately 30 flips/s for both inserts and unchanged memory gates.
- [x] Commit and review this task separately before integration.

### Task 4: Integrated evidence and main release

**Files:** workflow test lists, `tools/story_gallery.c`, `tools/opening_film.c` if required, `.github/workflows/screenshots.yml`, cutscene documentation and handoff.

**Interfaces:** existing official source-only build/publish and capture workflows. Increase complete film capture to include the extended insert and authored roll; retain all prior gallery filenames.

- [x] Add new regressions to host and dedicated rotoscope workflows; include new header paths in workflow triggers.
- [x] Add native captures for restored sign-first reveal, face entry, readable flare, large sedan passage and late rear; preserve previous captures.
- [x] Run the full host gate, ARM/cache/memory build and real emulator opening, runtime and campaign checks. Compare untouched content/assets to baseline.
- [x] Obtain a fresh independent whole-change review, resolve material findings, and publish reviewed source directly to main with expected-head protection.
- [x] Wait for exact-source build, capture and rotoscope success; verify published ROM/ZIP hashes, source stamp, header, package checksums and capture agreement.
- [x] Deliver the newly verified ROM and ZIP; record exact source, CI evidence and measured limitations in the persistent handoff.
