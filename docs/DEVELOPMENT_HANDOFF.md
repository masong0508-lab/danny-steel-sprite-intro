# Danny Steele — active development handoff

**Updated:** 2026-12-03 (America/Chicago). Read this file first when resuming in a new chat.
This is a persistent source-controlled handoff, not a claim that the
entire game or every cutscene is complete.

## December 6 — shared stationary town terrain memo (candidate)

The projected-static-floor ARM profile passed (47724232402).
Compared with the direct-ray revision, held-walking floor/material
mean fell from 375,800 to 353,011 cycles (22.399 to 21.041 ms);
total renderer from 709,655 to 684,299 cycles (42.299 to 40.787 ms).
The profiled window sampled 177 generations versus 171. Stationary
profile remains 161,019 cycles. These are independent instrumented
windows, not a source-matched ordinary-ROM cadence claim.

The isometric city now reuses the existing 38,400-byte environment
snapshot shared by first person and battle. Store only the ground
before rain, goal/route cues, buildings and live actor drawing. Use
world revision, stationary camera tile and the original water phase
(tick/18) as the key; dry ground need not refresh for the clock.
Moving/rural/reference cameras retain the original painter.
A battle-owned image cannot be overwritten by the town, and first
person explicitly revokes overhead ownership before reuse. Move the
same existing storage and metadata to hd_canvas.c; no new static
frame or save bytes. Add independent frozen-reference fixtures for
wet/dry phases, live story changes, map changes and ownership; also
test warm first-person return after overhead owns the cache.
Native memory and cadence measurements remain necessary.

## December 6 — restore faster town painter; projected static floors (candidate)

The composite-building source `43d6dfc8` passed its full host suite
and native cartridge capture (47723431552), including all 2,240
surface fixtures and frozen town scene equivalence checks. However,
the source-matched mGBA capture in `c907228b` measured the town at
11.946 displayed FPS, down from 14.932 in the earlier verified
cartridge. This is a 20% cadence regression, despite exact pixels.
Restore the aligned-facade painter as the production default. Retain
the generated composite atlas and its independent pixel tests as
opt-in HD_ISO_COMPOSITE_STAMPS research; no atlas or original artwork
is deleted. The previous capture kept held-walking first-person at
17.122 FPS, stationary first-person at 29.963, and opening/combat
at 29.864. The restored production cadence must be remeasured.

For first-person exploration, replace scalar brick/flagstone tile
loops with projected ROM rows indexed by heading sign, quarter-tile
origin and screen row. Preserve original tile boundaries and
stone strip states. Store two-bit stone shades with an aligned
four-pixel palette expansion table. Deduplicate 353 tile-end rows
and 2,615 packed stone rows, using 251,286 bytes of ROM data, no
new static work RAM. The helper runs in ordinary cartridge code;
off-grid origins retain the scalar sampler. Road dither, water
animation and wall occlusion are unchanged. The two generated
tables are reproduced in CI and 15,360 guarded test rows compare
the original mathematical sampler, negative coordinates, all
phases, both sample rates and aligned/unaligned destinations.
New integrated tests, IWRAM/EWRAM gates, cartridge capture and
ARM stage profiling remain required. No new FPS gain claimed.

## December 6 — composite isometric building stamps (candidate)

The live-grid ARM profile passed: held-walking walls/depth decreased
from 221,644 to 213,665 cycles (13.211 to 12.735 ms), total renderer
from 711,494 to 709,655 cycles (42.408 to 42.299 ms). Stationary
total increased from 154,056 to 161,019 cycles. Treat those independent
sample windows as mixed measurements, not a new FPS claim.

Replace the ordinary non-cutaway building composition with cartridge
stamps for all 35 existing height/variant/roof tuples and all eight
exposure/chimney masks. The generator uses the original authored facade
and roof pixels, exact integer shear/scale and Bresenham coping edges.
Deduplicate identical 32-byte rows, retain transparent gaps and clip
only visible spans. Cutaways, blade sign, draw order, player depth and
arbitrary future unsupported building types retain the live paths.
No new frame or static work RAM; the stamp painter is in ordinary ROM.
Keep the original surface painter and independent frozen town renderer
as oracles. Check 2,240 guarded surfaces, canonical tuple coverage and
all existing scene comparisons. Regenerate the checked-in atlas in CI.
New cartridge timing and memory gates remain pending.

## December 6 — live-grid ray traversal (candidate)

The aligned-facade source `c3405103` passed the complete host and
GBA build (47719920690) and cartridge capture (47719920656).
Its 26,526,836-byte ROM was published in `32a52f6f`, SHA-256
`54f86632316b4b8ffe3887c51e9c380e1ad41c75f46b98d2fad59e50f2c25856`.
Static EWRAM is 190,768 bytes; static IWRAM is 24,532 bytes, leaving
only 44 bytes under the project gate. The tested town cadence remains
14.932 FPS and moving first-person 17.122; stationary first-person
29.963, opening and all measured street bouts 29.864. The aligned
facade pass did not change these observed presentation intervals.

Target the first-person cold wall/ray stage. The compressed path
traversal previously called story_tile at every crossed tile, checking
seed selection and the city/rural distinction each time. Acquire the
actual existing city row storage and stride once per ray, in ordinary
cartridge code. Read in-city crossings directly from that exact grid.
Countryside, borders, off-grid camera origins and the host-only original
core retain their original lookup paths. The 40-byte generated rows
and 41-byte original ROM rows remain distinct. No new static map
cache, frame allocation, ray sample, art, collision or save change.
Do not retain the city pointer across world changes.

Expand the independent ray marcher test to 230,400 live tile checks
and 1,105,920 seeded ray comparisons across all 192 layouts, eight
positions, four camera phases, four headings and all 45 slopes.
Retain original hit/depth/UV and golden full-frame checks. The new
source must pass the native IWRAM/EWRAM gates and source-matched ARM
profiling and capture; no new cycle or FPS claim until measured.

## December 6 — aligned isometric facade rows (candidate)

The previous backdrop and floor changes passed the combined build and
actual cartridge capture on source `1b55ffc4`, with ROM publisher
`a0513d3b` (26,526,628 bytes, SHA-256
`cf2489f62d08f10e1a8b3594fda593603ab384f4c6462cd8a23a73b655bd7aad`).
Static EWRAM was 190,768 bytes and IWRAM 24,324 bytes, only 252 bytes
below the project's IWRAM gate. The measured cadence was 14.932 FPS
in town, 17.122 held walking first-person, 29.963 parked first-person
and 29.864 in the opening and all measured street combat. The backdrop
copy alone did not change measured presentation intervals.

The facade painter now identifies the fully opaque middle rows of the
eight baked heights and both shears. When the complete 16-pixel width
is aligned and visible, copy four original ROM words per row directly,
without per-row clipping/span decoding/alignment branches. The two
sheared ends, horizontally clipped and unaligned destinations, and
arbitrary scaled heights retain the original path. Middle and edge rows
are disjoint, so painter order within a wall cannot change visible pixels.
No additional assets, work RAM or save state. Extend the guarded facade
oracle with 4,560 full-width vertical clipping fixtures. The existing
golden source art and whole-scene tests remain required. Native build
and IWRAM budget, and actual mGBA town cadence, are still pending;
do not claim a new FPS gain until measured.

## December 6 — static isometric backdrop (candidate)

The immutable Old Quarter night painter used four full-width fills and
fourteen skyline silhouettes with two window rectangles each on every
isometric draw. Move exactly those pixels to a generated 38,400-byte
aligned ROM backdrop, copied by the existing synchronous DMA3 helper.
The same framebuffer, terrain, weather, route indicators and actors
are composed in the same order; the moving rural panorama is untouched.
The table is generated by tools/build_iso_night.py. The normal host
gate regenerates it and compares four independently painted guarded
backdrops at all pointer alignments before the 26,880 seeded scene
equivalence tests. No extra static work RAM or second framebuffer.
This is a performance candidate pending native timing and memory checks.

## December 6 — moving first-person floor spans (candidate)

The combined final-evening source `c89b303` passed all four workflows
and published the 26,488,324-byte ROM in `4138276b`. Its native mGBA
moving first-person cadence was 17.122 displayed FPS; stationary town
14.932, stationary first person 29.864, all measured street fights
29.864. The held-walking ARM profile attributed 381,749 cycles
(22.754 ms) to floor/material paint, 218,082 to wall/depth, and
718,197 cycles (42.808 ms) to the full first-person renderer.

Optimize the actual floor material loop without changing any sample
position or art. For a far visibility span with odd endpoints, retain
the at-most-two neighboring wall pixels once, paint the original
even sample pairs, then restore those exact neighbors. Near spans
still write every native pixel. This removes per-sample clipping
and clipped run-end calculations from all material branches.
No extra framebuffer, ROM atlas, saved state or static RAM is added.
The old per-pixel reference and golden frames remain the independent
oracle. Extend the standalone run test to all 115,680 nonempty
intervals at both sample rates and two pointer alignments, with
arbitrary byte values and guard bytes. CI must verify image identity,
IWRAM/EWRAM budgets and measure the actual new cartridge; no new FPS
gain is claimed before those results.

## December 6 — final-evening bookends and capture repair (candidate)

The preceding nine-scene story expansion passed the Spare Chair host
regression and ARM profile, but its native campaign capture still required
the old first-page wording of the ordinary cafe visit. Update that probe
to require the new four-page conversation, actual campaign stage and
unchanged flags, energy and bond, retaining the separate branch-specific
reflection checks. The final evening now also offers two new four-page
conversations at the original Potheads storefront and the bus stop.
Danny acknowledges the job that paid his rent and the choice to stay.
Neither visit pays another shift, boards the bus, or changes the final
painting trigger. Tests cover both sites in three seeded layouts.
The unfinished tape wording no longer assumes the editable last bar is
empty. No save changes. The corrected source needs a new integrated build
and capture; the earlier capture failure was not a compilation failure.

## December 6 — optional final-evening story scenes (candidate)

After the last clinic visit, four familiar locations now have nine new
four-page scene variants (36 authored pages). The letter recognizes
a completed ridge hike; the archive distinguishes ordinary visits,
completed annex work and a finished master; the cafe remembers the
finished city sketch walk; the studio reflects either an incomplete
arrangement or the finished tape. The Spare Chair reflection, rescue
and ethical-warning branches remain available and take priority.
These visits add no credits, flags, new IDs, mandatory objectives or
save storage. Players may still go directly to the last painting.
Tests exercise three actual final-clinic visits across seeded layouts,
all four locations, the original finale trigger, unchanged stats and
negative warning/rescue cases. Integrated verification is pending.

## December 6 — combined release regression repair (candidate)

Source `0c907c2e` passed the rotoscope, ARM profiling and actual cartridge
capture workflows. The build host suite reached landscape compilation
after the preceding 55 steps without a reported failure; the landscape
test lacked the explicit story_checks.h dependency for its guide flag.
Add that include rather than weakening the regression. Expand the
controller tests to protect unfinished ridge progress and cancel both
optional expeditions after visiting a real checkpoint away from their
trailheads, preserving the original save records and location. Give
each expedition its own guide title and a complete marker legend.

The source-matched mGBA capture in screenshot publisher `c230aaf4`
reports 29.864 displayed FPS for the lateral benchmark and all three
street bouts, with two-VBlank maximum complete intervals and zero
dropped inputs. That measures the captured `0c907c2e` cartridge only;
the corrected release candidate must pass its own build. No new ROM
publication or physical-hardware speed claim yet.

## December 6 — expedition field guide (candidate)

The ridge hike, original sketch walk, reverse city walk and lake expedition
now expose live checkpoint counts and a segmented progress bar on the native
guide, with chalk visited markers, gold target and copper future stops.
The legacy guide displays the same count. A stops an optional replay from
the guide summary without clearing the original completion. First-time
routes retain their existing cancellation behavior. Urgent objectives
override the itinerary. The first-person HUD reserves separate text lanes
for longer objective names and directional cues. No added saved fields
or frame buffers. Landscape regressions cover real goals, waypoint colors,
pure queries, replay cancellation and unchanged saves. Integrated tests pending.

## December 6 — whole-phrase studio editing (candidate)

On basic and advanced NOTES pages, hold a D-pad direction and tap SELECT.
LEFT/RIGHT rotate all eight notes and rests by one step; UP/DOWN transpose
the sounding notes by one C-major scale degree. Out-of-range transpositions
and ambiguous chords are rejected without partial changes, dirty saves or
transport toggles. Normal single-note controls, preview, order, mix, lyrics
and unlock rules remain. Both native and legacy interfaces expose the new
controls. No extra patch bytes or save version.

The editor regression exercises both stages, inverse edits, pitch limits,
rests, real sequencer output, preview continuity and save round trips.
Integrated build verification is still required; no new ROM or FPS claim.

## December 6 — café pavement animation (candidate)

Refine the actual native café cutscene. The old pedestrian now has
distance-linked, alternating planted shoes, bent knees, a small swing-foot
lift and torso bob. Add an independently timed, scarf-wearing commuter
moving the other direction in a farther depth lane. Both loop entirely
offscreen, paint behind the main actors and table, and use the same palette
and framebuffer. No new art bank, persistent memory or scene clock changes.

The street-motion regression checks both directions across 1060 gait
transitions, planted shoe coordinates, all offscreen wraps, 530 crowd
frames and palette/buffer guards. The old bus and passer tests remain.
New integrated rendering and cartridge timing are pending; no new FPS
claim or verified ROM is made from this commit.

## December 6 — lakeside expedition (candidate)

After completing the first ridge hike, A LAKE WALK at the original
trailhead starts a separate, optional four-stop countryside expedition.
The west bank (44,21), south crossing (49,25), foothills (56,20) and east
bank (51,18) are existing walkable trail tiles with new physical markers
in both native renderers and on the field-guide map. Normal navigation
points to the next stop; A OBSERVE opens its authored scene and advances
only the matching checkpoint. Six new scripts cover the itinerary and
canceling. The original lake rest, summit art and debug edits stay intact.
The optional itinerary uses the high bits of the existing per-slot hike
stage byte. The public save accessor exposes the original 0..4 values.
No new save or Story bytes; the route restarts after loading, never pays
another summit reward, and yields priority to urgent campaign objectives.

The landscape regression now traverses the complete route by controller
input, checks 768 sign coordinates across all 192 seeds, both native views,
wrong-order input, save bytes, unchanged stats, cancellation, reload and
appointment priority. This is an additional source candidate, not a new
verified ROM or measured FPS improvement.

## December 6 — street counter-kick follow-up (candidate)

