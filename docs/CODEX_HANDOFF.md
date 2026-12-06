# Codex handoff — Danny Steele street-fighting engine

**Date:** 2026-12-03. **Repository:** `masong0508-lab/danny-steel-sprite-intro`. Work from the latest remote `main` (normal fast-forward only). Read this file, AGENTS.md and DEVELOPMENT_HANDOFF.md before editing. Do not treat a binary publisher commit as a new source build; compare source changes and exact Actions head SHA.

## Owner's requirements

- The normal battle happens where Danny encounters a rival. Do not teleport street encounters into a boxing ring. Preserve actual map layout, architecture, lighting, pixel-art scenery, layered/parallax background and 3D objects. Camera should be behind/over the shoulder or a readable oblique third-person view, not first-person shooting or a flat bullet minigame.
- Action should grow toward gritty Virtua Fighter / King of Fighters-style hand-to-hand combat: varied punches/kicks, directional guard/evasion, throws, readable opponent styles, combinations and recoveries. Optional sporting fights, a job and a mission may use the retained ring. They must not gate the existing campaign. Avoid inventing rewards or compulsory boxing work.
- Study the owner-provided Star Cruiser Mega Drive game's rendering techniques. Adapt integer maths and algorithms to GBA ARM7TDMI/Mode 4; don't include the supplied third-party ROM, translation, art, or copied instruction streams in the public repository. Retain existing source/code and all earlier game content.
- Improve actual displayed FPS, not just host speed or simulation rate. Target stable 30 FPS; preserve native 240x160 output, input ticks at the native video rate, saves and music. No new frame allocation without a measured budget.

## December 6 — counter-to-kick street combination (candidate)

After a timed A counter actually lands against any of the three street
rivals, press L within the existing eight-tick contact reaction to link
a kick. The original jab-to-kick combination is unchanged. The follow-up
ends the active parry pose but retains its recharge. The existing kick
animation, linked contact effect, hit range, focus and damage rules apply.
The ring and Coach lessons retain their previous behavior. The street
HUD shows high/low guard, reachable counter timing and L RIPOSTE.
No new persistent bytes or graphics cache. Added host input tests for
each rival and stance, success, spacing miss, expiry and ring exclusion.
Integrated build, controller capture and measured cadence remain gates.

## December 6 — three optional Park Coach lessons (candidate)

Starting from verified publisher `66d49361` and main documentation
commit `df1cf6f2bd49b9169655e0b1c6140fee78304a3b`, preserve the native side-on streets and the existing
29.864 FPS measured combat baseline. Expand the existing Park Shed
training content without adding new assets or campaign gates. R still
toggles the original jab/kick drill; SELECT cycles free spar, linked
jab + kick, timed counter, and dodge + kick. A counter must meet the
actual incoming strike. For footwork, leave the threatened stance during
windup, remain within longitudinal contact range at the strike, then
return and land a kick before taking an unguarded hit. Retreating,
standing elsewhere without moving during windup, late dodges and missed
kicks do not earn completion. The active HUD shows coaching cues; menu
and failure results distinguish the lessons. Two spare transient bits
in the existing activity-choice byte track the footwork attempt.
The old drill enum values and all SRAM fields remain unchanged.
Practice results never award campaign wins or work resources.

Extend the existing all-192-layout Park Shed host tests, including
negative contact cases and unchanged main-save records. Extend the
controller-only native mGBA park capture to record both new lessons
and verify the original save record after them. Existing street, ring,
opening, cache-equivalence and build regressions remain release gates.
The candidate has not yet passed new CI; there is no new measured FPS
or verified ROM at the time of writing.

## Street combat presentation and controls

