# Danny Floor Posing and World Raster Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans. Steps use checkbox syntax for tracking.

**Goal:** Improve the source-observed inverted and cropped floor materials and reduce the real town raster cost while preserving all game content.

**Architecture:** Author compact floor material contours around immutable motion data; retain optional private matte precedence and carry the contour through the existing roll. Specialize four measured isometric edge-copy cases and leave the general painter as fallback.

**Tech Stack:** C11, existing indexed native painter, devkitARM 16.1.0, mGBA 0.10.2, existing ROM cache formats.

**Spec:** `docs/superpowers/specs/2026-11-29-dance-world-design.md`.

## Global Constraints

- Story 62 bytes; save versions 1–5, workshop sidecar v2 and studio records unchanged.
- IWRAM static limit 24,576; EWRAM static limit 196,608 bytes.
- Cache limits: dance 1,258,291; camera 1,048,576; sun 786,432; traffic 409,600 bytes.
- No additional framebuffer, palette entries, heap, private raster or source video.
- Preserve 120 source keys, measured contacts/crop/timing, seven captions and final roll.
- Preserve every campaign route, ending, room, music/studio record and world layout.
- Publish only reviewed, verified work directly to main with a normal expected-head update.

## Review Focus

- Skin appears only during the observed exposure and vanishes when cloth or trousers occlude it.
- The final cropped material closes at the observed camera edge and never invents a missing knee or leg.
- Last source pose, first cached hold and roll transition remain continuous with the original contact anchor.
- Side-clipped diamonds preserve transparent corners and never form out-of-object pointers or use unaligned word transfers.
- Changed renderer speed must not alter input timing, visible pixels, campaign progression or measured cache cadence.

### Task 1: Source-observed floor material contours

**Files:** new `src/potheads_floor_trace.h`, new `src/potheads_floor_render.h`, `src/hd_potheads_actor.h`, new `tests/potheads_floor_material_test.c`, focused gallery additions.

**Interfaces:** Retain `pot_dancer`, `pot_render_sample` and all existing motion helpers. Material data uses native 240×135 source-plane coordinates, separate from joints. Contours use existing inks and at most eight vertices per paint part; multiple authored parts may overlap. Select/lerp source-time keys only in the observed inversion and final-crop intervals. The floor implementer owns the two new headers, actor integration, focused tests and gallery additions. Root owns workflow and release integration.

- [x] Add production-pixel regressions for the hanging shoulder material, observed waist intervals, right-edge trouser coverage, absent waist after source frame 540, crop/subtitle guards and unchanged contact landmarks. Observe the baseline's missing-material failures.
- [x] Add reviewed compact contour keys and render them with existing polygon primitives. Preserve ordinary poses outside the selected windows and private matte precedence.
- [x] Carry final material through the existing roll transform; test last-pose/first-hold equality and fully departed stage.
- [x] Review native source-corresponding frames and in-between motion, then run source motion, body raster, opening and cache parity checks. Keep all cache/RAM budgets.
- [x] Commit the tested task and obtain independent source/art/code review.

### Task 2: Exact common-edge diamond copies

**Files:** `src/hd_isometric_atlas.c`, `tests/hd_isometric_test.c`, and an independent frozen-baseline scene comparator under tests/tools as needed. Leave facade source unchanged.

**Interfaces:** Retain `hd_iso_tile` and `hd_iso_tile_detail`. Specialize only internal `iso_tile_edge` for x=-24,-8,216,232 when rows py+1..py+14 are visible and the buffer/face origins are word-aligned. Row r has inset `2*(r<8?8-r:r-7)` and visible source interval `[max(inset,-px),min(32-inset,240-px))`. Form pointers only for nonempty spans. Use alias-safe aligned words/halfwords and the old path for all other cases.

- [x] Establish the existing cycle baseline and independent full-canvas oracle before changing code; include all 26 materials, four buffer alignments, four crop origins plus adjacent x values, and both vertical clip edges.
- [x] Implement the bounded fixed-span branches without extra RAM or altered atlas data. Preserve every transparency byte and draw order.
- [x] Run primitive fixtures and the independently linked baseline comparison across 26,880 seeded scenes and 412 boundary fixtures.
- [x] Build the ordinary cartridge, inspect ARM code and linked memory, then compare real draw cycles and page-flip cadence with matching compiler/baseline. Keep only a measured useful gain; target at least 3% mean draw savings or a cadence improvement.
- [x] Commit the isolated optimization and obtain independent review.

### Task 3: Integrated verified main release

**Files:** required workflow lists/triggers, public implementation/performance notes, `docs/DEVELOPMENT_HANDOFF.md`, and gallery source.

**Interfaces:** Existing source-only build, actual-ROM capture and GitHub publisher; all prior output filenames remain.

- [x] Integrate separately reviewed tasks and add their meaningful regressions to required workflows.
- [x] Run the complete host gate, ordinary ARM/cache/memory build, matching-ROM opening/runtime/cadence probes and gallery preservation comparison.
- [ ] Obtain a fresh whole-change review and resolve all material findings.
- [ ] Publish directly to main, wait for exact-source required workflows, and verify official ROM/ZIP/source/capture identity.
- [ ] Save new deliverables, record exact hashes/measurements/limitations and next priorities in the handoff, and push the release record to main.