Build from the return-walk source and retain all prior gameplay.
Street fights gain a second two-hit sequence: land a timed A counter,
then tap L within its eight-tick impact window to transition directly into
a linked kick. The kick still uses the actual range and lateral contact
checks. Counter recharge continues normally and neither attempted parries,
CARE blocks nor the Park Coach's lessons unlock this new follow-up.
No new poses, assets, save bits, frame buffers or story requirements.
The native HUD shows actual guard heights, a reachable imminent counter
when the recharge is clear, and L RIPOSTE during the earned window.

The combat-readability regression now tests all three street rivals in
both tactics, actual counter contact, follow-up, cooldown and focus,
retreat misses, expiry, wrong lane and the ring exclusion. Existing
combat animation and cache checks remain active. This source change
needs the normal full host suite, GBA build and matching cartridge
capture; no new FPS or released ROM is claimed.

## December 6 — return sketch walk (candidate)

Previous source `9218a28c` passed host, GBA build, ARM profiling, rotoscope
and screenshot workflows. ROM publisher `c754b763`, screenshot publisher
`2b362006` retain that compiled release. The new source pass starts from
the screenshot publisher, preserving both published artifacts.

Finishing the first city sketch walk unlocks A RETURN WALK at its original
trailhead. Follow the river, canal, park and civic signs in reverse using
the real seeded world, normal pathfinder and new return objective labels.
Six new authored conversations cover starting, four studies and canceling.
The route can be restarted or canceled at the original trailhead, and
clinic appointments and the hike retain priority. The original completion
and reward are preserved. A return walk grants no new stats or art credit.
Its session-only next stop uses the high bits of the existing city-tour
byte; saving, loading and the existing public stage accessor retain the
original low-bit completion. No save layout, dialogue ID or RAM expansion.
The replay is deliberately reset on reload.

Landscape regression additions walk the reverse course in four layouts,
check both native camera views, verify the new captions, confirm identical
save bytes and unchanged rewards, and check cancel/reload/clinic behavior.
This new source revision requires its own successful build and capture.

## December 6 — follow-up day neighborhood continuity (candidate)

Base main `b1537f66`. Build on the alternate workshop rounds without changing
any dialogue IDs, save fields, campaign gates or daily-choice rewards.
Five new four-page conversations acknowledge specific completed workshops
when Danny chooses the quieter daily activity after the first clinic visit:
the laundry, post desk, archive annex, radio repair bench and roof study.
A sixth four-page recap acknowledges the radio repair and other completed
jobs, only when that work really happened. Existing scripts remain the
fallback for players who skipped the optional jobs. The letter and cafe
conversations use the existing scene edit points when advancing captions.

The existing life-choice regression now exercises both paths (with and
without the optional jobs), actual menu confirmation, native scene IDs,
guarded legacy rendering, five daily memories, recap, unchanged work and
workshop flags and the next clinic appointment. The authored script checker
also covers the six new scripts. No new graphics or persistent memory.
This source candidate needs CI and a matching cartridge capture before
a new verified release. No new measured FPS is claimed.

## December 6 — alternate workshop rounds (candidate)

Base main `1d87e3f8`. Preserve the Park Coach work and captured opening.
After finishing any one of the fourteen workshops, reenter and press SELECT
at an active station to toggle its optional alternate round. This adds 42
alternate challenges: shifted dial values, a single-cell timing target and
four authored direction inputs. Standard rounds remain the default; a retry
keeps the selected variant and cancellation resets it. Selection is transient
in the existing workshop timing field and is never serialized. The renderer
marks alternate rounds and shows the four input cards or narrower timing band.
No new assets, save fields, campaign requirements or additional job rewards.

The expanded interior host test exercises all fourteen replays, wrong
inputs, retry, timing wrap, normal/alternate toggling and reward preservation.
The existing source-only build and all normal regression gates still apply.
New CI and an actual cartridge replay measurement remain required before
publishing a new verified ROM; do not claim a new FPS or release from this
candidate.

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

## Verified previous street fighting pass

