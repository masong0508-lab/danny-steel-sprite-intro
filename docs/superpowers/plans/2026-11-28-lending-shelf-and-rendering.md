# Lending Shelf and Outdoor Rendering Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add a playable eight-stage neighborhood chapter and remove invisible building work, then deliver the verified main ROM.

**Architecture:** Preserve the current C11 story/renderer and named-field saves. Add one explicitly packed relay byte in the existing Story footprint, migrate the existing workshop sidecar, and use a single dialogue dispatcher. Independently cull whole invisible buildings before expensive composition.

**Tech Stack:** C11, native host tests, devkitARM, GBA Mode4/PSG, mGBA, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-11-28-lending-shelf-and-rendering-design.md`

## Global Constraints

- Publish completed work directly to main; no remote feature branches or new PRs.
- Preserve existing 192 layouts, 28 workshop rooms, 42 rounds, art banks, campaigns, endings and music.
- Keep Story=62, static IWRAM<=24576 and EWRAM<=196608.
- Keep main SRAM v1–v5, eight-byte interior sidecar at 0x1a0, slot isolation and legacy migration.
- Preserve the source-guided opening and its 132-/84-tick inserted shots, and all current cache/compiler/palette guards.
- Preserve ordinary street controls and urgent rescue/clinic priority; the new chapter never gates an ending.
- Never upload private originals, rewrite remote history or delete historical branches.

## Review Focus

- Canceling a menu/dialogue must not commit phase, choices or one-time resources.
- A v1 record or corrupt v2 record must not destroy old workshop or adjacent save data.
- A clinic/rescue interruption must keep the relay resumable while exposing the urgent goal.
- All relocated sites, both venues, the extra guide row and old tracked goals must remain reachable/readable.
- Culling must retain the Potheads sign and cutaway pixels even when the building base is offscreen.

---

### Task 1: Implement The Lending Shelf chapter

**Files:** Modify `src/story.h`, `src/story.c`, `src/interior_save.h`, `src/play.c`,
`src/hd_overlay.c`, `src/story_draw.c`, `src/hd_interior.c`, `src/hd_cinema.c`,
`src/hd_canvas.h` as needed. Create focused `src/relay_scripts.h`,
`src/hd_relay.c`, `tests/lending_shelf_test.c`, `tests/relay_save_test.c`,
`tests/relay_driver.h` and `docs/LENDING_SHELF.md`. Add host test/linkage to
`.github/workflows/build.yml`. Root owns screenshots workflow and cartridge probe.

**Interfaces:** Public pure queries:
`unsigned story_relay_phase(const Story *s)`;
`int story_relay_available(const Story *s)`;
`int story_relay_tracking(const Story *s)`;
`const char *story_relay_title(const Story *s)`;
`const char *story_relay_option(const Story *s,unsigned option)`;
`const char *story_relay_hint(const Story *s)`;
`unsigned story_relay_scene(const Story *s)`;
`int story_relay_listening(const Story *s)`;
`int story_relay_venue(const Story *s)` (site0 or10);
`int story_relay_on_shelf(const Story *s,unsigned interior_id)`.
Add `STORY_TRACK_RELAY=19`, `STORY_TRACK_RELAY_INDEX=5`, count6; use public
`STORY_ACT_RELAY` for chapter menu routing. Keep mutation/goal helpers private.

- [ ] Before production edits, add behavior tests that fail because tracking index5/chapter interactions and v2 persistence are missing. Confirm failure against the baseline, then implement each behavior in turn.
- [ ] Add relay_state with scene packing; prove sizeof62 and unchanged offsets (relay_state27, day_frame46, interior_done58) on host and ARM. Exhaust all 8x8 combat masks with scene0..2 for independent writes.
- [ ] Implement v2 sidecar encode/decode with legal phase0..8, choice bits0x10/0x20 and version1 marker migration. Test both slots, every-byte corruption, invalid choice/phase combinations, atomic rejection and preserved adjacent save regions.
- [ ] Implement all eight explicit actions and all four sleeve/venue combinations from the spec. Credit old workshop/master progress; drive a fresh route through rooms, 12 rounds, four recording takes and actual street movement.
- [ ] Reserve D_RELAY at255 and dispatch bounded authored scripts by transient cue; keep all old script IDs. Add about30–40 concise pages and include all variants in the existing readability audit.
- [ ] Commit only on final A; B and A+B cancel at every menu and dialogue without durable mutation. Preserve editor access, ordinary A via MAIN STORY, streetB/R, and held-direction suppression.
- [ ] Add actual master playback through the current PSG path, caption-cued handoff/listening animation, both sleeve labels, and permanent selected-room props. Render palette/guard checks and both native/fallback six-row guides.
- [ ] Test urgent rescue/appointments at every phase, due-during-dialogue return, rescued-Mara continuation, unfinished chapter with all existing endings, and one-time +1bond/+1spark (cap5) at final receipt. Test replay and save/reload cannot repeat rewards.
- [ ] Cover transformed goals/routes for all192worlds and bothvenues; run focused chapter/save/legacy/interior/SpareChair/cafe-show/script suites plus the full host workflow once when complete, using private temporary paths.
- [ ] Commit the feature and report precise commands, RED/GREEN evidence, file changes and remaining concerns. Do not push.

### Task 2: Cull wholly invisible building composition

**Files:** Modify only `src/hd_isometric.c` product code. Add
`tests/hd_isometric_equivalence_test.c` and frozen pre-change renderer oracle
under `tests/reference/`. Add measured notes to `docs/GBA_PERFORMANCE_GATE.md`.
Root wires the new test into build workflow, avoiding ownership overlap.

**Interfaces:** Existing `hd_isometric_draw(uint8_t*,const Story*,unsigned)` and
`building()` semantics unchanged. No new public production API or RAM/cache.
See `/workspace/scratch/70804de0f3a1/validation/next-isometric-investigation.md`.

- [ ] Freeze baseline reference and record identical-environment ARM cadence before production edits. Establish complete-frame/guard/Story equality on baseline; show an intentional wrong cull makes the new comparison fail, then remove that mutation before implementation.
- [ ] Add the spec's conservative early and identity-dependent whole-building rejection. Keep scene traversal, painter order, canonical transform, actor cutaway and sign handling.
- [ ] Compare all38400pixels against the frozen independent painter for all192seeds, idle and four interpolation phases, facings, edge positions, rural transition, weather ticks, and long-sign/cutaway cases. Exercise exact clipping boundaries through test-only wrappers if necessary; no test-only exported production API.
- [ ] Run existing isometric, facade, world-layout, landscape and first-person pixel gates; retain all golden hashes.
- [ ] Build the candidate with the same ARM environment as baseline; measure overhead and the other existing cadence windows, runtime and linker budgets. Record hashes/tool versions and actual results. If cadence is unchanged, use an overhead-specific cycle measurement for a bounded result; do not infer FPS from host timings. Remove a regression rather than relaxing gates.
- [ ] Commit the narrowly scoped optimization and report test commands, pixel coverage and measured before/after results. Do not push.

### Task 3: Integrate, play, publish main and deliver

**Files:** Root owns `tools/campaign_probe.c`, `tools/story_gallery.c`,
`.github/workflows/screenshots.yml`, final workflow wiring, README/handoff,
and release metadata. Preserve original probe modes and all current captures.

**Interfaces:** Consume Task1's relay queries/driver and Task2's unchanged
renderer API. New cartridge `lending` mode uses normal controller input and
reads actual SRAM; game-memory writes are prohibited.

- [ ] Review both task diffs and fix material findings. Integrate local commits without dropping either task or newer main changes.
- [ ] Add a fresh real-cartridge lending route with a saved choice, workshop completion, menu reload, final scene, one-time reward and replay assertions; capture native scene/prop images and report exact ROM/source identity.
- [ ] Run the complete combined host workflow, ARM build/memory, runtime, original campaign/workshop probes, new route and whole-branch independent review. Record actual cadence; preserve all source-guided opening outputs.
- [ ] Publish by a normal expected-head main update, then require all main workflows and exact-source capture to succeed. Fix real failures directly on main while preserving history.
- [ ] Verify published ROM/ZIP/source stamp/hash agreement, save the new downloadable files, and record the completed milestone and next task in the handoff. Report actual changes and limitations.
