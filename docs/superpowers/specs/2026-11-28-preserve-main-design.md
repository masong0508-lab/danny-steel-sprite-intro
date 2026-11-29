# Danny Steele: preserve and integrate the complete game

## Authorized outcome

The user requests all outstanding Danny pull requests brought into `main`,
continued game improvements, and recovery of forgotten content. This continues
the established campaign, world, cutscene and all-port work. It does not replace
the newer source-guided opening with an older delivered ROM.

## Evidence and approach

The current game is `masong0508-lab/danny-steel-sprite-intro`. Its main commit
`840b50fbc2078d30cc1d6c575f9158e591059b16` is 120 commits behind source
`762abb63779387cb35c792a188a8ceabd120a68e`. Screenshot successor
`bf5c2ef9cd2b5929c67e165e30af9c2e93b88a10` changes only the gallery.
PR #53 (`28937c3d64dee1080e9f7cbe00225b960458c682`) separately contains
28 interior rooms, workshop activities and 14 artwork banks missing from this
newer line. The remaining stack is ancestral or has screenshot-only changes;
PR #18's gameplay has newer equivalents. The older GBA and GBC repositories
have no pull requests and remain separate preserved ports.

Integrate the missing interior feature into the latest source, keeping newer
systems authoritative where they overlap. A rollback to #53 would lose the
generated world and campaign; a blind latest-branch merge would omit interiors.
Keep all historical branches, source commits and original/private materials.

## Constraints

- Preserve the 192 persistent world layouts and existing save compatibility.
- Keep the source-guided dance, authored exit, 132-tick sun shot and 84-tick
  traffic shot, caption trigger, caches and music.
- Keep terrain manipulation behind the main-build Konami unlock; ordinary
  New Game has no terrain/seed selection menu.
- Preserve all existing story, rescue, clinic, cafe, studio and ending routes.
- Preserve 14 interior art banks, 28 rooms and workshop progress; make their
  entry and return reachable in every layout without stealing existing input.
- Do not upload original videos, private mattes, donor materials or secrets.
- Do not weaken compiler, palette, input, framebuffer, cache or RAM gates.
- Push tested source to `main` without rewriting history or deleting branches.

## Verification and delivery

Use the real host suite, reproduce observed failures, and add integration
coverage for relocated interior entrances, cancellation and independent saves.
Require successful source-specific GBA build and normal-input emulator probes.
Record content ancestry, exact source/artifact identities and remaining limits
in the handoff. Only label a cartridge current when its source is verified.
