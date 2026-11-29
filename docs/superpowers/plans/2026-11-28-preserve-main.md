# Danny Steele Complete Main Integration Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Recover missing interiors and publish the complete verified Danny game to main.

**Architecture:** Retain the latest campaign/world/cutscene source, integrate the
unique PR #53 content with current coordinate and save APIs, and preserve the
other historical contributions through ancestry and an audit record.

**Tech Stack:** C11, GBA/devkitARM, native host tests, mGBA, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-11-28-preserve-main-design.md`

## Global Constraints

Preserve 192 layouts, legacy saves, 14 interior art banks and 28 rooms.
Preserve the dance, 132-tick sun shot, 84-tick traffic shot and all campaign routes.
Keep Konami-locked terrain tools, private source materials and all build gates.
Do not rewrite remote history or delete historical branches.

## Review Focus

- Relocated entrances must work in all worlds and return to the actual doorway.
- Interior input must coexist with neighborhood R revisits, guides and urgent quests.
- Old saves and corrupt auxiliary saves must not overwrite story or terrain progress.
- Existing cafe choices must stay accessible through the new companion menu.
- Static GBA RAM and cached-opening sizes must remain within existing gates.

### Task 1: Recover the missing interiors

**Files:** PR #53's `assets/interiors`, `src/hd_interior.c`, `src/interior_*.h`,
`src/story.c`, `src/story.h`, `src/play.c`, render wiring, tests, build and gallery wiring.

**Interfaces:** Preserve current Story target capacity, city coordinate mapping,
terrain packing and existing input actions; introduce the earlier interior APIs
only where compatible. Use the free independent SRAM extension at 0x1a0 after
checking its size and existing slot records.

- [ ] Reproduce the missing rooms and inspect the original PR's behavior/tests.
- [ ] Bring forward all original art, room layouts, tasks, save codec and tests.
- [ ] Add tests for all 192 relocated entrances, safe return, current activities,
      corruption and saves; observe the incompatibilities before adapting code.
- [ ] Adapt current integration points without replacing newer story systems.
- [ ] Run interior and related host checks; commit the recovered feature.

### Task 2: Repair current CI integration failures

**Files:** Initially `tests/life_choices_test.c`; expand only to proven failures.

**Interfaces:** `story_tick`, current companion cafe activities, existing daily
choice resources and progression.

- [ ] Reproduce the exact CI assertion at `choose` before changing anything.
- [ ] Trace the new menu and preserve all existing old-cafe behavioral assertions.
- [ ] Correct the smallest proven mismatch and run the complete host suite.
- [ ] Commit the fix, preserving gameplay and all checks.

### Task 3: Verify, reconcile and publish main

**Files:** Git ancestry, `docs/DEVELOPMENT_HANDOFF.md`, release audit, exact artifacts.

- [ ] Review the combined source and every open PR's content/ancestry.
- [ ] Preserve equivalent historical PR heads without reintroducing obsolete code.
- [ ] Push the candidate to the existing work branch for the required source-specific checks.
- [ ] Fix actual build/emulator failures; inspect the exact cartridge captures.
- [ ] Integrate the verified source into main and reconcile remaining PR states.
- [ ] Verify main and deliver the matching ROM/package with source identity.