Verified source [`04dac245`](https://github.com/masong0508-lab/danny-steel-sprite-intro/commit/04dac245ffc33a39cf27c6b68755f04ed5889c9a) · [Playable ZIP](https://raw.githubusercontent.com/masong0508-lab/danny-steel-sprite-intro/66d493610f5914dbf974ec77fc8eaec54f7e6e14/dist/Danny-Steel-GBA-Playable.zip) · [Checksums, performance, footage and source-matched workflows](CODEX_HANDOFF.md#street-combat-presentation-and-controls).

Give an adjacent rival one **A** press to start fighting. Both players stay visible across the seeded street, with the action and contact sound tied to actual game input. **R** switches stance during the fight. **B** jabs, **L** kicks, **A** counters and **START** exits. A linked jab and kick have distinctive poses and stagger. Rounds run continuously and **B TALK** recalls the existing street outcome. The Park Shed has its separate tactics and Coach Drill.

The [same-input Badge Lord comparison](screenshots/badge-before-after.mp4) and the [uninterrupted fight](screenshots/street-quick-start.mp4) show the practical differences. [Technical handoff](CODEX_HANDOFF.md#street-combat-presentation-and-controls).

## Earlier half-refresh release

Verified source [`12c94454`](https://github.com/masong0508-lab/danny-steel-sprite-intro/commit/12c94454fb2e9b383ce41b3f341bbb7e74260aad) is published at [`2ccd0953`](https://github.com/masong0508-lab/danny-steel-sprite-intro/commit/2ccd0953f90b6bfba1c1d8d15698999d1aef9de3). ROM SHA-256 `b27d53f00b17da761183f84d6f0b4ab531bd36026e7b180ff7626a12d25f0e3f`. [Verified release, files, checksums and workflow records](CODEX_HANDOFF.md#verified-release-on-december-3).

## December 3 — follow the fight through the street

During campaign fights, the camera now tracks Danny across five shoulder positions in the actual seeded street. Moving the camera changes the near and far scenery and the wall depths used to hide each fighter. The fighters have individual costume geometry and exact native pose playback with a live polygon fallback. Danny can link a landed jab into a kick. The Park Shed hosts an optional two-round sporting encounter and a Coach Drill assignment. Press **R** at the first tactics menu to take the assignment, then land a jab and linked kick.

The new continuous input recordings include Ratio Rat, Badge Lord and Lore Warden, plus a separate two-round park route. The same moving street benchmark rose from 9.955 to 29.864 displayed FPS in mGBA. All three active street bouts and the moving ring benchmark reached 29.864 FPS with a maximum complete presentation interval of two VBlanks. The [continuous Park Shed footage](screenshots/park-coach.mp4) also shows the coaching assignment. The [technical handoff](CODEX_HANDOFF.md) contains the renderer details, reference study and build procedure. See the [cartridge footage](screenshots/combat-bouts.mp4), [per-encounter measurements](screenshots/combat_cadence.txt) and [park verification](screenshots/park_spar.txt).

## Earlier candidate — encounter-local street combat and Codex transition

Owner direction: ordinary battles must take place at the actual encounter
location, combining the real city pixel art, layered scenery and 3D geometry.
The fighting style should evolve toward gritty Virtua Fighter / King of
Fighters-like action; the boxing ring is only for possible optional sport,
job or mission content. Preserve all routes, art and saves.

Read [CODEX_HANDOFF.md](CODEX_HANDOFF.md) first for the concise requirements,
verified metrics, Star Cruiser evidence, implementation details, exact test
commands, release gates and next steps. The new candidate uses a location-
bound fixed street camera, shared city painter and exclusive backdrop-cache
lease, with live rain and polygon fighters. L adds a separate timed kick.
No additional persistent RAM or save fields; existing ring and ROM cache
are retained. The first street iteration does not yet implement moving
parallax, per-fighter world occlusion, unrestricted movement, throws or
an optional paid sport/job mission. Fresh integrated verification and FPS
measurement remain required.

## Previous pass — shoulder camera and exact arena-room ROM bank

Base `8960478380e52646113f3eb98200f5c5ea2de1ab`, publishing source `2714c40`. All three previous workflows
passed. The first moving combat cartridge measurement was **6.769 displayed
pages/s**, 68 pages in 600 video frames, maximum complete gap nine VBlanks,
600 simulation ticks, x=-44..44, zero dropped samples. This is the baseline
to improve, not a claim of 30 FPS. Opening and exploration cadence remain
29.764 / 14.932 / 28.968 / 17.421.

The new camera shifts to a more pronounced shoulder offset while retaining
the old bounded lateral interpolation. Opponent windup gradually shifts the
body, draws back the striking arm and raises the fist before the unchanged
contact interval. A compact HUD countdown is driven by the actual attack
clock. No timing, reward, input or save format changes. The camera and
windup use original native code; no additional third-party assets.

Bake static room pixels from the real game painter into 19 distinct
camera views times three rivals. The 92-byte aligned pose map plus 57
native 240x111 room bands costs 1,518,572 ROM bytes, zero persistent RAM.
The live fighters, shadows, hit feedback and HUD still render dynamically.
The exact cached-room path uses the existing synchronous DMA3 copy; no
additional framebuffer or visible resolution reduction. Unsupported camera
poses fall back to live polygon room drawing. The offline exporter and
build dependencies are checked in; host CI compares the bank with the live
painter over every reachable transition (189 checks). The ARM build and profiler passed for c97c8e8, and its host preview passed;
the capture workflow was cancelled. The speed improvement remains unmeasured.
The previous fully verified source and ROM remain available.

## Verified previous pass — oriented fighter limbs and exact mesh reciprocals

Base publisher `e0062138dbe3357c5e3d7cf68f44ba30398c2b69`, verified source
`a917d58515feca24ed69db7234dc49d9b8126f84`. All four prior workflows
passed ([build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47118864768),
[capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47118864744),
[profiler](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47118864772),
[rotoscope](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47118864903)).
Actions archive 15730015325 SHA-256
`55838f59ac3df66e458fa634e6bc8889f4ec762b05c5f7f408bccb3e8b0ea325`.
The verified ROM is 6,432,348 bytes, SHA-256
`7fd7053eed2fdddf9af59459287e61a20336b28e4e3b3219275fe93ac963130a`,
CRC32 98b07d56, matching capture and the package member. Both ZIP CRCs
and the cartridge header checksum pass. The playable ZIP is 1,806,287
bytes, SHA-256
`1b81d9bc9ab8e7219c568e6a847dcbfcb26f60787b3ff0d2183c86e28b9b7c5e`.
The full opening capture recorded zero dropped inputs.

This pass fixes the horizontal-section geometry used for slanted
fighter limbs. Each limb now has a bounded Q8 perpendicular frame
derived from its own axis, two tapered octagonal cross-sections, and
closed end caps. The original solid furniture/body renderer retains
its geometry, face order and culling. Both solid types share one
projected prism painter and the existing near/far clipping path.
Legs have distinct knee joints and tapered calves/thighs. Punches
retain the same fist when damage increments at contact; a counter
gets its own short extension. Two gallery views cover contact and
withdrawal. The simulation, contact volumes, rewards, controls, story,
rotoscope content and save bytes remain unchanged. No new framebuffer
or persistent RAM allocation.

For the anchored overworld mesh projection, add a 449-word Q18
reciprocal table (898 ROM bytes) and one exact correction. This
replaces two signed divides per projected vertex for scales <=115,
with the general division fallback retained. Since |numerator| <=
2048*115 < 2^18, the floor-reciprocal estimate differs by at most one.
The standalone helper passed 211,497,858 exact signed division
comparisons and 35,936 limb-axis checks under local GCC ASan/UBSan.
The checked-in integrated tests also verify every reciprocal entry,
all town scales, 496 projected limb poses and the existing renderer
and campaign gates. Actual GBA performance, stack use and full game
visual quality still require fresh CI. The existing read-only mGBA campaign
probe now has a combat route: ordinary controls walk to Ratio Rat, enter
the fight, retreat and traverse both lateral extremes in a 600-video-frame
window. It verifies mode-4 presentation, active combat state, unchanged
focus/damage/progress during the safe sample, zero dropped inputs, and
safe exit without a win. Report page changes/s and complete frame gaps
separately from exploration. This is a moving combat benchmark at safe
range, not a punch-heavy benchmark or real hardware result. The route passed on the cartridge, producing the 6.769 FPS baseline
above and publishing its source-matched log, input trace and scanouts. No new
Star Cruiser ROM extraction or raw code/assets in this pass.

## Verified previous pass — shared combat position, recoil and world instances

Start from main publisher `06fe5efb2a82156b990f0300c1dfd56646c1cdbd`. The previous sidestep source
`8e28432b373d9d6bac480185fffc03e7474b3396` passed
[build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47116433129),
[capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47116433046),
[ARM profiler](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47116433031) and
[rotoscope](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/47116433173).
Downloaded Actions archive 15724488127 SHA-256
`224c05dc132f59fff414388fd3f9e76f81fa704fa4e2e15ea82d1ac24d9f2eeb`.
The ROM (6,430,636 bytes) has SHA-256
`947df9331df6cd1b3ec47541241881d262fe552edd51c6c4b79ea009f0d745f3`,
matching the emulator film and packaged ROM. Both ZIP CRCs and GBA
header checksum pass. Playable ZIP (1,805,938 bytes) SHA-256
`82ee9319b383de17e8dc41502d6941a37cc4389fcb62373310046243a98209fd`.
Ordinary cadence remains 29.764 opening, 14.932 town, 28.968 standing,
17.421 walking. These are not a measurement of combat.

The new combat source uses shared interpolated x/z positions for both
the mesh root and contact checks. Eight-tick lateral and six-tick depth
transitions retain the three stance destinations and two depth limits.
Held direction repeats at the next completed step; strike buttons
remain edge-triggered. Incoming jabs check the actual interpolated
position at contact, so beginning a late sidestep or retreat no longer
teleports a hit box. Punches require centered, close contact, within
the existing open window. The radius/depth bounds are authored simple
contact volumes, not triangle collision or free-roaming physics.
Eight-tick impact states distinguish a landed hit, counter, guard
absorption and received hit. Recoil shifts torso/head/arms while feet
remain rooted, and stride spacing changes during steps. The HUD gives
actual result feedback. Aliases of page/choice are reset at both
combat boundaries, no extra save data or Story bytes. FACTS/CARE
timing, rounds, rewards, encounters and exits remain unchanged.

Share the town furniture's ROM model tables and depth-sorted part
painter with the arena by introducing world-coordinate mesh instances.
The existing town wrapper retains unit scale, original origin, camera
and shadow. A scaled bench and information board are placed behind
the ring in its own camera coordinates. No new art bank or framebuffer.
The arena's initial background fill now omits 49 opaque HUD rows
(11,760 commanded pixel stores); no measured FPS claim. Added five
gallery poses for midstep and impact states. The exact checked-in
pure movement helper passed 3,402 contact comparisons and four
impact clocks under local GCC ASan/UBSan. Integrated tests exercise
late moves, held input, contact and full guarded renders; new 96
instance views and three unit-instance comparisons extend the old
mesh tests. All four source workflows passed and the cartridge
identity was independently checked as recorded above. Actual combat
cadence still needs a dedicated measurement.
No new Star Cruiser code extraction, original assets or footage
changes in this pass.

## Verified previous pass — interpolated combat sidesteps

Starting at verified main publisher 77c3b243d58a46eadb440b1b08005a36ac735927. All three previous workflows passed for d02e788. Add eight-VBlank interpolated lateral movement and proportional camera yaw, reusing the transient animation byte. Keep the existing target-stance hit rules for compatibility; this is visual interpolation, not continuous physical collision. Movement inputs during the short transition are ignored. Reset the animation state at round and fight boundaries. Add a real story_tick/render regression for all intermediate positions. No original assets, campaign paths, or save fields change. All four workflows passed; matching ROM identity recorded above.

## Verified previous pass — shared Q14 mesh pipeline

Base: `335d3ac359b912be2305545627e82abcff12687a`, verified brawler release source
`1c086b8885b9f40258cdd67ad202523ad5b0262b`. All four main workflows passed.
Downloaded ROM matches the capture SHA-256
`93018697a0bc9597d4c23125a88ec5cb67d3453abcaa84032abc8a5dbec1b7a6`,
6,422,320 bytes, CRC32 4a5a8407. The playable ZIP is 1,800,982 bytes,
SHA-256 `8b02d9e92a6ea0a35fab6dd392c22ba278e2e8583da71a1f59cf541001029e0b`.
Ordinary measured cadence remains 29.764 opening, 14.932 town, 28.968
stationary first person and 17.421 walking. These are baseline measurements.

Further private inspection of the supplied Star Cruiser ROM: the 256
signed words at 0xb220 agree within one unit with 16384*sin(2*pi*i/256),
with cardinal entries 0, 16384, 0, -16384. The block at 0xadb6 builds
nine matrix coefficients using sine/cosine values; at 0xae94 it composes
matrices by nine groups of three signed multiplies and two adds, followed
by LSL.L #2 and SWAP (Q14 arithmetic rescale). Absolute calls at 0x221e
and 0x2224 establish that the two routines are used together before
model-data access. This is verified static arithmetic evidence, not a
complete trace of the original game's overworld or exact port of its
renderer. No original ROM bytes, models or patch material are included.

New native code independently generates a 65-entry quarter sine from the
mathematical function; symmetry supplies all 256 angles. The matrix and
optimized yaw paths share signed Q14 rescaling. The polygon engine now
clips faces and lines in camera depth, uses canonical intersections for
shared edges, projects in-frustum vertices once, and advances active
scan edges in groups between vertex rows. The brawler camera rotates the
room and fighters together on sidesteps; its existing combat rules and
discrete stances are retained. Town lamps, benches and information
boards use local solid meshes, anchored and scaled by the existing
world billboard projection, sorted by part depth, rotated with facing,
and contained within the original wall-restoration radius. These props
are not a full world mesh replacement, and per-object wall occlusion
still uses the existing depth of the anchor. No second framebuffer,
persistent RAM allocation or save changes. Original prop painters remain
as fallback, historical golden comparisons remain intact.

Local scalar-canvas harness, compiled with ASan/UBSan: 20,736 generic/
fast matrix comparisons, 3,312 exact reference scan-conversion
comparisons, 1,296 mesh-prop views and near/far clipping, plus 2,160
brawler frame renders and an active two-round win. Checked-in tests use
the real canvas, in addition to all previous regressions. Full GBA
build, capture and profiling remain pending; do not claim new FPS or
full engine transplantation until measured. Next: world-coordinate mesh
instances, a combat cadence probe, more coherent actor joints/impact and
continuous combat movement.

## Verified previous pass — native projected brawler / Star Cruiser study

The owner requested a more genuinely three-dimensional game, with an
over-the-shoulder active brawler instead of the timed projectile arena.
Start from main `8138fd485512e5ae57594da0535d70b628f41524`, publisher of the all-green 2a9ec1b
release. All four source workflows passed for 2a9ec1b; ordinary cadence
remains 29.764 opening, 14.932 town, 28.968 standing and 17.421 walking.
This source passed all four main workflows and its matching ROM was verified as recorded above.

Inspected the user's supplied translated Mega Drive cartridge privately:
786,432 bytes, header SEGA MEGA DRIVE / STAR CRUISER/MD, reset vector
0x246, matching header and computed checksum 0x598c, SHA-256
4648ddc96de0d07c2a88e91fa9aca68b88fea9a410686889078f3ace88d9c247.
Preliminary LLVM M68k disassembly identified signed three-term
multiply/accumulate sequences near 0xaef2–0xaf7e, consistent with matrix
arithmetic, and VDP address setup near 0x414a–0x4155. These are leads,
not a fully traced renderer or a proven call graph. No ROM bytes, code,
art, English patch or game data have been copied into Danny. The Genesis
68000/VDP execution environment is not the GBA ARM/Mode-4 environment.

Implement the first original native integration: Q12 reciprocal-depth
perspective projection (449 entries, 898 ROM bytes), bounded convex
scanline spans, camera-facing bevelled 3D solids, projected room/rails,
inverse-depth ground bands and articulated Danny/rival bodies. The player
is seen from behind, with the red jacket and bag; the three existing
rival identities use their own silhouettes and palette. The existing
town floor renderer now uses the shared exact integer ground projection
helpers, retaining the independently verified 240-column renderer and
all earlier geometry/golden tests. This is the start of a mesh bridge to
the existing perspective system, not a full transplant of Star Cruiser
or conversion of every town object to polygons. No added framebuffer,
z-buffer, persistent RAM cache, heap or new save bytes. Bounded convex
parts use stack-local geometry; actual ARM stack/cycle costs must be
verified before claiming speed.

The production fight now requires active close-range centered punches
(B, contact after four VBlanks, 12-tick attack cycle) or timed A counters
during the rival's physical jab. D-pad left/right sidesteps, up approaches,
down retreats. The opponent windup/recovery and aimed glove follow the
existing 30-tick attack clock; a passive retreat cannot award a victory.
Four successful contacts win a round, two rounds win the encounter.
Retain FACTS' 15/24 timing and focus restoration, CARE's 12/30 timing and
single-hit guard, EXIT and START safe exit, all pre/post win masks and
the optional quest dialogue. The transient combat range/damage/punch use
existing mutually exclusive movement/editor bytes. Legacy art stays in
the source; ordinary GBA no longer calls that old backdrop/projectile
painter. The low-resolution fallback remains for compatibility.

Local C harness linked the exact new projection/arena/rules helpers to
scalar canvas primitives and a minimal Story stand-in. ASan/UBSan passed
2,160 guarded renders and an active two-round bout. This was NOT the
integrated GBA renderer or physical hardware. The new production test
uses actual story_tick and hd_canvas for projection, reach, closed and
side misses, passive survival rejection, active exit, and all 2,160 poses.
Existing encounter tests now require active wins while retaining all
story and save milestones. Three new gallery frames exercise punch,
incoming jab and retreat. The original cutscene/cache content remains
unchanged. Full source-matched host, cartridge, capture and performance
gates are pending. The battle system is a first prototype with discrete
stances and simple convex parts, not yet a free-roaming collision mesh.
Next: measure real ARM combat cadence and improve continuous movement,
pose silhouettes, staggering, sound/contact feedback and room geometry.

## Verified previous pass — canonical material lookup and continuous wheel rotation

This pass starts from main `8489c70d8a59e2d00b45a5df6a5937fb857cbbb4`. Review the most recent
three-car and first-evening releases below before modifying them.
All three previous source workflows succeeded for `f685a138`.
The 6,549,576-byte downloaded ROM matches the capture and both
checksum manifests; the 1,803,392-byte playable ZIP passes its CRC checks.
The cartridge header and Nintendo logo bytes also agree with earlier
verified releases. The standard cadence remains 29.764 opening, 14.932
town, 28.968 stationary first person and 17.421 walking page changes/s.

For moving first-person rendering, combine the immutable material class
and texture-bank index into a 16-bit canonical descriptor. The 1,920 map
cells and one out-of-map sentinel occupy 3,842 bytes of cartridge ROM,
with no extra persistent RAM. The existing seeded coordinate transform
already stores the canonical index; expose it directly instead of repeating
the map/road/landmark/foliage classification at each floor tile boundary.
Keep the original map classifier in host builds, including the historical
core-map override. The generator reads the existing city/landscape maps
and road, landmark and soft-material atlas indexes. CI regenerates the
table and compares all 405,504 live material descriptors (192 layouts,
66 x 32 cells including the border) against the original classifier,
then runs the existing full-frame golden comparisons. Floor projection,
dither, shading, water animation, clipping and art remain unchanged.
The new cartridge and stage profile are required before claiming faster
presentation; no all-game FPS increase is asserted.

For the three-car shot, replace the old absolute-screen-position/radius
rim phase with independent rear/front angular travel. Integrate each
measured key interval against its mean projected radius and interpolate
the phase in Q8 ring steps, including the original smaller front rim.
This removes the reversal at screen x=0 and does not invent any new
vehicle body, window, axle or tyre contour. The exact new helper was
compiled locally with GCC AddressSanitizer and UndefinedBehaviorSanitizer;
238 track intervals for both hubs advanced monotonically, including all
offscreen portions. The checked-in traffic test additionally exercises
the four origin crossings, exact synthetic constant-radius examples,
malformed-bank cases, all 164 live frames and locked pavement/sky.
Three extra gallery views sample the pearl sedan at pictures 135, 141
and 147. Rebuild the TRF3 bank and retain the 164-picture shot, the
508-tick insert clock, palette, memory limits and two-VBlank cadence.
The rim animation is an authored refinement from the retained measured
tracks, not a new comparison with the inaccessible original private
footage. Do not publish the footage. No campaign, workshop, save, music,
dialogue or existing scene/track keys are removed or replaced.

The candidate remains subject to the normal main build, capture,
rotoscope and native ARM profiler checks. Keep the previous fully
verified package available until the new results and artifact agree.

## Owner-filmed three-car pass

The opening's sun flash now cuts to a locked wide view across the road.
The dark SUV is already passing when two different pale sedans enter in
succession. Danny's sign and hood cast a fixed shadow into the lower
foreground. The roof shapes, windows, lights, body tips, wheel centres and
apparent wheel sizes come from the owner's new street take. Panel colors,
rim details, shop signs, parked vehicles, clouds and pavement are game art.
Offscreen hubs and body tips are extrapolated until visible.

The source video is 1920×1080, 165 pictures, approximately 5.50 seconds.
The shot uses pictures 0 through 163 at two Game Boy Advance video frames
per picture. The one-picture tail trim puts all three passes inside the
existing opening clock. Private footage, audio and working analysis images
stay outside the public repository.

TRF3 stores the locked backdrop once and restores each car picture using
the existing bounded word-span decoder. The source-only bake verified all
164 pictures in reverse order and used 276,772 of 409,600 bytes. The
90-picture sun bank remains 735,828 bytes. Native tests verified 14
independently located wheel centres, 163 consecutive motion changes, the
stationary near pavement and sky, malformed bank rejection and the
508-tick opening clock, including pause, skip and late caption reads.

[Cartridge build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46959627873),
[mGBA capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46959627723)
and [rotoscope regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46959627747)
passed on main for source `f685a138c1de061f6853d2d4fd07094777e23961`. Publisher
`c480ca6a48ecf5c44b6d52351270c5fcd6ad1497` contains the 6,549,576-byte matching
ROM (SHA-256 `c2f6a52ea0bca303897e8df09f491b043cb547e77d8a743374705241a5947f62`) and the
verified playable ZIP (SHA-256 `cab0508d8c3037ccc5b6ff562c169e577301dcdab8a4cd01c37a69d67d8799f6`).

The [silent opening excerpt](screenshots/profile-to-traffic.mp4) runs
10.514 seconds and spans source scanouts 481–1108.
mGBA recorded 90 page flips in the 180 portrait intervals and 165 in the
328 street intervals, including a boundary flip. The longest complete flip
interval was two video frames. The exported video contains all 164 street poses. The full opening recorded zero dropped inputs.
For the next visual review, compare the late, right-edge rear-quarter view
of the second sedan against the uploaded take at native display size.

## Profile turn, sunlight and the locked traffic shot

The opening now turns Danny from a side profile to the measured portrait at
picture 70 while the original camera pulls back. A small solar core clears
the actual moving cardboard edge before the single flash. The cut holds
Danny's shadow at the outline traced in street picture 80. The near silver
sedan uses the existing wheel and bumper tracks, with connected body panels,
subpixel edges and round wheels. A second, darker car crosses the far lane.
The early profile, vehicle panel correspondence and far-lane pass are
authored from the retained geometry and the owner's description. The private
source clips were unavailable in this workspace.

The 90-picture portrait bank occupies 735,828 of 786,432 bytes. The
103-picture traffic bank occupies 282,707 of 409,600 bytes. All pictures
round-trip through the cartridge decoders. All 102 pairs of consecutive
street pictures have moving vehicles and identical lower foreground.
The capture workflow exports a silent MP4 of the turn and street cut from
the native mGBA frame sequence, with a second of the dance at either end.

[Build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46954847347),
[capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46954847370)
and [rotoscope regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46954847288)
passed on main at source `f8162c7eb478d5fb7e1eb67d434fc2857f7d8865`. The playable
publisher is `8d5925eb078eee6946c46635c322534833613983`. The 6,551,664-byte ROM
and the mGBA film share SHA-256 `7c32972c4253e1d64e72c74137cb7f316c32745a4b2784345850f7b99987bf51`.

The [review clip](screenshots/profile-to-traffic.mp4) covers native frames
481 through 986, lasts 8.472 seconds, and has SHA-256
`1c1cdc5c9443cd6e0078a625095ffb922d69d3cf960fb8737153eaf784f54303`.
mGBA 0.10.2 presented all 90 portrait and 103 street pictures at two video
frames per picture. The full opening had zero dropped inputs and emulator
errors. If the owner supplies a new take, measure the visible roof, rear
window and wheel contours against that footage for the next pass.

## First-evening workshops

This pass starts from main publisher `3377985`. At Potheads, B opens the job
board with the staff room selected. All fourteen existing workshops can be
tracked and played before the opening errands. Finishing a tracked opening
job clears its waypoint and uses the existing one-time reward and slot save.
Illustrated stories, the clinic, the rescue and both cameras retain their
existing interactions. No save migration or art bank is required.

The host input regression walked to all 14 workshops in each of the 192
layouts, completed the staff-room job on each layout and checked one-time
rewards and urgent-story priority. In mGBA 0.10.2, world 162, the player
finished the staff job with zero core flags, earned the letter, stamp and
promise, played the laundry, saved, reloaded and replayed. The slot kept both
workshop bits (0x0201) and the earned reward. The runtime and campaign probes
reported zero dropped inputs or emulator errors. Town presentation measured
14.932 page changes/s and first-person walking measured 17.421 on the standard
capture routes.

[Build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46949981292)
and [capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46949980968)
passed at source `98476fd6c35565c54e4ea8fe0346617c23b51cf4`. The playable
publisher is `67b029ef5f40cefe47ccb471da924036c12e145b`. Its 6,550,944-byte
ROM matches the capture, package member and checksum manifest, SHA-256
`677b79115fa764a911b40c037bd2ce417093a2674e1c65db60a830ded65bd89d`.
The 1,886,264-byte playable ZIP passed its CRC check and has SHA-256
`f22ba7f7c0a1267567a330338446c8861abf4f71e8f350e63a59cb3dd95ca02f`.
The next gameplay pass should playtest how readily a first player finds a
second job after signing out. All fourteen jobs currently use dial, timing and
direction challenges.

## Previous pass — letter/phone acting and scalable gallery

Continue directly from main `a24eb4b7cebd5124ba1a9559c6e9cec0ce128e8d`, publisher of the creative-cutscene
build. First fix the failed gallery step without changing ImageMagick's
resource policy or deleting previous captures. The old single 3-column sheet
outgrew the height limit after five new images. The new script validates
each full-size authored PNG, preserves it, and builds an indexed set of
72-frame pages (6 columns of 240x160 thumbnails, at most 1488x2016 pixels).
The first page retains the original contact_sheet.png filename. A local
run with 301 synthetic full-size frames generated five bounded pages.

The letter scene retains its envelope and counter location; Danny's
existing right sleeve is driven to the paper over 25 ticks after arrival,
rather than superimposing a disconnected skin line. The counter now has
a bevel and contact shadow. In the phone-message scene Danny first walks
to the existing mark, then raises a small, shaded handset in his connected
hand over 30 ticks; the screen and fingertips follow the same wrist
anchor. The general prop-arm painter is shared with the rooftop without
changing its geometry. No story flags, saved content, dialogue cue timing,
audio, opening cache or source-guided dance keys change. Five new gallery
views record reach/contact and low/raising/reading the phone.
The local pure-motion oracle passed 2,048 bounded pose checks with
ASan/UBSan; the integrated tests check actual hand/phone pixels in 28
rendered scenes. The new build and capture must complete before calling
this release verified. These are authored animation refinements, not
new footage-derived rotoscoping.

## Previous pass — creative cutscene acting and art

Continue from the verified bus/café release and its main publisher
`a1981809b19dfd57c832778d6f8453512246b8a7`. The rooftop painting shot now has an authored six-stroke
motion track, a connected right sleeve/elbow/wrist and a brush whose tip
drives the partial mark. The six original mark endpoints remain, but
their contact beats finish by tick 188, before the existing reaction
cut at tick 192. Danny shifts toward the canvas, withdraws the brush
and returns to a grounded rest pose. Close-ups retain completed marks.
The rehearsal and already-finished painting do not add new marks.
The turntable uses concentric grooves, a rotating label and rim highlight,
a fixed spindle, and a connected pickup arm. These are authored game-art
motions, not a new source-video rotoscope or audio-synchronized playback.

The interior painter now fills only wall rows 10–87 instead of 0–111,
omitting 8,160 overwritten pixels per interior draw. Existing ceiling,
panel and floor fills still cover every native pixel. This is commanded
draw-work savings, not measured GBA FPS. No additional persistent RAM,
palette, source dance frames, save format, project reward or scene timing
change. Five additional native gallery views show the brush contact,
working/settled poses and record phase. The standalone motion test passed
under GCC ASan/UBSan: 512 brush ticks, 72 contact samples and 512 vinyl
samples. The exact-source [GBA build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46714590158)
passed at `16aaa2c11a769857415cf1ea3aeb784c1233e184`. Host logs confirm the
motion and integrated cinematic tests passed. The [capture workflow](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46714590164)
completed gameplay and opening checks with zero runtime failures, dropped
inputs or emulator errors, but failed at final contact-sheet generation
(ImageMagick width/height policy). It did not publish its new gallery.
The capture's ROM SHA-256
`e84ee610608734f32bf6614420b5f53117b371b003a1979047396bf695deb5de`
matches the build (6,549,276 bytes). Ordinary measured page changes/s:
opening 29.764, town 14.932, stationary 28.968 and walking 17.421.
Static IWRAM 24,264 bytes and EWRAM 190,768 bytes remain within limits.
The build published a ROM, but the full release gate was not green; the
last all-green playable package remains af18c16 until the corrected
candidate completes both workflows. No new private source footage was used.

## Verified previous pass — street cutscene motion and art

The user requested renewed cutscene and artwork work. Start from the
verified visibility-span source and its main publisher `00b120ce40c519b93d24fcc8c369922ce95881df`.
The native bus scene has a left-facing, stepped roof/body silhouette,
sloped windshield, window reflections, seat silhouettes, a route display,
hub spokes, coherent lights and wet-road contact. Wheels follow travelled
distance rather than elapsed time and stop at the existing arrival tick
116. Two door leaves retract across the full doorway through tick 152,
retaining the narrative timing and Danny's existing blocking/reaction.
The café passer now traverses the full screen with articulated leg/arm
motion, grounded shadow and shoulder bag; the wrap occurs offscreen.
Existing scenes, dialogue beats, original rotoscope source, music, story
progression and saves are unchanged.

The dusk painter no longer fills ground rows that the street/roof callers
always overwrite: 11,760 or 13,920 pixel stores per draw, respectively.
This is a reduction in commanded work, not a measured cartridge FPS claim.
The local new street-motion header and test pass 221 timeline ticks,
121 clipped positions and 530 passer samples with ASan/UBSan using a
separate scalar drawing harness. A standalone contact sheet was visually
reviewed; it is not a full game screenshot. CI links the same test against
the actual native canvas. Four new gallery frames cover approach,
parked/closed, opening and open doors. The exact-source [GBA build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46657811949)
and [emulator capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46657811997)
both passed on `af18c16ec323f51dea1f2c6d770458bcd49ff7ae`.
The 2,270-frame opening capture reports zero dropped inputs. Ordinary
presentation is unchanged: 29.764 opening, 14.932 town, 28.968 stationary
first person and 17.421 walking page changes/s. The downloaded Actions
archive 15492977228 (3,793,676 bytes) has SHA-256
`688c9630fd5917caaf360f2c939e435a32d80b34e5defeecd94d610ff7d01128`.
The 6,547,828-byte ROM has SHA-256
`585eed53683e84367a9056dd9d93ae60d80e5082946851d5dd31e13f4f37ad8e`
and CRC32 58624840, matching capture. The 1,883,832-byte playable ZIP
has SHA-256 `88111aeffceb9c19f0947a4a699372fe595eec9ef2c57fb0756b4de3501236a3`.
Both archives pass CRC checks; the ROM member matches the standalone,
source stamp, checksum manifest and GBA header/title/logo checks.
Delivered as Danny-Steele-af18c16.gba and Danny-Steele-af18c16-Playable.zip.
Original private dance footage was unavailable; no new source-video
rotoscope work is claimed.

## Verified previous pass — exact visibility span reuse

Continuation starts from verified source `9bb30c6` and its distribution /
capture successors on main `3e154066fe2e7be05179a1452992733415182573`. The floor renderer's 60
scanlines formerly traversed all 45 rays every row to merge the uncovered
spans. Its depth limit decreases monotonically. Rebuild the same spans only
when the limit drops below the greatest depth that is still hiding floor.
The small stack-local plan has up to 46 byte boundaries, two unsigned
fields, and no persistent allocation. The ordinary-code rebuild avoids
growing the IWRAM pixel loop with a second copy of the ray-scanning routine.
The original exact pixel shader, floor dither, parity, clip edges, wall
depth and foreground occlusion remain unchanged.

The standalone helper and regression test ran locally with GCC address and
undefined-behavior sanitizers: 4,096 synthetic ray layouts, 245,760 rows,
58,982,400 independent per-column comparisons and zero discrepancies.
The plan rebuilt 64,003 times instead of 245,760 scans across those
synthetic fixtures (73.96% fewer scans), not an actual-game FPS estimate.
The host CI repeats this oracle and the original full-frame golden checks.
All three main workflows passed for source
`84d520446caee7c22c327438f17e8363eb0289b7`:
[build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46655720312),
[capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46655720434),
[profiler](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46655720649).
The host log confirms 58,982,400 coverage checks and 64,003 rebuilds.
Ordinary walking page changes/s rise from 16.126 to 17.421 (162 to 175
pages in the 600-frame window); maximum complete gap drops from five
to four video frames. Opening 29.764, stationary first person 28.968 and
town 14.932 remain unchanged. The instrumented walking route records
174 complete samples without skipped generations; mean floor cycles fall
from 473,413 to 375,450 and total renderer cycles from 799,690 to 701,488.
These are route means, not same-pose paired measurements. Static IWRAM
24,264 bytes, EWRAM 190,768 bytes, and all existing gates pass.
The capture records 2,270 video frames, zero dropped inputs and zero
runtime failures. Both opening insert phases retain their two-VBlank cadence.

Publisher `00b120ce40c519b93d24fcc8c369922ce95881df`. Actions archive 15491503759
(3,791,773 bytes) SHA-256
`f6f10fc2033afaab903009c454eae14d77e7a67035db1f2eef1f3d884b8de6eb`.
The ROM (6,546,948 bytes) SHA-256
`4d538e64bd4402db2d6d21364fd68c0f8a0dbb6876faf7d0db4477568f68f0f4`,
CRC32 de4a5652 matches the build and opening capture. Playable ZIP
(1,882,444 bytes) SHA-256
`0adcce004b39b4a5885ce4d82880660518c0455cd7f918daf83e1adb37b8a7a0`.
Both archives pass CRC checks, source stamp and checksum manifest agree,
the ZIP ROM equals the standalone bytes, and the GBA header/title/logo
are verified. Delivered as Danny-Steele-84d5204.gba and
Danny-Steele-84d5204-Playable.zip. No new cutscene art in that release.

## Verified previous pass — short road-span batching

Continuation begins at main `f2b6c1236e538d3f611bab32a2697783ac2143b9` (publisher of verified 430399a).
The instrumented walking profile identifies the floor/material stage as
509,484 of 841,746 mean CPU cycles (60.5%). The original road/landmark
batching only admits clipped spans at least five pixels wide. Extend this
exact fast path to two-, three- and four-pixel spans, using bounded direct
byte stores rather than the general rectangle painter for those spans.
Move the invariant fixed-coordinate seam check out of the inner loop.
The original scalar path remains for a single pixel, seam texels,
unaligned camera origins, and other materials. Preserve the same 17-pixel
road dither, original far sample parity, occlusion and all art data.

An independent enumeration of the projection geometry without map or wall
filtering found 103,641 two-to-four-pixel runs among 178,613 eligible
non-seam runs across the quarter-tile offsets, axes/signs and 60 floor rows.
This is opportunity counting, not a measured reduction in ARM time.
A local standalone C fixture using the exact new short-span helper passed
171,360 full guarded row comparisons under address/undefined-behavior
sanitizers. The checked-in floor-run test repeats those comparisons with
the generated dither table; the complete original golden-image and
campaign gates remain required. No added runtime allocation. The ordinary
GBA linker must still satisfy the existing 24,576-byte IWRAM limit.
All three exact-source workflows succeeded for
`9bb30c6c2bc1bf12790c3599215ce721f3a96134`:
[build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46653995676),
[capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46653995507),
[stage profiler](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46653995635).
The build logs confirm 171,360 short-span fixtures, 49,152 dry-view fixtures,
360 sky-refresh comparisons and the 3,456 original golden frames passed.
Static IWRAM fell from 24,328 to 24,304 bytes; EWRAM remains 190,768.
The opening cache sizes remain unchanged. The complete film contains all
2,270 scanouts, zero dropped inputs and 90/103 pictures in the two inserts,
each at 29.864 page changes/s. Runtime probe reports zero failures/errors.

| Metric | Prior 430399a | Verified 9bb30c6 |
| --- | ---: | ---: |
| Ordinary walking page changes/s | 15.231 | 16.126 |
| Instrumented walking floor mean cycles | 509484 | 473413 |
| Instrumented walking total mean cycles | 841746 | 799690 |
| Ordinary stationary first-person page changes/s | 28.968 | 28.968 |
| Ordinary town page changes/s | 14.932 | 14.932 |
| Ordinary opening page changes/s | 29.764 | 29.764 |

This is nine more displayed pages in 600 video frames, about 5.88%.
Instrumented sample counts differ (153 versus 160), so these are route
means, not paired same-camera draw costs. The diagnostic ROM and ELF hashes
are `637487f6bcb366103e81453a39f73f14876b72f408a7025aa6d8cafeeda84371`
and `0b1789ca34b9057fa91baf2c4adbbca9ac2b519163945b22e4527cc7db31e713`.
Do not deliver the diagnostic ROM.

Publisher `42e09a225fc9de07ae7e60e637ea6aa337ea4bc3` and capture successor
`3e154066fe2e7be05179a1452992733415182573` preserve the verified source. Actions archive 15491262858
(3,791,932 bytes) matches SHA-256
`81886d8e1ebdeaa4a58397386f0f876e025910ea4ad9765a50b08f33d9bd4ef9`.
ROM (6,546,844 bytes) SHA-256
`3309932539e1608ecc0cceebf7e589efe3f5ca7d2ca5b9bed3f656f70cc985f1`,
CRC32 af20ed0b, matches build and capture. The downloaded standalone and
ZIP member are identical, both ZIP CRC checks pass, and the manifest,
exact source stamp, GBA logo (compared to the prior cartridge), title and
header checksum are verified. Playable ZIP (1,882,407 bytes) SHA-256
`c1decd8d5c15edfb5a3fdcee8d8d8a2ec7823ae72329f567cdc2983e6919abd4`.
Delivered as Danny-Steele-9bb30c6.gba and Danny-Steele-9bb30c6-Playable.zip.
No original source footage or art keys were altered. The remaining visual
priority is the fast cloth/limb turn; the private footage is still unavailable.

## Verified previous pass — dry sky refresh and main ARM profiling

Continuation begins at main `e686fd7f98b4286effb4d1e0f050b33f6d5a3514`, the publisher of the verified
`44cf49b` ROM below. The current source change reuses the dry, exact-camera
lower environment band (native rows 80–139) when only the sky key changes.
The existing full sky and wall pass still runs, and the lower band retains
its original opaque wall/floor pixels. The cache's upper and bottom bands
are refreshed before live actors, rain and HUD. Wet views, movement, world
changes, brush/terrain changes, slot changes and host reference modes retain
their existing invalidations. No extra framebuffer, cache or save data is
introduced. The new host test compares 360 consecutive warm/cold and sky
transition frames against the uncached painter, including live story state,
terrain invalidation, unsigned clock wrap and a known wet waterfront pose.
No source video, motion keys, material art, dialogue or campaign data change.

Restore the existing instrumented stage profiler as a main-branch workflow.
Its controller route now matches the ordinary cadence probe's opening, town,
stationary and walking windows. Stage counters publish only completed
generations, exclude billboard restoration from wall-only shading and reject
inconsistent totals, lost generations, invalid display samples or emulator
errors. Logs bind the diagnostic ROM and ELF to the source. Instrumented
builds are not published as playable cartridges and do not establish ordinary
ROM FPS. All three exact-source workflows for
`430399add34dad985f3bf09aff0b59cb56286d5d` passed:
[build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46570737162),
[capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46570737052),
[stage profiler](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46570737013).
The host logs confirm 360 exact consecutive frames, 98 actual dry sky
refreshes, all 49,152 water-coverage fixtures and 3,456 original golden frames.
The opening/campaign capture retained zero dropped inputs. Static IWRAM
24,328 and EWRAM 190,768 bytes, and all four cache sizes, are unchanged.
The ordinary mGBA 0.10.2 capture measures 29.764 opening, 14.932 town,
28.968 stationary first person and 15.231 walking page changes/s.
This is one extra walking flip in the 600-frame window, not a large gain.

The diagnostic ARM stage profiler recorded 291 stationary and 153 walking
samples without missed generations. Mean cycles:

| Stage | Stationary | Walking |
| --- | ---: | ---: |
| Sky | 114074 | 72362 |
| Walls | 13597 | 212134 |
| Floor | 7219 | 509484 |
| Billboards | 13671 | 35233 |
| Weather | 12516 | 12532 |
| Total | 161077 | 841746 |

Walking floor work accounts for approximately 60.5% of the measured
instrumented renderer, the priority for subsequent optimization.
Profiler ROM hash `1e38f046e4209376973f6ecbf3cc0d9f9841f5500c04b470b3ff9afd5fe91360`
and ELF hash `5fdd9d10b40ba2c2ee0ab1bd34db52af5cd37d5d1dfa090f1fe98497248e91c1`.
Do not ship this diagnostic ROM.

Verified ordinary publisher `f2b6c1236e538d3f611bab32a2697783ac2143b9`. The downloaded Actions
archive 15450860996 (3,791,802 bytes) matches SHA-256
`4e80bf42d4a8ef3ab12ac49e2570c07dfe0e51c5b42b3898b537c583e5827b29`.
The ordinary ROM (6,546,868 bytes) is byte-identical to its packaged
counterpart, with matching build and opening-capture SHA-256
`1da04cbb514cd02d3ad78e110ff513704d3238bb724dff3a0ee8ffdad8b52867`,
CRC32 9e238b51, header/logo/checksum and source-stamped manifest verified.
Playable ZIP (1,882,385 bytes) SHA-256
`814d09423437e7c08a5d8b2ef524abcf6e8c66031d61722e0b90a1c4b7b76fb1`.
Delivered as Danny-Steele-430399a.gba and Danny-Steele-430399a-Playable.zip.

## Verified previous pass — exact first-person dry-view admission

Continuation begins at the verified checkpoint `381e96052d254fb0daf96bbd7ac4a042a74b8ca2`.
This candidate removes repeated water-visibility map queries in the
first-person background and floor-revisit admission checks. The cardinal
camera has a constant lateral origin, and both projection distance and
width decrease by row. For successive rows in the same fixed map tile the
lateral interval can only narrow: visiting its tiles once is sufficient.
No water animation, admission result, map, pixel painter, cache size,
campaign, original choreography, save structure or audio data is changed.

An independent geometry enumeration of the actual 60-row projection
table checked all 262,144 sub-tile origins/headings (256 x 256 x 4).
With early water exits disabled for counting, the original scan would
visit 70,010,880 tiles and the grouped scan 19,982,328, a 71.458% reduction
in tile visits in this specific calculation. This is not ARM timing or
a measured FPS increase. The host perspective suite now compares the
optimized query with the pre-change scalar query in 49,152 camera/map
fixtures covering all 192 layouts, waterfront, map boundaries and quarter
tile offsets, before its existing pixel checks.

The cadence probe now fails a workflow for an incomplete/non-Mode4
sampling window or emulator error rather than returning success after
printing a warning. No arbitrary minimum FPS threshold is introduced.
The new candidate's exact-source build and capture both passed on main:
[build 46567004559](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46567004559),
[capture 46567004501](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46567004501).
All 49,152 comparisons and the existing 3,456 golden frames passed. The
verified source is `44cf49b9695d0f4c639bfef505cceabf3d336af0`; publisher
`e686fd7f98b4286effb4d1e0f050b33f6d5a3514`. Static IWRAM 24,328 bytes and EWRAM 190,768 bytes
are unchanged. The four cache sizes remain 875,660 (dance), 896,928 (camera),
720,404 (sun) and 295,633 (traffic).

| Measured mGBA 0.10.2 page changes/s | Prior | Verified |
| --- | ---: | ---: |
| Opening | 29.764 | 29.764 |
| Overhead | 14.932 | 14.932 |
| Stationary first person | 28.968 | 28.968 |
| Walking first person | 15.031 | 15.131 |

The walking window adds only one completed page in 600 video frames.
The complete 38.006-second opening retains all seven captions, zero dropped
input, and both 29.864-page/s inserts. The downloaded Actions artifact
15448247919 (3,791,215 bytes) has SHA-256
`3021b8b4622e775ff3daa7ef3179c21876a2557a1677f6aa0ad7867a707e6a90`.
The standalone ROM (6,546,652 bytes) matches the packaged ROM and capture:
`4163f5a0c4f6997ed5b62ff244422042df4f3cbfd406fe0eb7ff9dd43a0a5702`.
Playable ZIP (1,882,169 bytes) SHA-256:
`f12960a116990cd7a21059726ffb824bb22df79a190a62dd396ff3b2ee83cbbf`.
Both ZIP CRCs, manifest, source stamp, Nintendo logo bytes, header checksum
and ROM CRC32 f32497fe were independently checked. The files are
Danny-Steele-44cf49b.gba and Danny-Steele-44cf49b-Playable.zip.

The original private dance footage and a local devkitARM toolchain were
unavailable during this continuation. No new source-guided choreography
or physical-hardware claim is made. The fastest costume flap and limb
contours remain the next visual priority.

## Previous verified pass — floor materials and faster town rendering

The user's continuation starts from main
`5d49db9af6919472cdb37fd4aaf28e5c7d9ac0c2` and retains direct-to-main
publication. This pass improves two difficult dance intervals and the measured
town renderer. Read [floor materials](FLOOR_MATERIALS.md) and the newest section
of [cartridge performance evidence](GBA_PERFORMANCE_GATE.md) for the details.

The source-guided yellow cuff now hangs around the inverted shoulders, with
its underside, dark shirt and observed waist exposure painted separately.
The final right-cropped hip has a finite visible trouser contour, and the
raised sleeve and binding remain connected through the original roll. The
first held picture equals the last measured pose. Independent visual review
caught and corrected the face becoming hidden for too long: source frame 335
stays covered, 336 shows a partial face, and 337 reveals the face again. The
19 native material windows and the original support, crop and roll checks
pass. No original joint, sign, caption or timing key changed. Original private
footage and analysis masks remain outside public source.

The town optimization batches the four common side-clipped diamond spans,
with the old path retained for other positions and alignments. Independent
tests match 64,064 material fixtures, 26,880 full scenes and 412 boundary
fixtures. At 30 corresponding actual-ROM game ticks, all 1,152,000 framebuffer
bytes match. The isolated change saves an average 101,537 cycles per draw,
9.874%. The final combined cartridge presents the tested storefront every
four video frames instead of five, **14.932 versus 11.946 page changes/s**.
Opening, stationary first-person and walking first-person windows remain
29.764, 28.968 and 15.031 respectively. These are mGBA 0.10.2 measurements
for documented routes, with no all-game 30 FPS or physical-hardware claim.

All 275 prior gallery names remain; 270 pictures are byte-identical and five
floor/roll pictures intentionally change. Four new views bring the gallery
to 279 pictures. All 892 live film pictures outside the two edited intervals
match the baseline byte for byte. The optional source-matte combinations
retain their precedence and previous pixels. All three endings, rescue,
Spare Chair, Lending Shelf, 28 workshop rooms, 42 rounds, studio and 192 worlds
remain. Story is 62 bytes; main save versions 1–5, workshop sidecar v2 and
studio records keep their layouts.

The final ordinary local cartridge uses **24,328 bytes static IWRAM** and
**190,768 bytes EWRAM**, within the unchanged limits. The dance cache is
875,660 bytes; camera 896,928, sun 720,404 and traffic 295,633. The last three
banks are byte-identical to the prior release. All 572 baked dance pictures,
1,072 presented pictures, 28 cue recoveries and 32 bounded catch-up replays
pass the cache/live checks. The final 38.005943-second actual-ROM capture
reaches all seven captions, with zero dropped inputs, no memory writes and
no emulator errors. Sun retains 90 pictures in 180 video frames and traffic
103 in 206, each with a two-video-frame complete interval.

### Verified main release

Source **`8e813883e9f1d24222e3396240ef0800b1f83b2c`** was published directly
to main with expected-head protection and a normal fast-forward from `5d49db9`.
Its tree `6530d5314f42ec6147d97b5a265d018387a6165a` matches the independently
reviewed preparation. Both task reviews and the whole-change review approved
the code; the sole test-attribution wording correction is included. No review
finding remains deferred. There were zero open pull requests at publication;
previous milestones, source history and preparation branches remain intact.

All three exact-source workflows passed:

- [Build GBA ROM](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46324501466): all 76 host groups, devkitARM 16.1.0 build, RAM gates and playable package.
- [Capture and campaign replay](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46324501420): actual-ROM cadence/input checks, complete opening, both Spare Chair routes, the relocated workshop and Lending Shelf through SRAM reload.
- [Source rotoscope regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46324501417): source provenance, native material/contact/crop checks, fallback layers, insert timing and every production cutscene tick.

Capture publisher `a6e9ed8d4ff5598222a3e7d994022f0a9598536f` and playable
publisher `15c33bdaf12d9f7f691ad51effce3aed5f1fbd36` add only capture and
distribution files on top of that source. All four official campaign routes
report zero dropped input or emulator errors. The Lending Shelf route retains
its twelve completed rounds, four saved takes, edited master, choices and
single reward after returning through the real menu and loading the slot.
The relocated laundry route completes its three rounds twice and keeps one
reward across reload. Existing save layouts and content remain intact.

| Official artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| `dist/danny_steel_title.gba` | 6,546,564 | `8f51a58fbb9788c43487bf8940b929b85fa8699303bd6b0cb5d5dc7647fde4ab` |
| `dist/Danny-Steel-GBA-Playable.zip` | 1,882,151 | `dc801fd0e4e766e7cc948574cc177f154146a2f289e10c12592f71a450c2b4d6` |

The standalone ROM equals the ZIP member byte for byte. ZIP CRCs, checksum
manifest, exact source stamp and GBA title/logo/header checksum pass. The
opening record's ROM hash and CRC `b8d9666b` match the downloaded cartridge.
Its matching ELF SHA-256 is
`714b6dd7a1cc5ad011293127b681fc92eec5a93920a89b001261babfc3d57f02`;
the capture verified 6,546,376 ELF/ROM bytes, excluding only the 188 gbafix
header bytes. Both encoded-film hashes and the compiler record hash agree.
All four locally verified cache banks occur byte-identically in the official
ROM. The official build confirms static IWRAM 24,328 and EWRAM 190,768 bytes.

The official mGBA 0.10.2 capture keeps the complete 38.005943-second opening,
2,270 video frames and seven dialogue pages. No input is dropped and the
observer writes no game memory. Sun presents 90 pictures in 180 video frames;
traffic presents 103 in 206. Both measure 29.863750 page changes/s and maximum
complete intervals of two video frames. The final combined official cadence
is opening 29.764, town 14.932, stationary first person 28.968 and walking
first person 15.031 page changes/s. These emulator measurements retain the
scene and hardware limitations stated above.

New verified downloads are `Danny-Steele-Floor-and-Town-8e81388.gba` and
`Danny-Steele-Floor-and-Town-8e81388.zip`; both have been saved and earlier
release files remain available. The ZIP includes the standard ROM filename,
controls and checksums. The local candidate has the same size and exact cache
banks but a different complete ROM hash; the delivered files are the verified
official build. The [updated opening](screenshots/opening.mp4) and
[capture metadata](screenshots/opening_film.json) are committed on main.

### Next development priority

Refine the fast loose-flap turn around source frame 520 and the changing limb
contours using the preserved source, contacts and crop. The material track is
authored game art; that fast turn is still less exact than the slower poses.
For performance, profile moving first-person rendering on the ordinary
cartridge before choosing the next optimization. Its measured 15.031 page
changes/s remains a concrete limit, separate from the improved town route.

## Previous release — source-paced opening cutscenes

The user reiterated direct publication to **main**, with emphasis on cutscenes
and rotoscoping. This pass starts from `093f13b` and keeps the Lending Shelf
and all recovered game content. Read [source-paced cutscenes](SOURCE_PACED_CUTSCENES.md)
for source provenance, timing, art decisions, cache format and limitations.

Both original insert clips were recovered and decoded: `3791.mp4` has 90
pictures and `3788.mp4` has 103. The complete dance source was also recovered
and its expected SHA-256 verified. Private footage and analysis frames remain
outside public source. The sun insert now lasts 180 ticks, traffic 206, for
approximately their original three-second and three-and-a-half-second pace.

The opening restores the large sign-first crop and Danny's face entering from
the left. Head/hood and cardboard use independent measured camera transforms,
including early rotation. Veiling glare keeps the glasses, beard and hood
readable; a final authored flash remains. The traffic composition follows one
large silver sedan from its side and near wheel into a receding rear, with
continuous curb/shadow motion and late street context. It does not repeat a
three-car cycle. This is source-guided game art, not pixel-exact video.

The longer insert uses a bounded nine-bit clock in the existing transient
editor bytes. It preserves exact dance-clock hold/resume through elapsed
255/256, pause, fast A, B/A+B, and even a long read that saturates scene time.
The opening reserves the insert's 386 ticks below its raw clock ceiling;
other scenes and work shifts retain their ceilings. Story stays 62 bytes and
all persistent save layouts remain unchanged.

TRF2 restores independent traffic pictures using four-pixel dictionary words
directly in the existing buffer. The selected Thumb decoder was measured on
the GBA after slower LZ4 and ARM alternatives were rejected. Cache bytes are
dance 872,060; camera 896,928; sun 720,404; traffic 295,633. The first two are
byte-identical to the preceding release; all four limits remain unchanged.
Static IWRAM remains 24,328 bytes and EWRAM 190,768 bytes. No framebuffer or
palette was added.

Final local integration passed all 75 host workflow groups. Its 38.006-second
actual-ROM capture contains all 180 sun and 206 traffic video frames: 90 and
103 flips respectively, each with two-VBlank intervals (29.864 flips/s).
All 268 previous gallery names remain, 264 native frames are byte-identical,
four montage pictures intentionally change, and seven new views are added.
The 120 dance keys, complete choreography, source crop and authored roll stay
unchanged. All three endings, rescue, Spare Chair, Lending Shelf, 28 workshops,
42 rounds, studio and 192 worlds remain available.

Independent review approved the clock and traffic tasks and the complete
correction wave. All 180 live sun ticks now match the 90 cached pictures;
both CAM1 callers validate the actual linked bank length before decoding.
Targeted malformed-bank tests also passed with address/undefined-behavior
sanitizers. The capture job now enforces the two-VBlank cadence and rejects
the measured slower decoder, a three-frame gap, excess flips or an incomplete
phase. No review finding remains deferred.

### Verified main release

Source **`5cc5fee215fa5aae5759c81723696eb7984fbf0b`** was published directly to
main with expected-head protection and a normal fast-forward. Its tree
`d9d5b375a58fa53c94fe3b439aa0b467303f8bc8` matches the reviewed preparation.
There were zero open pull requests at publication. The previous source,
milestones and local preparation branches remain intact.

All three exact-source workflows passed:

- [Build GBA ROM](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46286400833): all 75 host groups, devkitARM build, memory gates and playable package.
- [Capture and campaign replay](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46286400744): runtime/input checks, the complete opening, both Spare Chair routes, the relocated laundry workshop and the Lending Shelf through SRAM reload.
- [Source rotoscope regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46286400889): measured dance provenance, safe fallback, full insert timing, native projection and every production cutscene tick.

The capture publisher is `32f7bd3476c12969c41a5cb55f742a9fc1f5c208`; the
playable artifact publisher is `611067bfeffae170c91e12ed5ca9915320b75188`.
The 38.005943-second official mGBA capture has 2,270 video frames, all seven
dialogue pages, zero dropped inputs and no game-memory writes. Sun presents
90 pictures in 180 video frames; traffic presents 103 in 206. Both measure
29.863750 page flips/s with a maximum complete interval of two video frames.
The exact-source runtime and all four campaign routes report no failures,
dropped input or emulator errors. The campaign still saves and reloads its
edited studio master, twelve completed workshop rounds and one-time reward.

| Official artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| `dist/danny_steel_title.gba` | 6,532,804 | `319e2a1d9e83b393487f763896be8f01c611bd192b12bc99b47d131603b31e54` |
| `dist/Danny-Steel-GBA-Playable.zip` | 1,870,329 | `9db4ed2cee5b8e3bb5bb438d4489f5ceafda803a3d39e0652820e9278e8d50d5` |

The standalone and packaged ROM are byte-identical. ZIP CRCs, its checksum
manifest, exact source stamp and GBA title/logo/header checksum all passed.
The official capture's ROM SHA-256 and CRC `fa3758e4` match that download;
its ELF SHA-256 is
`ef77a8786841d213d4fb8a78a43d93e233407fbfeae4b3f7d46d8f85625393a2`.
ELF/ROM comparison verified 6,532,616 bytes, excluding only the 188 bytes
rewritten by gbafix. The captured compiler record matches its own file hash.
The official build confirms unchanged static IWRAM 24,328 and EWRAM 190,768
bytes. The local candidate had the same size, cache payloads and measurements
but a different complete ROM hash; the delivered files are the verified
official build.

New downloads are named `Danny-Steele-Cutscene-Refinement-5cc5fee.gba` and
`Danny-Steele-Cutscene-Refinement-5cc5fee.zip`. Prior release files remain
available. The updated [opening film](screenshots/opening.mp4) and
[capture metadata](screenshots/opening_film.json) are committed on main.

### Next development priority

Use the recovered dance source to refine the difficult inverted and final
right-cropped floor silhouettes while preserving measured support contacts,
timing and cropping. In particular, review the observed narrow waist exposure
before adding any pose-specific material contour. Keep the live/cached pixel
checks, measured cartridge cadence and existing memory budgets. Overhead and
moving first-person performance remain separate measured limitations; this
cutscene pass makes no all-game 30 FPS claim.

## Previous expansion — The Lending Shelf

The user requested future updates directly on **main**, with continued
expansion and optimization. `AGENTS.md` records that policy. Local preparation
worktrees isolate changes; publication preserves main history with a normal
fast-forward update. No new remote feature branch or pull request is required.

The source adds **The Lending Shelf**, an optional eight-action chapter after
the letter, stamp and Mara promise. START → A opens the six-row guide. The
route connects Repair, the studio, Annex, Post and either the laundry or park.
A fresh playthrough includes twelve existing workshop rounds, four saved
studio takes, sleeve credit and venue choices, ordinary neighbors listening,
and a filed receipt. Forty new dialogue pages and animated closeups reuse
the original room art. The selected room keeps its player and sleeve.
Completed prior work counts. Final A saves each handoff immediately; B and
A+B cancel. The receipt pays +1 bond and +1 spark once, capped at five, and
replay uses the actual saved master without another reward.

The workshop sidecar is now version 2 at the same offset and eight-byte slot
stride. Version 1 restores its workshop flags with a new chapter. Main save
versions 1–5 and the independent studio record retain their layouts. Packing
the transient scene into unused combat-mask bits keeps Story at 62 bytes.
Urgent medical/rescue goals retain priority and all three endings remain
available with the chapter unfinished. See [chapter guide](LENDING_SHELF.md).

The renderer now rejects whole buildings only after their complete painted
bounds, including chimney, sign and cutaway pier, are outside the canvas.
An isolated local mGBA 0.10.2 comparison measured **13,953.66 fewer cycles per
draw (1.339%, 0.832 ms)** at the stationary storefront. Its five-video-frame
presentation interval and **11.946 flips/s** are unchanged. The independent
oracle compares 26,880 full scenes and 412 clipping fixtures, including all
192 worlds. No art bank, opening-cache payload, static RAM budget or traversal
order changed. [Measurements and observer](GBA_PERFORMANCE_GATE.md).

### Verified main release

Source commit **`71e7ae531a1b95d81e62b0baf4b72970569aa44a`** was pushed
directly to main as a normal descendant of `dbdd7e0`. Its exact tree
`bdb5c7dba25cd250e431097820ead2442b5b94cf` matches the reviewed local
preparation. Both task reviews and the final integration review approved the
change. The final review's wording correction distinguishes completed workshops
from unsaved partial rounds.

The source-specific [build workflow](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46227747385)
passed **all 74 host groups**, the ordinary devkitARM build, unchanged static
memory limits and packaging. The [mGBA capture workflow](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46227747410)
also passed, including both Spare Chair routes, a relocated workshop, the
complete opening and the new chapter. The source rotoscope files did not change;
their conditional standalone workflow was not triggered, while their existing
host and opening-capture checks remained in the required workflows.

The actual cartridge chapter route uses ordinary inputs and read-only state
observations. On world 8 it walked 117 tiles, solved all 12 workshop rounds,
saved four studio takes with an edited note, chose OUR STREET / PARK, verified
immediate CRC-tagged SRAM at each handoff, returned through the real menu and
loaded the slot. It retained both choices, completed workshops and the edited
master, then confirmed the receipt reward and reward-free replay. Final state
is relay `0x38`, workshop mask `0x0498`. Both original companion choices also
passed. The independent workshop probe used world 117, with the laundry moved
to `(21,2)`, completed its three games twice and retained one reward after load.
Runtime verification reports zero failures, dropped input or emulator errors.
These are emulator and same-session menu-load checks; a physical handheld
power-cycle has not been separately tested.

All 241 previous gallery filenames remain. In the native host comparison,
240 frames were byte-identical and the one intentional change was the six-row
guide. The update adds 27 authored chapter captures plus actual-ROM captures
and complete button/capture timelines. Gallery commit
`1f7bdec838fa7e59a1338cef07f55613f8cd5d9b` records the exact source above.

Publisher commit **`529f03c208aeb454576ffecc6cb62440dc50e760`** contains the
fresh `dist/danny_steel_title.gba` and `dist/Danny-Steel-GBA-Playable.zip`.
The downloaded ROM, packaged ROM and source capture agree byte for byte;
ZIP CRCs, SHA256SUMS, the README source stamp and the fixed GBA header/checksum
were checked. Compiler: devkitARM 16.1.0. Official emulator: mGBA 0.10.2.

| Verified deliverable | Bytes | SHA-256 |
| --- | ---: | --- |
| GBA ROM | 6,457,000 | `a85dc2ef903d913969eae28600b5f963af2d9e16058db280c85ab8f09d44eea9` |
| Playable ZIP | 1,675,552 | `6367dffa921f751b6f9c6716b68380054f760dceb19dfdf9cef2c3ca6bff06dd` |

The delivered files are `Danny-Steele-Lending-Shelf-71e7ae5.gba` and
`Danny-Steele-Lending-Shelf-71e7ae5.zip`. The previous Complete release remains
available as an earlier milestone. No original art bank changed; all four
opening-cache binaries match the baseline. Static IWRAM remains
**24,328/24,576 bytes**, EWRAM **190,768/196,608 bytes**. The combined official
cadence is unchanged: opening 29.764, overhead 11.946, stationary first person
28.968 and walking first person 15.031 page flips/s. The complete 132-frame sun
and 84-frame traffic inserts each retain 29.864 flips/s and the authored exit.

### Next development priority

Measure larger overhead and moving first-person hotspots on the cartridge,
then target work sufficient to improve visible presentation intervals. The
whole-building rejection saves real cycles but does not cross that threshold.
Keep the frozen pixel oracles, all content and the existing RAM/cache gates.
The thirteen earlier discarded renderer experiments remain documented; use
new measurements before revisiting their trade-offs. Future updates continue
directly from main with a fresh verified cartridge and an accurate handoff.

## Previous milestone — main integration and verified cartridge

The user's request to push all outstanding Danny work and preserve forgotten
content is complete, including the verified ROM and playable ZIP. Work now continues from **main**.
PR [#68](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/68)
merged as `f8b5ae640ce9bb71833d2aa96a084e4002daa8fc`, preserving all 17
audited outstanding PR heads and the former main. GitHub marked four PRs
merged and the 13 already-included stacked PRs were closed with integration
links. There are zero open PRs. Historical branches remain intact.

### Recovered content and compatibility

PR #53's **28 walkable rooms, 42 workshop rounds, 14 original art banks,
community callbacks and one-time rewards** had fallen out of the newer
development stack. They are now adapted to all 192 layouts, including physical
entrance/return positions, current controls and tracked destinations above 15.
The later Spare Chair routes, clinic/rescue priorities, creative projects,
integrated mixer, endings and source-guided opening are preserved.

At an eligible door use B WORKSHOP, or START → SELECT → R. Risk actions keep
their street B priority; R still revisits/opens notes. Main save versions 1–5
are unchanged. Independent slot-tagged CRC records at 0x1A0 and 0x1A8 hold
workshop completion. Completion saves immediately; replay has no duplicate
reward. Story remains 62 bytes. See the [workshop guide](INTERACTIVE_INTERIORS.md)
and [full preservation audit](MAIN_INTEGRATION_AUDIT.md).

### Verified source and evidence

- Game source: `16048fb09301074729f9b550c57bfb899ab32c09`, tree
  `045ab27046128cbe8e6cede3d36746762bd713ad`; independently reviewed and
  byte-identical to the local combined preparation. Screenshot successor
  `f98acd0464e4c1f620d093c1a96c72c678c3da62` changes only gallery evidence.
  Main merge `f8b5ae6` has exactly that successor's tree.
- [Candidate build and 72 host groups](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46222973957)
  passed, including all 2,688 entrances/returns, old saves, corruption handling,
  existing stories and reward/input priorities.
- [Candidate mGBA capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46222973941)
  passed both companion routes and actual workshop play/SRAM/menu reload/replay.
  World 85 moves the laundry from `(2,2)` to `(21,2)`. Three games are solved
  twice; the slot 0 record has mask 0001 and valid CRC. Zero runtime failures,
  dropped input samples or emulator errors. This is same-session Load Game;
  physical handheld/power-cycle behavior has not been separately tested.
- ROM: **6,448,384 bytes**, SHA-256
  `1f47dc70b2d6f1aac891a272c75f3138e72477c99dece337da1b48c302c4b0e0`.
  ARM build and emulator capture independently agree. Compiler: devkitARM
  16.1.0; mGBA 0.10.2. Main's packaged source stamp and ZIP hash follow below.
- Static IWRAM **24,328/24,576 bytes** (248 bytes of release headroom),
  EWRAM **190,768/196,608** (5,840 bytes). Physical stack allowance and all
  release gates remain unchanged. Caches: dance 872,060; camera 896,928;
  sun 546,004; traffic 399,600 bytes, with exact-frame/guard checks passing.
- Opening preserves the authored exit and both complete inserted shots:
  sun **132 frames / 2.210 s**, traffic **84 / 1.406 s**, both **29.864 page
  flips/s**. The measured overall opening window is 29.764, overhead 11.946,
  stationary first person 28.968 and walking first person 15.031. These are
  scene-specific emulator measurements, not an all-game 30 FPS claim.

### Main publication

All source-specific main workflows passed:
[build and 72 host groups](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46223396057),
[fresh mGBA capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46223396039),
and [opening source regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46223396038).
The main capture records source `f8b5ae640ce9bb71833d2aa96a084e4002daa8fc`
and the same ROM hash above. Its evidence is preserved in gallery commit
`3abff359c46fd4fae06060bd844607f8d7c82eb8`.

Publisher commit `7f2296ab8f403b338c5f0c14f25976be70cfccae` updates
`dist/danny_steel_title.gba` and `dist/Danny-Steel-GBA-Playable.zip`.
The **1,668,384-byte ZIP** has SHA-256
`65197bdfc4d0c94a9d8501e99f201b3a64437152a991316ee0249875c0eeea63`.
The downloaded standalone ROM and packaged ROM compare byte for byte with
the official build/capture hash. ZIP CRCs, its SHA256SUMS, the exact README
source stamp, and the GBA fixed header/checksum were independently verified.
The delivered filenames are `Danny-Steele-Complete-f8b5ae6.gba` and
`Danny-Steele-Complete-f8b5ae6.zip`. They contain the ordinary source-only
cartridge; private source videos and mattes are separate.

### Next development priority

Profile the overhead and moving first-person renderers on the actual cartridge
and improve their measured cadence while retaining authored pixels, current
save compatibility and the unchanged memory gates. The 13 closed rendering
experiments were checked and remain archived with their measured trade-offs;
repeating them without new evidence is not progress. The original GBA title
and separate GBC title repository have no outstanding PRs; GBC remains a
title port, with no new full-campaign parity claim.

The records below preserve earlier work and limitations. Their old stacked-PR
status and older cartridge identities are historical; the current section above
governs continuation. Private original video/matte material remains private.

## Historical repository and verified baseline

- Repository: `masong0508-lab/danny-steel-sprite-intro`.
- Work branch: `expand/danny-hidden-world-tools-random-new-game-20261127`
  (PR [#68](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/68)).
  The PR remains stacked/draft, not merged to main.
- Last fully verified source before this pass:
  `d94176f18013e5591dc122960da1a376596b3a2b`.
  Screenshot-only follow-up: `a0cdce7beb5dbc595cb2691a802e4f540989e4be`.
  The prior City Studies ROM is 3,779,324 bytes; SHA256
  `daf5d68e088e9df5b36bc350eeef64260f0b4ecca17d84938637440726abd28c`.
  [Verified GBA build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46083747348),
  [emulator capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46083747536),
  [ROM artifact](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46083747348/artifacts/15239130475).
- Previous measured page flips/s: opening 29.466, overhead 14.932,
  first-person stationary 28.968, first-person walking 15.031.
  IWRAM static 23,664 / 24,576 allowed; EWRAM 190,768 / 196,608 allowed.
  Prior opening cache: 1,153,160 bytes, 638 pictures, 11 seek records.
  These are measured prior results, not projections for new code.

## Current change set: opening-film quality

User priority: clean up the ugly sign warping and body's silhouette and
proportions; keep the real reference timing and motion, make the opening
look as polished as possible, and optimize ROM and RAM instead of
dropping quality.

- `src/potheads_sign_geometry.h`: bounded display-only corner correction
  and single projective texture map; keep actual arrow tip and crop.
- `src/potheads_sign_render.h`: single print projection replaces
  diagonal split; extreme folds remain material-only.
- `src/hd_potheads_actor.h`: shared-axis torso silhouette, proportional
  cloth hem, tapered tight-bend limbs. Measured joint and contact tracks
  remain immutable.
- `tools/build_potheads_cache.c`: additional compression span candidates;
  padded-length comparison and smaller raw-packet tie-break. No decoder
  or save-format changes.
- `tests/potheads_sign_geometry_test.c` and
  `tests/potheads_sign_body_raster_test.c`: added projection and contour
  checks. Fresh CI is required. See [Sign/body notes](POTHEADS_SIGN_BODY_PASS.md).

## Reference provenance and asset limitations

The original `307530.mp4` was previously verified as 548 frames, 1280x720,
SHA256 `9181173802c83b52e945ea2f7043eb3367ecbf78401c0f76bdf9911fca8971b8`.
It is not in the public repository. Library searches in this session did
not recover it or the owner-private cloth/leg/upper-body matte packages.
If the original or private assets become available, verify their SHA256
and inspect the actual footage, especially overhead turns, sign release,
hand plants, inversions, and the final right-edge crop. Do not silently
invent new observations. `tools/references/potheads_trace.json` is the
existing reviewed 120-key source-guided annotation; regenerate
`src/potheads_motion.h` only via `tools/build_potheads_trace.py`.
Private matte headers remain optional, separate from the source-only
release. See [opening](POTHEADS_OPENING.md), [costume](POTHEADS_SOURCE_COSTUME.md),
[lower body](POTHEADS_LOWER_BODY_TRACE.md) and [upper body](POTHEADS_UPPER_BODY_TRACE.md).

## Next action checklist (resume in this order)

1. Query PR #68 current head and Actions **for that source SHA**. Screenshot
   bot commits are harmless only if the diff is exclusively docs/screenshots.
   Read failing job logs; correct failures on the existing branch. Do not
   weaken the strict compiler, palette, guard, RAM, or cache budget gates.
2. Build the ordinary source-only GBA ROM; validate all 120 exact pose
   keys, full source timeline, 30-Hz cached frame equality, seek recovery,
   1.2 MiB ROT3 limit, palette/crop guards, all host gameplay tests and real
   emulator inputs. The projective live fallback is costlier than the
   old affine painter; the actual release uses the offline baked cache.
   Verify cache size and measured cadence rather than assuming improvement.
3. Inspect actual generated opening.mp4/GIF or extract representative
   frames at 0–3.3, 3.3–7.1, 7.0–7.6, 9.5–10.9, 11–13.3 and 16.5–18.22
   source-relative seconds (add 180 cinema ticks for descent). Compare with
   the previous verified ROM and raw reference if recovered. Check sign
   corner correspondence, flat print, wrist grip, proportion consistency,
   clothing folds, planted palms/soles, leg/head occlusion and no jitter
   or fabricated uncropped anatomy. The new geometry tests do not prove
   subjective visual quality.
4. If warping remains, calibrate actual board corner correspondence from
   source frames, rather than treating the approximate envelope as a
   calibrated physical rectangle. If body still looks wrong, recover
   owner-private mattes and re-review difficult poses; prioritize silhouette
   and source timing over additional procedural embellishment. Keep the
   exact sign-release tick and final cropped departure.
5. Record final source SHA, workflow IDs, exact ROM/cache sizes, memory,
   emulator results and any remaining visual problems here. Download the
   matching artifact, verify SHA256 and deliver .gba + playable ZIP only
   after required build and emulator checks pass. Do not label older ROMs
   as new. Do not merge an unverified branch to main.
6. After the opening quality pass, continue city and countryside gameplay,
   especially slow overhead and moving first-person rendering. Target
   30 FPS where feasible without losing artwork or save compatibility.

## Gameplay invariants to retain

New Game automatically chooses a persistent randomized layout from a
192-world shuffled pool. Existing saves keep their layout. World
manipulation stays hidden: pause during safe roaming, then enter
UP UP DOWN DOWN LEFT RIGHT LEFT RIGHT B A START. No ordinary seed picker
or terrain controls; exiting tools relocks them. Preserve five-stop
city sketch walk, hikes, music/art, story/endings and current save codec.
See [city studies](CITY_STUDIES_AND_RENDERING.md) and
[seeded world design](SEEDED_CITY_AND_DEBUG_LAND.md).

## Updating this handoff

Before ending each work session or changing chats, commit actual progress
and append the source SHA, tested artifact, CI outcomes, limitations and
the single most important next task to this document. If a check is
pending, say pending. The source tree, not chat history, is authoritative.

## Checkpoint: projective sign pass and cadence correction

The first source revision `82f09929f00a0e99c876826f81d7cdec7d27eaef`
has [passed rotoscope regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46094856710)
and [emulator capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46094856657).
The generated cache shrank from 1,153,160 to 1,139,980 bytes, with
all 638 exact pictures and 11 cue records retained. Opening benchmark
regressed from 29.466 to 26.579 page flips/s (max gap 16 video frames).
Overhead 14.932, stationary first-person 28.968, walking 15.031;
emulator input verification zero failures. Full host/build run
[46094856665](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46094856665)
was still in progress when the follow-up correction was prepared.
The reason for the cadence change is not yet proven.

The follow-up removes repeated software divisions from the projective
face: seed each scanline once and update rounded rational coordinates
exactly using integer comparisons. It also permits bounded sequential
ROT3 catch-up for up to eight samples and 49,152 total decoded/compressed
bytes (work cap, not a RAM allocation). The ordinary two-sample and
scripted cue paths are unchanged. Added exact quotient and eight-sample
cache-replay regressions. Recheck actual ROM cadence and cache bytes
against the baseline before delivery. No claim yet that the speed
regression has been resolved. The old ROM's decoded frames also confirm
blank-looking clipped overhead boards and angular floor-work silhouettes;
these remain visual review targets, especially if private source is
recovered. Do not invent hidden lettering or limb positions.

The independent geometry model checked 3,164 sign camera projections,
1,292 readable projective faces, 572 bounded corner corrections and
19,729 UV samples without any orientation flips caused by the corrections.
This supplements rather than replaces the C and emulator checks.

## Checkpoint: cadence recovery and secondary art pass

Source `9732d5593aa5ac9ecdc8e092b75089ca6c0c74ce` passed the dedicated
rotoscope and emulator capture workflows (46095145651, 46095145534).
Opening presentation recovered to 28.968 page flips/s (prior 26.579,
verified baseline 29.466); 638 exact pictures, 11 seeks and 1,139,980
cache bytes retained. Emulator runtime verification: zero failures.
Full build 46095145491 failed at the sign test because GCC reported a
possibly uninitialized test output `v`, not a geometry assertion. The
follow-up initializes both test outputs and adds both sign/body tests to
the dedicated workflow. Do not suppress compiler warnings or ship that
failed build. Screenshot-only head `b0fb7bdc10f3fb007462237e398a8778d743ff66`
is the parent of this correction.

Visual follow-up: a 36x13 compact native wordmark at moderately readable
angles; a convex bounded shade strip on material-only sign faces, never
across a source crop edge; bevelled costume hem, inset light plane and
proportional folded collar replacing angular shoulder spikes. The existing
120 keys, measured silhouette envelope, contacts, timing and optional
private assets remain unchanged. Added explicit texture/contour and
material-strip bounds tests. New ROM and performance are pending fresh
workflow results. Original footage/mattes are still unavailable in this
session; this is authored source-guided art, not a new manual trace.

## Checkpoint: verified narrow-angle/soft-costume pass and next refinement

Source `eb300577ba4bb493f5188ff5a93dc5ab6e93013c` passed all three workflows:
[host + GBA build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46095421578),
[emulator capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46095421582),
and [rotoscope regression](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46095421614).
[Verified ROM archive](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46095421578/artifacts/15243348078).
ROM SHA256 from real capture: `81f769fa4f1ec3658cec857bff72aa1d0db307be0756157d6b8d8b679913f53f`;
capture ELF/ROM load bytes 3,755,844. Cache 1,125,440 / 1,258,291 bytes, 638 pictures,
11 seeks. EWRAM static 190,768 / 196,608; IWRAM static 23,664 / 24,576.
Opening page flips/s 29.167, overhead 14.932, stationary first-person
28.968, walking 15.031. Runtime verification zero failures. Rotoscope
195,074 UV checks, 4,140 connected limbs, 525 normalized torso sections.
Screenshot-only successor `a8346128ce7f8daac2eb7781682262de0a169104` contains
the captured images reviewed in this session. The baseline is now a
genuine tested ROM, but angular limbs/hip blob remain in the floor poses.

Next source pass: replace the oversized cross-hip stroke with a compact
six-point pelvic garment yoke derived from measured hips and knee directions;
preserve missing/cropped hips. Layer continuous limb material before
seams, add short-segment fallback, and keep pants width constant across
near-leg/support switches. Add a subtle material plane only on an observed
external arrow extension; never invent a tip or clipped print.
Preserve source trace, 638 cache samples and private matte paths. New
raster bounds and crop regressions added. Verify both workflows, actual
ROM cache and cadence before delivery; the new candidate is not yet tested.

## Checkpoint: live terrain and city renderer continuation

Latest recorded actual emulator source: `45e3213a7c934530e0897869e9db6d920ac9fd73`, capture-only successor `01b01db538867d286b23bd0973930f4b91489ebb`. Its cadence report records 29.167 opening, 14.932 overhead, 28.968 stationary and 15.031 moving first-person page flips/s; no new FPS claim until a matching candidate is built and measured. The previously delivered d94176f ROM was independently rechecked: 3,779,324 bytes, matching SHA256, header checksum, ZIP CRC and byte-identical packaged ROM.

Source candidate `7ed8f2155561a8cda9b5b0ed9b1a143f186594cc`:
- Urban horizon now acquires the live terrain mesh once rather than for each rural sample; 528 lateral offsets and 2,585 projected rises are immutable, exact C integer quotients (3,641 ROM bytes, no new work RAM). The 3,113 entries were independently checked by integer remainder bounds; a host validator has been added to the native perspective equivalence suite. Height and live terrain edits still drive silhouettes.
- Rural ray samples skip the landmark/debug-state query outside the marker footprint and reuse the already bounded rural/urban classification; the unchanged footprint and palette preserve the intended pixels.
- Isometric building rendering resolves canonical parcel coordinates once for district and Potheads identity; the landscape depth pass no longer computes a ground hash it never uses. No terrain, story, save, map or rotoscope asset changes.
- Status: source commits pushed to existing PR #68; fresh host, devkitARM memory, emulator capture and cadence results are not yet verified. Do not publish a new ROM or claim a measured speed increase until they pass. In particular the horizon changes primarily benefit the eastern city and terrain; the old-quarter stationary/walking cadence still needs direct profiling and optimization.

## Checkpoint: opening-film refinement after the delivered 45e3213 build
Baseline `45e3213a7c934530e0897869e9db6d920ac9fd73` was actually delivered (3,771,488-byte ROM, SHA256 `566b71e8b1c615a6357c36701e986640e12f21163e5bbd274970d5e461d73c17`). All three required workflows passed (46096315224, 46096315255, 46096315249); opening 29.167 page flips/s, cache 1,139,248 bytes, EWRAM 190,768 / 196,608, IWRAM 23,664 / 24,576. The ROM and ZIP were rechecked, and 14 real cached frames were decoded from its cartridge for this pass: coarse oblique lettering, blank genuinely uncertain sign faces, and angular dark folded trouser joints remain visible. Original private footage/mattes have not been recovered; no new trace or visual approval of the candidate is claimed.

The continuation preserves the 120 measured keys, source contacts, existing pelvic contour, tip shading, sign release, crop and private matte paths. Compatible held unclipped sign envelopes receive a bounded one-trace-unit in-between corner adjustment; only same-winding faces with bounded local area and unchanged observed-tip half-plane relationships qualify. Independent arithmetic model: 231 eligible ticks, 196 changed, 30 rejected, 5 unchanged. Large projected faces retain detailed art, medium ones use the heavier compact wordmark, genuinely thin/cropped faces remain material-only. Folded short and reversed limbs replace black parallel rails with a bounded material ribbon and preserve the original joint/contact coordinates; trouser shadows use slate instead of near-black. Host cache builder tries a deeper LZ4 parse only on the selected packet and only keeps it when padded size decreases; every chosen packet still decodes and reproduces its exact native frame. Sign print scanline edge equations now advance by addition, stopping after leaving the convex face; independent cross-product and UV checks exercise the exact span. No new runtime image buffer or decoder format.

Dedicated regression passed for pre-final source `a9677f181a044db608725f47e0fefc4a514e86c4` ([run 46193920739](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46193920739)), including continuity, geometry, folded fabric and all-tick painter tests. Fresh source-specific build, capture and regression are required for the final continuation commit; compare cadence/cache/RAM to the baseline before ROM delivery. Inspect fresh output instead of claiming the candidate has already improved visual quality.

## Checkpoint: seeded city flyover and authored exit (November 28)
Recovered exact 307530.mp4 from Library: 55,498,598 bytes, 548 frames, 1280x720, SHA256 9181173802c83b52e945ea2f7043eb3367ecbf78401c0f76bdf9911fca8971b8. Recovered private V4 matte package and three motion studies; none uploaded to public source. The original source video and 120 pose keys remain unchanged. Actual source frames show a genuinely bent sign around frames 105–115 and costume draping toward shoulders in inversions; no invented source observations. The new city opening is live, generated from the selected world and rotated to the actual storefront; 0–179 ticks ease across city and zoom, 180–239 match-cut to a closer projected set, 240–419 retain the original down-pan, 420–1513 retain the reference choreography, 1514–1560 add an explicitly authored drop/roll-out based only on visible final landmarks, 1561+ holds the empty set/bag. The local film cache stays seed-independent and uses its existing format. Caption cues, shift replays, screenshot routes and host regression use the same clock. No visual approval or new FPS claim until matching CI and inspection.

Opening music continuation: the dedicated POTHEADS arrangement follows the same cinematic ticks, beginning sparse in the city flyover, adding syncopation and bass during the dance and easing out during the simulated roll. Phase changes never restart the motif. Streets and farce use paired swing without changing overall tempo; accompaniment gates avoid indefinite droning, and late updates coalesce ordinary PSG attacks rather than firing stale drum hits. Master gain transitions step gradually. Existing title, studio and long ending melody remain separate. New host tests cover timing conservation, phase changes and gain ramping. Actual ROM audio/visual quality and final CI remain unverified.

### Camera performance correction
The emulator capture for 0ca3836b5a57da4ff6949e3f5bb822de2dc13943 (run 46195850122) measured 21.303 page flips/s in the route window; phase-specific seeded city 23.023, live approach 11.946, old descent 9.633, standing 29.334, floor 29.978, authored roll 29.228. Zero input loss; max clock error one tick. The previous source 83ad18b also had a 9.363-FPS complete descent despite its shorter route benchmark. The new benchmark includes different phases; these are not like-for-like. Actual rendered frames showed overly grid-like roofs and large blank city edges. This is a release blocker, not a successful smoothness result. New candidate: continuous roof material spans, real neighboring countryside, roof-edge-only detail, shop-centered framing; 120 independently addressable lossless CAM1 camera pictures (shared 16-byte block dictionary, strict 1 MiB independent cap), original 1.2 MiB ROT3 cap unchanged and now only contains settled dance + authored roll. No new runtime framebuffer or persistent RAM. The build tool verifies all camera pictures in reverse order against live native art and checks the existing ROT3 decoder/seek/catch-up. Recheck phase cadence and visual composition on the matching cartridge before delivery. The extra ROM-only camera bank is a deliberate speed/storage trade-off; report measured size, not estimates.

## Caption-cued daylight montage
Verified baseline bd50aef, ROM 4,409,180 bytes SHA256 a6010ceb621e334083fb36b376b1d77748e056d5f9ed0f31531f52f56ab659c3. Actual uploaded references examined: 3788.mp4 SHA256 7688ddf74e62f78cb395a42db9c5d898d04840bbc72c1ee679fcb1d992c63804 (103 frames; observed silver sedan side and rear, white SUV, road shadow); 3791.mp4 SHA256 68d9122f858627051035796b393cbd15c42643bba731c6f080689cce44a5fdb5 (90 frames; hood, glasses, strap, sign and sun flare). Native car art redrawn from inspected forms, cropped roof and background SUV completed with authored detail; no raw footage/plates/logos committed. Full walking motion and flick are authored, not claimed observed. Actual third caption triggers 132 ticks (2.2 s) walking/flash then 84 ticks (1.4 s) shadow traffic, continuous music, resumes held underlying source clock. A and B remain explicit skips, slow readers get same insert. Two transient editor bytes, no save layout or Story growth. Added all-tick cue, palette/guard, caption isolation and late-reader tests. Next: bake walking bank for cadence, actual capture with phase measurements, review visual output, then only deliver exact new passing ROM. No new visual approval or FPS claim.
The 66-picture sun walk now uses the same lossless independently addressable camera decoder in a separate 768 KiB ROM cap; original CAM1 and ROT3 limits unchanged. Traffic stays procedural and live. Host cache exporter verifies all 66 pictures against the native painter in reverse order. The 34-second actual-ROM capture uses natural caption taps and records separate montage ticks and underlying dance ticks; capture must contain both complete inserted scenes. All candidate measurements and the visual review remain pending.
Actual source 876ecfc capture (46202469949) verified sun shot 132 video frames, 2.210s, 29.864 page flips/s, traffic 84 frames, 1.406s, 17.065 page flips/s. Zero dropped input, one-tick clock error. Inspected five actual engine frames: sign and figure readable, but motion/pose and street detail too basic and live traffic rendering slow. Successor: authored profile-to-three-quarter lens/jaw shapes, alternating foot lift, wider planted pose, board fully covering solar disc before dip, richer facade/utility details. Nine ROM-only static street/actor plates (399,600 bytes including per-pixel shadow/occlusion flags, cap 409,600), DMA into existing canvas; all cars still move live and are shadowed by actual ground-shadow silhouette. Same-lane sprites cannot overlap. Host build compares every 84 independently composed traffic tick to direct native rendering. Added ROT3 seek at sample 60 for typical return from insert and corrected phase-gap accounting across separate shots. Recheck actual traffic cadence, build/RAM/cache budgets and fresh art before delivery; 17 FPS candidate withheld.
## November 28 — source-framing rotoscope overhaul
User rejected the c6c0929 cartoon-like full-body montage despite successful workflows and measured 29.864 page flips/s in both inserted phases. Reopened both exact attached videos, sampled native 240x135 review frames, measured close-up contours on 3791 frame 70, simplified 36 silhouette/material shade paths (320 vertices) and added six bounded authored costume folds. Low-angle crop, large hood, dark wraparound glasses, beard, shoulder strap/cable and slanted inverted sign printing now match actual reference composition; source frame 20–85 camera anchors are estimates interpolated into the 132-tick first shot. The footage is a close-up, not a full-body walk: camera/torso motion and authored final sign dip replace the invented stiff full-body walk. Source-guided backlight and a single flash remain. The 3788 shot now shows the actual tilted pavement and long cast shadow (corresponding measured contour keys at frames 0 and 80), not a separate generic standing person. Native sedan side/rear shape and material-plane traces from frames 20/60, authored wheel details, top-of-frame travel and real shadow lookup; procedural spacing validated for all ticks. No source photos, original RGB pixels, plates, logos or video committed. Existing caption trigger, 132+84-tick durations, original dance cache, music and previous city work retained. Shared palette and static RAM unchanged by design; exact-pixel cache checks and full cartridge/emulator/visual review are still required. User explicitly rejected prior artwork: do not deliver c6c0929 or any earlier ROM as the new version.


## November 28 — The Spare Chair campaign milestone

Implemented an optional companion chapter between the clinic visits. After the first visit, the cafe offers MAKE PLAN / CAFE TIME, then TAKE NOTES / WAIT OUTSIDE. The rooftop offers a question rehearsal without blocking care. The day-three notice is a phone call; the actual clinic arrival has a cancellable steps conversation, followed by the matching consultation cast and question. A pencil or shared umbrella carries into the optional REFLECT / CAFE TIME aftermath. The notebook names the saved plan. Late first appointments, unprepared visits, the direct legacy visit, rescue priority, ordinary cafe work, neighborhood revisits and all endings remain accessible.

State uses three high bits of flags (agreement 0x20, outside 0x40, prepared 0x80), preserving STORY_FULL=31, Story=62 bytes and v5 record=31 bytes. Earlier record versions clear the new bits; orphan outside/prepared bits are normalized. Four new dialogue IDs keep the table within uint8_t. Current script audit: 269 arrays, 712 pages, lines within 24 ASCII characters.

Later cinematic closeups now turn the whole authored head, neck and shoulders toward their partner, with distinct Danny, Mara, doctor, clerk and witness identities. Existing neutral-facing portrait pixels remain. This is authored geometric acting, not a new footage trace. BORE uses a one-shot caption-cued stamp with one connected working arm, a seal only at contact and a bounded action clock that still works after the scene clock saturates. Companion attendance matches native and fallback renderers. Original source-guided opening, measured dance, daylight/traffic durations, caches and music are preserved.

First-person turn edges now act during a translation cooldown. Chapter menu, dialogue and notebook exits hold back only the directions already held through dismissal until release; fresh direction input remains responsive. The fixed overhead horizon no longer rotates with Danny. Diamond and tree work use ROM spans validated against independent former pixels. Do not claim a handheld frame-rate gain: the earlier locally measured overhead window remained 11.946 page flips/s despite host speed improvements. The final source-specific cadence is still pending at this checkpoint.

The execution environment switched during validation and the transient checkout vanished. Source was reconstructed from retained implementation records over b47e4b5, then reviewed again. Independent review now reports no remaining blocking finding. Focused recovered campaign, save, input, stamp and real-dialogue cast tests pass, including 576 destination checks across 192 worlds and a 65,535-tick stamp wait. Recovered renderer tests pass 46,592 diamond, 2,640 tree and 3,456 perspective golden cases. Twenty-one new native host gallery images were visually inspected; these are not emulator scanout. An intermediate recovered offline GCC12 cartridge built at 5,204,536 bytes, with static IWRAM 24,120/24,576 and EWRAM 190,768/196,608. This intermediate binary predates the final notebook input fix and is not a release artifact.

Next required delivery steps: finish the full 71-group host workflow; build the committed source with devkitARM; run both clean-boot, normal-input campaign probes through real menu/SRAM resume; inspect exact-ROM scanout; confirm source-specific CI and opening metadata; deliver only the matching ROM and ZIP with hashes. Preserve draft PR #68, do not merge. Raw reference footage and private matte packages are not in git.


### Verified Spare Chair delivery
Game-source commit: `762abb63779387cb35c792a188a8ceabd120a68e`. Final test/build commit: `4157eacab247b797355354dbd1a184534bd8ec53`; its only non-screenshot change is updating the pre-existing daily-choice test to select CAFE TIME through the intentional new plan menu. All former resource, dialogue and cancellation assertions remain. Independent review approved that correction. Final build workflow [46221259633](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46221259633) passed all 71 host groups and the ARM/RAM/cache gates. Capture workflow [46220811215](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46220811215) passed runtime verification, the complete opening, and both clean-boot campaign branches including real menu/SRAM resume, natural day rollovers, three cancellations, ordinary cafe time and reflection, with zero dropped inputs or emulator errors.

Downloaded Actions artifact 15293429983 and independently verified its outer SHA256, both ZIP CRCs, GBA header, packaged-vs-standalone byte equality and README source stamp. Delivered ROM: **5,388,380 bytes**, SHA256 **4b882242cd613d1f9ecf6bf6e6e0a716767a570d653d5f9de6e45a60a1e18e35**. It is byte-for-byte identical to the official captured ROM. Playable ZIP: 1,631,387 bytes, SHA256 ed4521f7c630220ed997afb959bf5db7ec22685eb6168e2e5bd4595fecaef90a. Compiler devkitARM16.1.0, image digest sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5. Static IWRAM **24,328/24,576**, EWRAM **190,768/196,608**; original gates unchanged. CAM1 896,928 bytes, daylight 546,004, traffic plates 399,600, ROT3 872,060, all exact-frame checks passed.

Official mGBA 0.10.2 page-flip rates: opening 29.764, overhead 11.946, first-person stationary 28.968, walking 15.031. These are specified route windows, not all-scene FPS claims. Both official campaign runs used generated world 8 and completed the plan/consultation/reflection without injected state. Separately, an exact-source-equivalent GNU ARM 12.2.1 offline build (ROM 1aa61d0ff9738bea30917d55a201f1cd9574e531b44f1a77f56a91fd7f26cab1) passed both routes in mGBA 0.10.5 on world 70; its 159 manifest inputs were matched to the published source. The preview PNG and two 144-frame clinic-entry MP4s are actual scanout from this separately identified offline build, not the official artifact. Do not conflate its hashes with the delivered devkitARM ROM.

Final deliverables: Danny-Steel-4157eac.gba, Danny-Steel-4157eac-Playable.zip, verification JSON and actual emulator preview media. The branch remains the existing unmerged draft PR #68. The branch's dist files are not the release authority; use the exact verified Actions artifact/delivered filenames above. Remaining work: reduce the overhead/walking rendering cost, expand later campaign chapters and place-based consequences, and develop longer full-body cinematic performances. This milestone starts that larger campaign and does not claim it is finished.