**Verified development release** · Source [`04dac245`](https://github.com/masong0508-lab/danny-steel-sprite-intro/commit/04dac245ffc33a39cf27c6b68755f04ed5889c9a) · Publisher [`66d49361`](https://github.com/masong0508-lab/danny-steel-sprite-intro/commit/66d493610f5914dbf974ec77fc8eaec54f7e6e14).

The clean cross-build and the publicly downloaded standalone and zipped ROMs match exactly. ROM size is 26,475,212 bytes, SHA-256 `fd3777d9d20d00f16f1803bd39180500915ae335d4881bee1d559be1a934aa78`. The ZIP is 7,910,090 bytes, SHA-256 `ad28a37dde675980d37350398deb76badc09c2b897b3b6e15e4c369b07311d6d`. [ROM](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/dist/danny_steel_title.gba) · [Playable ZIP](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/dist/Danny-Steel-GBA-Playable.zip).

**Measured on the release cartridge in mGBA 0.10.2.** Lateral movement presented 300 pages per 600 VBlanks. Ratio Rat, Badge Lord and Lore Warden each presented 90 pages per 180 VBlanks, and the ring presented 150 per 300. Each measured window averaged **29.864 displayed FPS**. The longest complete interval was two VBlanks, with zero dropped inputs. Street confirmation reached active control after 2 VBlank intervals on the filmed route. A clean block pushed Danny back, both rounds continued in place, and the winning reaction remained visible for eight frames. The Park spar and drill preserved all 31 main save bytes. These are emulator measurements. Performance on physical hardware and in unmeasured scenes remains open.

| Recording | Source and verification |
| --- | --- |
| [Same-input comparison](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/docs/screenshots/badge-before-after.mp4) | World 152, same approach at (17, 8), 180 matching controller samples. SHA-256 `6bc84b019dc4a9a8762454c00a8a5609a17743cc8473092aa493c0b95745e8cc`. |
| [Uninterrupted street fight](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/docs/screenshots/street-quick-start.mp4) | 417 native scanouts with game audio. SHA-256 `9c7cb6dffc57871b2eb7a92ac437e010326f2dad8db3300e7f102800561ad6dd`. |
| [All three street rivals](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/docs/screenshots/combat-bouts.mp4) | 540 native scanouts with game audio. SHA-256 `970a72459ee8e5e05094a64aa1f697aaee5b4ef553049b616c38fc90ed25e66d`. |
| [Park spar and drill](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/docs/screenshots/park-coach.mp4) | 1079 native scanouts with game audio. SHA-256 `7de6a07f97059270adb32f7591861e9c82329b7c255b5a9071b56778aac40e20`. |
| [Profile-to-traffic opening cut](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/docs/screenshots/profile-to-traffic.mp4) | 627 native scanouts from the existing opening, 10.50 seconds. SHA-256 `baff326e04afab3784ea6a7ba8711eda6e219c63a3c36cc53dbad3113147bf8b`. |

All five exact-source workflows passed. [Opening regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47208712784) · [Host preview](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47208712935) · [ARM profiler](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47208712969) · [Native capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47208669545) · [Build and host suite](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47208669584).

The previous cartridge held half refresh but hid the fighters' hands and feet behind Danny. This revision sets up the camera across the actual encounter from the adjoining open parcel and rotates the fighters around the rival's world position. The camera and geometry are shared with the seeded street painter. Across 15,088 tested native poses the two figures fit inside x=14..195 and y=21..138. The native HUD leaves rows 20–139 clear throughout active play. Four health segments still represent the actual four points on each side.

Danny has a planted guard, a loaded jab with shoulder rotation, and a kick that chambers, extends and returns to stance. Rival guard height changes the arm and torso shapes. Connected attacks shift the defender’s weight and interrupt the street rival’s striking pose. A projected accent and a short PSG noise distinguish a jab, kick, counter or blocked contact. The score continues on the other channels. The recalculated pose bank replays the native painter for the current camera with independent live fallback.

From the map, press **A** at an adjacent rival to go straight into a FACTS stance. **R** switches between FACTS and CARE during the exchange. CARE grants one block per round. Regular strikes can land outside the previous opening window. A frontal strike into a matching guard pushes Danny out of reach over six ticks, giving the player a reason to move back in or flank. Change attack height or step off line to get past a raised or lowered guard. Fresh attack presses in the last four recovery ticks can be queued. A landed jab still links into a kick. The first round flows directly into the second. The last hit has a short finish animation, then the game returns to the same street tile. The authored outcome is available on **B TALK**. The Park Shed retains its optional two-round match and training assignment. Existing save formats and campaign progress masks remain in use.

The controller recordings cover immediate entry, both rounds, opt-in dialogue and the optional sporting route. A before-and-after clip aligns the two released Badge Lord takes on the first scanout where the linked kick changes the health bar. The first segment runs at native speed and the second shows the same contact at quarter speed. [Badge Lord comparison](screenshots/badge-before-after.mp4) · [Uninterrupted street fight](screenshots/street-quick-start.mp4) · [Three street rivals](screenshots/combat-bouts.mp4) · [Park Shed](screenshots/park-coach.mp4).

## Verified release on December 3

Source [`12c94454`](https://github.com/masong0508-lab/danny-steel-sprite-intro/commit/12c94454fb2e9b383ce41b3f341bbb7e74260aad) and publication [`2ccd0953`](https://github.com/masong0508-lab/danny-steel-sprite-intro/commit/2ccd0953f90b6bfba1c1d8d15698999d1aef9de3). The independently regenerated local ROM, both public cartridge downloads and both mGBA film manifests agree on the same 24,207,052-byte image. Native resolution is 240×160. Videos display the original scanouts at 3× with the cartridge's stereo audio. [Standalone ROM](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/2ccd0953f90b6bfba1c1d8d15698999d1aef9de3/dist/danny_steel_title.gba) · [Playable ZIP](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/2ccd0953f90b6bfba1c1d8d15698999d1aef9de3/dist/Danny-Steel-GBA-Playable.zip) · [Street fights](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/2ccd0953f90b6bfba1c1d8d15698999d1aef9de3/docs/screenshots/combat-bouts.mp4) · [Park Coach](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/2ccd0953f90b6bfba1c1d8d15698999d1aef9de3/docs/screenshots/park-coach.mp4).

| Published file | SHA-256 |
| --- | --- |
| ROM | `b27d53f00b17da761183f84d6f0b4ab531bd36026e7b180ff7626a12d25f0e3f` |
| ZIP (5,877,603 bytes) | `ae3a9f68c431480b9e2c5a87d5d96890041000f3edaee4dec06242cc7cd313ec` |
| Street fights (540 scanouts) | `e61b3a49e4b412ed7850b3723bb9d43969a2e234b39778ee68629694c689fc86` |
| Park Coach (1079 scanouts) | `26ee88fb8aa6ea2a6baef3c0803f335584b39fcc03457c25127392e1c43d2ff5` |

All five source workflows passed. [Build and host suite](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47201411374) · [Cartridge capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47201411317) · [ARM profiling](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47201411582) · [Rotoscope regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47201411261) · [Host preview](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47201411353).

The published combat evidence comes from mGBA 0.10.2. Independent mGBA 0.10.5 runs on worlds 48, 50, 72 and 152 also showed exactly one page every two VBlanks on the 600-frame lateral route and all three 180-frame attacking routes. Those additional worlds were selected by delaying ordinary controller input at boot. Geometry verification covers every layout, while timing was measured on the recorded routes. Other published 600-frame windows measured 29.864 FPS during the opening, 14.932 in overhead town, 29.963 in parked first person and 16.525 while walking in first person. The corresponding previous release measured 29.764, 14.932, 28.968 and 17.421, respectively. Those two default new-game runs selected different layout seeds. No physical GBA measurement was made. Street wall depth is calculated at each fighter's root. A next rendering task is to measure and improve individual-limb occlusion at tight corners using the existing wall-depth fixtures.

## December 3 combat build

The starting source was `3ad1186539179150c1be059953007c92e0a2938f`. Its public ZIP, standalone cartridge, source stamp and captured ROM hash matched. On its 600-VBlank retreat and sidestep route the cartridge displayed 100 pages (9.955 FPS). On three additional 180-VBlank routes, each with attacks and contact, all three rivals displayed 30 pages (9.955 FPS).

- The street camera follows lateral movement at five shoulder offsets. The source-built 5,533,172-byte scenery bank covers 11,520 views across the 192 layouts, three rivals, four approaches and five camera positions. Each position projects the actual encounter map, including walls, facades and local props. The painter selects sky, wet reflections and saved prop variants at entry. The live painter handles other positions. Fighter drawing uses the same camera. Wall depth is resolved behind each fighter before drawing the next, and live weather passes over the finished scene. Unplaced legacy fights use the saved tile. Only the Park Shed sport explicitly selects the ring.
- Danny and each rival have new geometric costume details. The native renderer uses 214 recurring three-dimensional limb bases, signed edge steps and paired equal-depth projections. A source-built ROM bank stores exact masked rows for individual mesh poses. Each fighter independently falls back to its live mesh for unsupported combinations. The floor, shadows, other character, effects, HUD and input-driven animation remain live. The renderer shares the existing town backdrop and floor scratch allocation.
- A landed **B** jab opens an eight-tick **L** follow-up. The kick must still connect. The HUD shows the opportunity and the result. In the park, **B** one tile past the Park Shed door on the park side opens a separate two-round coaching match. **R** at the first tactics menu selects the Coach Drill, an optional assignment completed by landing the linked pair. Regular jobs, story fights, endings and save layout retain their earlier behavior.
- The private reference was inspected again. `0xadb6` reads signed sine/cosine values a quarter-turn apart. The transform at `0xae94` accumulates three signed word products before rescaling to Q14. Danny's independently implemented transform now uses one arithmetic right shift on ARM, with a portable floor fallback for negative values. Regression checks cover both signed limits, including `INT_MIN`, and all 256 yaw angles. No bytes from the reference cartridge are needed by the build.

The ordinary 24,207,052-byte devkitARM cartridge had SHA-256 `b27d53f00b17da761183f84d6f0b4ab531bd36026e7b180ff7626a12d25f0e3f`. In mGBA 0.10.5 the original sidestep route advanced exactly 300 pages in 600 VBlanks. Each rival advanced 90 pages in 180 VBlanks during movement and attacks. The optional ring advanced 150 in 300 VBlanks. All five windows measured **29.864 displayed FPS** with a maximum complete interval of two VBlanks and zero dropped inputs. The 47-frame ring contact rounds counted 23 or 24 pages depending on the phase of the sampling window. Every complete interval was two VBlanks. These results measure the compiled cartridge in emulation. Physical hardware and untested combinations remain unmeasured.

The 10,679,248-byte fighter bank includes 36,732 poses. An independent sanitizer build reproduced the bank exactly; 5,630 linked two-fighter/HUD compositions matched live rendering. Static RAM is 190,768 bytes EWRAM and 24,236 bytes IWRAM. The ring and streets remain native 240×160. The wall compositor checks depth separately at each fighter's root. Per-limb wall intersections and free rotation around both fighters are open work.

Use `sh tools/test_fighter_cache.sh` for the native-mesh replay oracle, followed by `make` with devkitARM. Use `tools/campaign_probe.c` on the matching ELF/ROM pair for the `combat` and `spar` routes. [Full measurement](screenshots/combat_cadence.txt) · [Captured street fights](screenshots/combat-bouts.mp4) · [Inputs, audio and footage manifest](screenshots/combat-bouts.json) · [Park Shed route](screenshots/park_spar.txt).

## Earlier street-combat handoff

The following entries describe the preceding implementation and its verification at the time.

### Earlier baseline and evidence

- Last fully verified source: `2714c409a111a2526d7b50e4dc11f4c39f79ac24`; publisher `8960478380e52646113f3eb98200f5c5ea2de1ab`.
- [Build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47154735057), [capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47154735094), [profile](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47154735026) all succeeded. The first measured active-fight benchmark: 68 flips / 600 video frames = **6.769 FPS**, max complete gap 9 VBlanks, 600 simulated ticks, zero dropped inputs. Opening 29.764, town 14.932, stationary first person 28.968, walking first person 17.421 displayed pages/s. These rates are emulator measurements on specific routes, not hardware or all-game guarantees.
- Later shoulder camera/cache source `c97c8e83cdfdb272ce7f85d6856aeab83e286ba1` passed [build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47178703362), [ARM profiler](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47178703563), [host preview](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47178703344). Its [capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47178703307) was cancelled. Do **not** claim a new battle FPS from that release. The 30 FPS host clip was not cartridge footage.
- This street-combat candidate starts at publisher `b07b803d7f94b50f2ef7a2f26ab08e21a56e3780`. New integrated tests/preview and cartridge checks need completion before release. Local environment did not have devkitARM or network access to clone GitHub; connector was used to edit source. Do not claim local native compilation or fresh measured FPS without logs.

## Star Cruiser technical evidence (private source only)

The supplied file named Star Cruiser (Japan) [T-En by Nebulous Translations v0.99.1](1).md is a binary Mega Drive cartridge, 786432 bytes. Freshly read header SEGA MEGA DRIVE / STAR CRUISER/MD; reset vector 0x246; header and computed checksum 0x598c; SHA-256 4648ddc96de0d07c2a88e91fa9aca68b88fea9a410686889078f3ace88d9c247. At file offset 0xb220, 256 signed big-endian words match a 16384-scaled mathematical sine within one integer unit; cardinal samples 0,16384,0,-16384. Earlier static analysis (see historical handoff) identified matrix-building at 0xadb6 and Q14 three-term MAC/rescale groups around 0xae94. No full call graph or exact engine transplant was proven. Reopen the original private ROM locally if available; use legal independent implementation and do not publish the upload.

Already implemented: independent quarter-sine Q14 in hd_matrix_q14.h, depth clipping and scan conversion in hd_poly3d.h, exact corrected reciprocal projection in hd_mesh_math.h / hd_mesh_recip.inc, and mesh instances in hd_world_mesh.h.

### Earlier street implementation

- `hd_battle_location.h`: resolve the actual adjacent P/V/Q station from the generated map (including fallback facing); camera sits 112 world units back, 104 right of the walkable encounter tile center. No movement, world flag or save changes. `hd_battle_scene.c` selects street rendering for real adjacent encounters; old hd_arena_draw remains the explicit ring/fallback renderer.
- `hd_perspective.c`: lease the existing 38400-byte town backdrop allocation, render the actual city skyline/floor/walls/props/remaining pixel NPCs once, suppress only the current rival, restore from the cache on a hit. Rain stays live. Cache key includes camera, world/terrain revision, rival and relevant scenery state. Release on nonbattle draw and before exploration. No added full-frame RAM or new ROM bank for streets. Ring ROM bank remains for optional bouts; its 1518572-byte generated data is independent.
- `hd_poly3d.h`: street-camera projection uses the city's focal 160, horizon 75 and inverse-depth ground product 13500. Rival root world depth 275+93=368 matches adjacent tile from camera. Both fighters retain original polygon shapes, continuous rendered interpolation and hit simulation. Model placement is a staged adaptation, not yet full world-space collision. Fixed cardinal street camera avoids recasting every sidestep; dynamic camera parallax and foreground-fighter wall occlusion are **not finished**. Weather is live; cached clouds/lighting/other NPCs are held at encounter entry.
- `story_brawl.h`, `story.h`, `hd_brawl_motion.h`, `hd_arena.c`: L triggers a longer-range kick using a transient high bit of the existing attack byte. 18-tick recovery cycle, contact after eight ticks; z>=162 and abs(x)<=22, same 12-tick open window, one hit on contact. B jab unchanged (12 ticks, contact after four, z>=173/radius18), A counter retains FACTS/CARE timings, START exits. Leg mesh pose follows kick timing. Existing two-round win masks and rescue/story progression preserved. Full throws, combos, distinct rival AI/styles and optional paid sport route are pending, not claimed implemented.
- Production entry `play.c` now uses hd_battle_draw. Host gallery/preview and source-matched capture workflow updated. `tests/street_battle_test.c` checks real seeded adjacency/facing, projection, exact cache replay, release and guarded fighter poses; kick hit/range/side/closed misses. Host-only build/hit counters quantify cache work. All tests must pass; cache replaces repeated full-city paints with existing DMA/memcpy on matching poses, **not a measured FPS claim**.

### Prior resume notes and acceptance gates

1. Fetch remote main. Read git diff and exact-head Actions logs. Preserve concurrent publisher commits and all art, opening montage, 192 layouts, story endings, 28 workshops and earlier chapters. Do not weaken golden tests or use force pushes.
2. Run host checks in .github/workflows/build.yml; specifically:
   ```sh
   cc -std=c11 -O2 -Wall -Wextra -Werror -Isrc src/story.c src/studio.c src/hd_canvas.c src/hd_arena.c src/hd_battle_scene.c src/hd_perspective.c src/hd_world_atlas.c src/hd_facade_art.c tests/street_battle_test.c -o /tmp/danny_street_battle
   /tmp/danny_street_battle
   sh tools/build_arena_cache.sh
   make
   ```
   Use ASan/UBSan on host where practical, real devkitARM for the cartridge. Existing host compiler, memory, palette, bounds, source-image and save gates stay in effect. Use ordinary seeded campaign input; never patch emulator RAM.
3. Confirm source-matched CI, .github/workflows/screenshots.yml and renderer-profile.yml. The real combat cadence route is `tools/campaign_probe.c ... combat`. It walks to Ratio Rat, retreats and traverses both extremes for 600 frames, asserts zero input loss, no accidental victory, then exits. Extend it to Badge and Warden, active attacks and moving camera; compare exact ROM/ELF bytes and hashes. Report presentation cadence separately from 59.7275 Hz simulation.
4. Inspect actual street frames/clip for shoulder occlusion, correct district props, missing/double opponent, camera depth, foreground wall seams and mesh joint quality. Fix before shipping. Host preview is nominal 30 FPS, not measured GBA speed. No claim of a released new ROM until build and capture pass for the same source. Use matching artifact and CRC/SHA-256 manifests.
5. Next optimization: measure static-copy/geometry/HUD costs separately in actual combat; reduce limb basis sqrt/division via exact cached pose data or ROM pose tables while retaining full geometry and hit timing. No blind geometry additions until the 6.769 FPS bottleneck improves. Make camera movement/parallax consistent with world coordinates and depth-correct occlusion, then implement local indoor encounters, richer fighting styles/throws/combos and opt-in ring work/mission. Record actual before/after numbers and memory headroom, not estimates.
6. Update docs/DEVELOPMENT_HANDOFF.md and this concise guide on every meaningful milestone; retain older history. Publish completed changes to main, never discard newer work. Keep private source ROM/video out of repo. 

**Definition of done:** location-based gameplay works for all real encounters and seeds; tests and source-matched cartridge captures pass; measurable improvement in fight presentation without regressions; native footage and verified ROM supplied; optional matches remain optional. If a gate fails or a source is unavailable, explicitly record it and keep the last verified release.
