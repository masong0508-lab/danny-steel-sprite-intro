# Danny Steele development

## Main is the development line

The user explicitly requested that future Danny updates be pushed directly to
`main`. Build from current remote main, retain concurrent changes, and publish
completed work to main with a normal fast-forward update. Local worktrees may
isolate implementation and verification; do not leave the delivered work only
on a feature branch or create another stack of pull requests.

## Preserve the complete game

Read `docs/DEVELOPMENT_HANDOFF.md` before continuing. Preserve all existing
campaign routes, endings, workshop rooms, world layouts, artwork, music and
legacy save compatibility. Retain prior commits and historical branches.
Private source videos and mattes stay outside public source.

## Verify the release

Use meaningful host tests and the ordinary source-only GBA build. Keep the
compiler, palette, framebuffer, memory and cache gates. Measure optimizations
on the cartridge/emulator; host CPU time is not GBA frame rate. Deliver ROMs
only after the required main workflows pass and the downloaded ROM, package,
source stamp and capture hashes agree.

## Keep continuation accurate

Update the handoff with implemented behavior, exact source/build identity,
verification, measured limits and the next concrete task. Preserve earlier
milestone records as history, with the current state clearly identified.

## Current 3D fighting direction

Read `docs/CODEX_HANDOFF.md` first. Use the actual encounter's seeded world scenery for ordinary fights; ring only for explicit optional sport/job content. Preserve the source-only native renderer and verify actual GBA combat cadence, not a host preview's nominal rate. Do not publish the supplied Star Cruiser ROM or private reference footage.
