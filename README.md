# THE LAST DAYS of danny steel

**Continuing development:** read [the active development handoff](docs/DEVELOPMENT_HANDOFF.md) for the verified baseline, current cutscene work, build gates and next steps before making further changes.

[Watch Danny turn toward the sun and cut to the three-car street pass](docs/screenshots/profile-to-traffic.mp4) · [Full opening](docs/screenshots/opening.mp4)

## Café cutscene motion

The café pavement now has two independently walking commuters in separate
depth lanes. Their footfalls follow actual pixel travel: planted shoes,
swing-foot lift, articulated knees and subtle body motion. Both exit the
frame before looping and remain behind the actors. This native art update
is pending integrated verification.

## Lakeside expedition

Complete the original ridge hike, then return to the trailhead and choose
**A LAKE WALK**. Four new signs lead through the west bank, south crossing,
foothills and east bank. The same route arrow and native first-person and
isometric terrain mark the new locations. Press **A OBSERVE** at each
checkpoint. The walk is repeatable and optional, with six new scenes.
No repeat summit prize or extra art credit; cancel at the original trailhead.
The original saved completion is retained and the replay resets on reload.
This source candidate awaits a matching build.

## A return walk through the city

After completing the original four-stop sketch walk, return to the
starting sign and choose **A RETURN WALK**. Explore the river plaza,
canal, park and Civic Row in reverse with four new studies and fresh
captions. Follow the normal route indicator, use **A STUDY** at each stop,
or cancel at the starting sign. The original reward is never repeated.
The optional return route can be restarted at any time; saving retains
the completed original tour but not the temporary return itinerary.
This source candidate is pending integrated build verification.

## The town remembers Danny's work

On the follow-up day after the first clinic visit, quiet choices at Mara's
cafe, the letter, BORE, the music desk and the roof have new conversations
when Danny has completed the corresponding neighborhood workshop. A new
evening recap recognizes the repair bench and other jobs. These six optional
scenes add 24 authored dialogue pages without changing any appointment,
reward or ending condition. Players who skipped the jobs see the original
conversations. This is a source candidate until the integrated build passes.

## Play a job on the first evening

At the end of the opening, face Potheads and press **B JOB BOARD**. The staff
room is highlighted. Press **A** to track it, follow the street chevrons, and
press **A WORKSHOP** at the door. Walk to the back room and use the numbered
stations to clean the mascot suit, fold it, and sign out. Finishing pays two
work points and saves. The compass picks up Danny's previous objective.

After completing a workshop, revisit it and press **SELECT** at an active
workbench to toggle a harder optional round. Each workshop has three alternate
challenges (42 total): a shifted dial target, precise timing and a four-input
direction pattern. Retry retains the alternate round, and no replay pays an
extra reward. These changes are source candidates until CI passes.

All fourteen workshops are open during ordinary exploration from the first
evening. Choose another job with the D-pad on the board, or open it anywhere
with **START → SELECT**. You can also enter an untracked room at its door with
**B WORKSHOP** or **START → SELECT → R**. The illustrated stories and their
two-way choices open after the letter, BORE stamp and promise to Mara.

## The Lending Shelf — a new neighborhood chapter

After the letter, BORE stamp and promise to Mara, open **START → A** and
track **LENDING SHELF**. Repair a listening set, save a studio master, make
a copy, choose **MY NAME** or **OUR STREET**, and leave it at the laundry or
park. Eight handoffs connect four existing workshops and the music editor,
with 40 new dialogue pages, animated scenes and a permanent listening shelf.

The guide follows all 192 town layouts. Previously completed workshops
and saved studio takes count toward the route. Final A confirmations save immediately;
B cancels a handoff. Filing the receipt awards one bond and one spark,
each capped at five. Later visits replay the saved arrangement without another
reward. Existing endings, urgent appointments, rescue routes and older saves
remain available. [Chapter controls and locations](docs/LENDING_SHELF.md).

The overhead renderer also skips buildings whose full painted bounds are
offscreen. The isolated cartridge measurement saves 1.34% of the draw cost at
the sampled storefront, with identical pixels and unchanged RAM. Its visible
frame rate is unchanged. [Measurement and reproduction](docs/GBA_PERFORMANCE_GATE.md).

Updates are developed and published directly on **main**. The handoff records
the latest verified downloadable cartridge and the status of each new release.

## Preserved campaign and recovered workshops

The November 28 consolidation brings all 17 outstanding contributions into
`main` and restores the omitted **28 walkable rooms and 42 workshop rounds**,
including every original interior art bank. The current 192-world campaign,
The Spare Chair, creative tools, source-guided opening and old saves are retained.
All 72 host test groups, the ARM memory/cache limits, and real-cartridge
campaign/workshop save-and-reload probes passed before integration.

[Playable GBA ROM](dist/danny_steel_title.gba) ·
[Playable ZIP and controls](dist/Danny-Steel-GBA-Playable.zip) ·
[Workshop guide](docs/INTERACTIVE_INTERIORS.md) ·
[Preservation audit](docs/MAIN_INTEGRATION_AUDIT.md)

At an eligible door, press **B WORKSHOP**, or use **START → SELECT → R**.
Inside, walk with the D-pad and interact with A; B backs out. Existing street
risk actions and urgent story events retain priority. A completed workshop
saves immediately and pays its bonus only once.

The handoff records the current cartridge hashes and measured performance.
Earlier milestone descriptions below are retained as development history.

A small, original bittersweet comedy-adventure, with a BORE-universe continuity-office cameo. The GBA build preserves the existing DippInn logo, animated sprite introduction, drifting-painting title and bossa-nova audio. The GBA menu and overhead Old Quarter now use native 240x160 artwork with a rainy-city, record-sleeve design instead of low-resolution placeholder swipes. **NEW GAME** now enters a playable opening chapter instead of returning to the title.

## Campaign, narrative and route clarity (November 23 pass)

The opening now names Danny's reason for avoiding the clinic, and each core
stop causes the next: **family letter / proof of address → BORE stamp → honest
conversation with Mara → bus choice**. Finishing the archive tape and rooftop
painting is a **legacy bonus**, not a prerequisite for reaching the bus.

On the bus screen, **TRY TO GO** with incomplete creative work triggers an
explicit clinic phone call; Danny chooses to stay and begins the existing
numbered-day campaign. With both creative tasks done, **BOARD** starts the
good-ending film. **STAY** continues normal exploration. The quest header
shows **CORE**, **EXTRA**, **BUS**, **DAY**, **CARE**, **SAVE**, **HOPE** or **LAST**
as appropriate, and the isometric streets now paint a small next-step
chevron along the actual walkable route. START then L opens the live field
guide; R opens context notes. Saves and story milestones are unchanged.

This is a coherence and readability pass on the **first playable chapter**,
not a claim that the entire long-form campaign has been completed. See
[the exact fixes, tests and remaining campaign priorities](docs/CAMPAIGN_CLARITY_AND_ART_20261123.md).

## First-evening creative campaign (November 24)

After the letter, clerk and promise, return to Mara for an optional
**WALK / TALK** choice. Each has distinct dialogue and a different
bond/energy effect. Before boarding, return to the music desk or rooftop
for four creative sessions and open the existing advanced music studio
without first entering the clinic route. The native recording display and
canvas now depict each saved stage, and their menus show four progress
notches. Completing a work also changes Mara's and the clerk's reactions.

These sessions remain optional for the bus. The original tape and canvas
flags are preserved; no four-session grind is forced. The STAY choice
remains at the bus stop, and pressing A and B together cancels the choice.
The save loader now retains paid-shift completion and the new one-time
friendship scene without changing the SRAM format.
[Implementation and tests](docs/FIRST_EVENING_CAMPAIGN.md).

## Inked Old Quarter graphics pass (November 24)

The native artwork now uses richer layered city silhouettes, warmer café
joinery and furniture, recessed interior glazing, converging floor joints,
more distinctive close-up faces and a consistent cream-roofed red bus.
The title menu uses the actual walking-game sprite. The existing sky fill
is drawn as five large bands rather than one rectangle per scanline.
See the [updated capture gallery](docs/SCREENSHOT_GALLERY.md) and
[art direction notes](docs/INKED_OLD_QUARTER.md).

## Danny's in-game appearance

The native walking sprites, cinematic actor, portrait expressions,
Potheads rotoscope and illustrated neighborhood scenes now share
reference-based dark swept hair, shorter temples, a warm connected
beard and dark headphones. Danny's red coat, satchel, work uniform
and original measured motion remain. The private source media are not
published. See [the likeness pass](docs/DANNY_LIKENESS.md).

## Fourteen illustrated Old Quarter stories

After the letter, BORE stamp and Mara promise, press START then SELECT.
Choose a side story with the D-pad and A to track its real walkable tile.
Press A when the HUD says A STORY. Choose one of two alternatives; finish
the dialogue to record that choice in the journal. B cancels without
recording completion. Rescue and medical appointments take priority.

42 unique 240x104 native story illustrations contain 1,048,320 bytes of
cartridge pixels. 84 new dialogue pages and the route, journal, and save
logic bring the expansion beyond one MiB of new authored data and code.
No extra framebuffer or image RAM. See [expansion details](docs/NEIGHBORHOOD_STORIES.md).

Each site also has two rooms and a three-round workshop. At the door, press
B when the street HUD shows **B WORKSHOP**. You can always enter by pressing
START, SELECT, then R at the door, including sites with a B risk action.
R on the street still opens notes or a neighborhood revisit.
[Workshop locations and controls](docs/INTERACTIVE_INTERIORS.md)

## Playable chapter: Old Quarter

The city is closing, the last bus is leaving, and Danny is trying to determine which pieces of yesterday are worth carrying into tomorrow. Read a letter from home, have the BORE Continuity Office validate your existence, and speak to Mara before deciding whether to board the bus or remain behind. Finishing the optional music and art objectives raises *primary-story* completion to 100%, while the Mirror Orchard investigation remains independent. The prose is intentionally a little sad beneath the bureaucracy and bad jokes; the BORE reference is a light crossover and does not attempt to rewrite the larger game's canon.

## Potheads: newly staged opening and optional shifts

**NEW GAME** opens with a continuous descent to Potheads, then the full
reference dance: side steps, overhead sign turns, release, hop, scissoring
inversion, supported bridge, repeated floor spins and the partial right-edge
exit. The motion uses **110 measured poses across the complete 18.3-second
source**, with explicit palm/sole contacts, changing limb order and the bag's
fall. The 240×135 film area keeps the source camera's framing; dialogue sits
in the remaining 25 rows. The complete opening plays in roughly 21.3 seconds.

Danny does **not** love the mascot job: he is grateful it pays the rent,
which makes music and painting possible after hours. The seven dialogue beats
preserve the doctor, Mara and bus story. A advances text; B skips immediately.

The camera now hands off directly to gameplay at the same shop: new games
start on the adjacent walkable pavement at (20,11), facing east. Existing
save positions are not moved. At Potheads, face the facade and press
**A SHIFT**. Choose **WORK** or **LEAVE** (B also cancels).
Only confirmed WORK gives +2 work and costs 1 energy; it never gates the chapter
or forces Danny to enjoy the job. The interaction is deliberately
disabled during Mara's unresolved missing-person crisis. The shop,
dialogue, shift cue, native animation tests and renderer-derived
screenshots all run from the same game code. The source landmarks are manually
estimated and interpolated; costume planes and lighting remain authored pixel
art. Inferred and cropped joints are identified explicitly in the trace data.

See [the opening direction and engine notes](docs/POTHEADS_OPENING.md),
[the actual-ROM opening film](docs/screenshots/opening.mp4), and
[its capture provenance](docs/screenshots/opening_film.json).

## Controls

* **Title:** START for main menu.
* **Menu:** D-pad LEFT/RIGHT or UP/DOWN to move (hold for controlled key repeat), A or START to select, B back; NEW GAME, CONTINUE and ERASE SAVE support two persistent slots. START cannot confirm an erase: erasing still requires holding A on the selected slot. Erasing requires holding A on the chosen slot for 40 frames.
* **Exploration, map:** D-pad walk, A talk/read/interact with adjacent objects, L or SELECT toggle first-person, R context notes. The top compass now shows a **walkable route** toward the current goal (direction plus number of steps to a valid interaction square), not a straight line through buildings. The lower A-button prompt names the nearby action.
* **Exploration, first-person:** UP/DOWN move forward/backward, LEFT/RIGHT turn 90 degrees, A interact, L or SELECT return to map, R context notes. The compass turns with you (AHEAD/RIGHT/BACK/LEFT) so the indicated route stays usable in this view.
* **Dialogue:** A next, B dismiss. At the bus choose GO or STAY with LEFT/RIGHT and A; B cancels. GO with 100% main-story completion produces the good epilogue; GO with enough but incomplete progress starts the numbered-day neutral route. STAY continues exploration.
* **Pause:** START. Press **L** for a direct two-page **FIELD GUIDE** showing the current objective, safe route, local action and how energy, spark and bond work; LEFT/RIGHT changes its page and B closes it without quitting. **R** opens the existing four-page journal (three live consequence checklists plus the objective guide); R cycles its pages, and L can switch straight to the guide. START resumes and clears temporary guide flags. From the plain pause menu, B saves and returns to the title. Optional B choices near certain objects are always explicitly confirmed before affecting the story.

For context-sensitive navigation, the four-page paused journal and the fairer optional combats, see [the playability overhaul](docs/PLAYABILITY_OVERHAUL.md).

The **same grid coordinates and quest-state flags** drive the top-down map and pseudo-3D first-person view; neither mode is a disconnected cutscene. Both modes feature locations, streets, trees, the BORE clerk, Mara, the letter and bus. The camera interpolates steps. The overhead view, menus, first-person streets, all 24 authored cinematic scenes, the three music-synchronized endings and all six Studio pages now render natively at 240x160. Mirror Orchard combat now also has a native 240x160 renderer with three hand-authored ROM backgrounds and rival portraits instead of enlarged 120x80 art. The renderers use low-memory palette artwork and no heap-allocated framebuffers. The overhead city now uses **54,816 bytes of cartridge-native terrain, 4-direction citizen costume and tree artwork**, all sharing the existing Mode 4 screen buffer; the first-person renderer reuses those same character cels for consistent silhouettes. The default walking camera now uses a **native 2.5D isometric projection** with ROM-authored wet street, canal, roof and pavement diamonds, raised masonry and depth-sorted streets; L/SELECT retains the existing first-person camera, and the story grid remains unchanged. Before further visual effects or animation, the project now requires [pixel-equivalence and performance-budget checks](docs/GBA_PERFORMANCE_GATE.md); the rendering cadence targets 30 redraws per second but sustained 30 FPS on physical GBA is not yet measured. See [the native graphic overhaul](docs/TITLE_MENU_PRESENTATION.md), [second full-resolution graphics pass](docs/NATIVE_GRAPHICS_SECOND_PASS.md), [third cinematic/character refinement](docs/GBA_VISUAL_REFINEMENT_III.md) [the native Mirror Orchard battle art](docs/NATIVE_MIRROR_ORCHARD.md), [the cartridge-authored Old Quarter pass](docs/OLD_QUARTER_ATLAS_PASS.md), [the isometric rainy-city camera](docs/ISOMETRIC_RAINY_QUARTER.md) and [actual GBA screenshots](docs/SCREENSHOT_GALLERY.md).

## Build / validation

GBA ROM: `make` with devkitARM installed. Output is `danny_steel_title.gba` to retain the established ROM filename. GitHub Actions runs host dialogue/reachability/renderer tests and then produces the GBA ROM artifact.

Host tests locally:

```sh
gcc -std=c11 -Wall -Wextra -Werror -Isrc src/story.c src/studio.c tests/story_test.c -o /tmp/danny_story_test
/tmp/danny_story_test
gcc -std=c11 -Wall -Wextra -Werror -Isrc src/story.c src/studio.c src/story_draw.c src/cinema.c tests/render_test.c -o /tmp/danny_render_test
/tmp/danny_render_test
```

## Current limits

This is the **first playable chapter**, not a finished full-length game or a full 3D engine. GBA first-person now uses a 240-column integer raycast over the shared town grid, but it is not a polygonal 3D engine; full 3D geometry, voice performances, deeper branching dialogue, larger districts, animation upgrades and port parity are future work. The GBC companion repository still contains its own title-screen prototype, not this newly integrated story mode. Save slots use 32 KB-compatible GBA SRAM (`SRAM_V113`) and should be verified in an SRAM-capable emulator. Version-3 24-byte slots fit inside the original 32-byte slot spacing; valid v1/v2 records are upgraded, while preserving collected objectives and fandom milestones. Old immediate endings are reset to allow new choices. FPS and hardware timing have not been measured on physical hardware.

## Optional side story: Mirror Orchard (fictional satire)

This is an **original** fictional fandom server and fictional characters, not a depiction of an identifiable real community or allegations about a real person. Its comedy satirizes clout chasing, mascot-guild bureaucracy and moderator power trips. Exploitation and threats against vulnerable members are treated seriously; helping a person takes priority over winning an online argument. The plot intentionally ends with an imperfect result: logs preserved, reports filed and people helped, yet the network rebrands and persists.

The story's three recurring hecklers are visible as fixed, reachable NPCs in **both** overhead and first-person exploration. Press **A** beside them to enter a 3D-perspective speech duel. They appear *before* Danny learns of the server, *during* the investigation and *after* its conclusion, with different dialogue and attack patterns. These fights do **not** gate the main chapter or reward harm toward people.

* **Encounter menu:** LEFT/RIGHT to select FACTS, CARE or EXIT; A confirm; B disengage. FACTS and CARE each begin a projected arena attack wave. CARE absorbs the first hit. Two completed waves end the duel.
* **Perspective arena:** LEFT/RIGHT move between three lanes. A labelled LEFT/MIDDLE/RIGHT danger warning agrees with the paper projectile and its real collision lane. Attacks arrive every 30 VBlanks (half a second). **FACTS** has a 15-tick A parry, a shorter 24-tick recharge, and restores one lost focus on a correctly timed counter. **CARE** has a 12-tick A parry, 30-tick recharge, and absorbs one unblocked hit with its protective guard. The on-screen tactic label shows when A is ready or cooling down. Losing focus ends the encounter without a game-over; EXIT/B lets you withdraw safely.
* **Side-story progression:** use the terminal in the eastern plaza → ask what the witness needs → find the offline safe house → return to the terminal to preserve evidence and file reports. Read R journal updates for the current step. All of this is optional and independent of the letter / stamp / Mara / bus arc.
* **Persistence:** v2 SRAM save slots now track stage and pre/post fight outcomes. Existing 13-byte v1 slots load and automatically upgrade on a subsequent save. The battle itself is not serialized; it restarts cleanly when re-entered.

The battle now renders at **native 240×160 Mode 4**, using 135,360 bytes of illustrated cartridge-ROM background/character art. It is an illustrated 3-lane perspective minigame, not hardware-accelerated polygonal 3D. It reuses the same 38,400-byte EWRAM page and the original collision/attack logic, with no heap allocation or additional framebuffer. Host tests cover all stage changes, rematches, safe opt-out, unchanged main quest flags, both exploration views and render buffer bounds. Actual GBA hardware/ROM frame rates still need measurement.

## Numbered days and the three-ending arc (in progress)

The instant two-way ending has been replaced with a longer, saved timeline. The GBA prototype currently simulates **one numbered game day in four minutes at 60 VBlanks per second**; this accelerated pacing is for playability while the larger near-real-time life simulation is built. The HUD shows day number and daylight progress, and the game clock pauses while the Pause menu is open. Time continues naturally through exploration, conversation, and optional battles. A periodic save checkpoint preserves the clock without requiring constant writes.

**Good ending — implemented.** Complete the original letter, clerk and Mara arc **plus** the BORE music archive and rooftop art task; then choose GO at the bus. A posthumous epilogue reveals that Danny's unreleased BORE-game music and games became fictional multimillion-selling hits after his death. The story treats that recognition as bittersweet, not a reversal of his death. Completion of the optional Mirror Orchard cult investigation is **not** required for 100% main-story completion.

**Neutral ending — implemented.** Finish the three core main-story tasks but leave one or both art/music tasks incomplete, then choose GO. Instead of ending immediately, Danny remains in the Old Quarter, can keep exploring and painting, and starts a numbered life-simulator day. On Day 2 he receives a clinic notification, then can visit the outpatient office in the east quarter for the first doctor scene. On Day 3 he gets the final appointment notification and visits again for the diagnosis of advanced, unspecified-type cancer. There is no automatic ending timer after that visit: the player has to return to the rooftop stairway on the north plaza, where a 4,350-frame, 11-shot score-length sequence shows Danny making his last brushstrokes, gradually slumping against the canvas, and dying there. The scene stays grounded to the real rooftop, revisits earlier memories, and returns to the painting before the neutral screen appears. The death is non-graphic, and the scene cannot be speed-skipped into an accidental ending.

**Bad ending — implemented through deliberate harmful choices.** A third separately confirmed violation can trigger Mara's disappearance and a playable rescue investigation. Abandoning the safe-house rescue or choosing a fourth harmful act while Mara remains unverified leads to two playable days of hope and an unresolved, non-graphic ending. An additional deliberate violation after a successful rescue produces a distinct loss-of-trust film. Losing a fight, resting, declining a conversation, or taking ordinary creative choices never triggers that ending automatically.

On the GBA, the same 120×80 bitmap and 32-entry color palette are reused for the doctor, notification, record-shop and rooftop cinematics. No framebuffer, heap allocation or procedural texture budget is added. The patient-facing medical storyline is fictional and deliberately does not specify a cancer subtype.

Run `tests/ending_test.c` along with the existing host tests to validate day-boundary timing, doctor's office access, two medical visit sequences, good-epilogue gating, a non-premature neutral ending, both final-scenery render buffer guards and post-ending input behavior. Neither GBA hardware FPS nor physical-ROM execution has been measured for this patch.

## Cinematic overhaul — 20 grounded, animated scene types

The opening chapter's dialogue now directs a **new low-memory cinematic renderer** (`src/cinema.c`, `src/cinema.h`) rather than showing NPC portraits over plain roaming maps or relying on fixed primitive backgrounds. The sequence uses 20 hand-coded scene types, shared and grounded to locations in the existing 2D/first-person Old Quarter: street arrival, home/letter, BORE office, Mara's cafe, last bus, staying behind, music studio, rooftop painting, fictional server terminal, witness meeting, safe house, evidence archive, medical notification, first clinic, second appointment, final clinic, good epilogue, final rooftop painting, the numbered-day transition and fictional server rebranding.

* **Animation and staging:** distinct actor silhouettes, face blinking, arm gestures, walking/bobbing, paper passing, a timed clerk stamp, an actual record player and physical props. The streets retain their identifiable buildings across angles; parallax skyscrapers, clouds, lit windows, neon, bus signals, foliage colors and rooftop light move subtly rather than teleport.
* **Story beats:** dialogue pages direct small camera and gesture changes. Emotional scenes slow down and music decreases during clinic visits; the neutral finale now plays the entire 4,350-VBlank Here Today score across 11 distinct shots, and the good finale adds four coda shots after its own eight main-song shots. The rooftop canvas depicts the same skyline Danny sees outside.
* **Protecting playability:** cinematic state lives in the existing small `Story` struct and is **not serialized**, so old saves remain compatible. The same existing 120×80 8-bit bitmap/palette is reused in 240×160 mode-4, without additional framebuffers, textures, audio samples, heap allocations or VRAM reservations. Regular interactions remain dismissible page-by-page; during the score-length ending, timed captions replace blocking opening dialogue so the camera and music stay aligned.
* **Tests:** `tests/cinema_test.c` renders every cinematic through different page/finale times and verifies palette bounds and guard bytes, plus checks the actual story interactions. Run using the same `src/cinema.c` linkage as the other renderer host tests. Host tests passed with `-Wall -Wextra -Werror`; GBA hardware frame rate and actual emulator appearance **still need to be measured**. These are polished-in-context *procedural pixel cinematics*, not a claim of full-resolution sprite animation or pre-rendered FMV; further character art and traditional animation remains worthwhile.

## BORE soundtrack — authored motifs and full ending score

The GBA's gameplay score now uses authentic melodic note sequences taken from the BORE projects: **Whistler Man** for neighborhood exploration, **Nursery Time** for comical bureaucracy, and **Closer to the End** for the Mirror Orchard confrontations. The original Danny Steel D-major title theme is preserved.

All endings use the complete 20-phrase **Here Today (Original)** tune, from the BORE source composition (86 actual melody notes over 72.5 seconds, not an endlessly recycled 32-note riff). Each ending starts the score **once**: subsequent dialogue lines or camera shots do not restart it. After Here Today resolves, only the good ending receives a separate 16-second Closer/Whistler BORE legacy coda. Neutral and the reserved bad-ending music hook end quietly. **The bad ending is playable as a deliberately chosen consequence route.** For the timing and source provenance, see `docs/BORE_SOUNDTRACK.md`.

The GBA audio implementation keeps four built-in PSG channels, uses the existing Timer 3 clock, retains old SRAM saves and renders no PCM buffers. The complete ending tune is stored as a compact timecoded event table. GitHub Actions now checks melodic material, PSG timing, score completion and the good-only coda. Real hardware audio and frame-rate testing is still needed.

## Ending cinematics synchronized to the full BORE score

The original seven-and-a-half-second rooftop sequence has been replaced with
11 neutral-ending shots over all 72.5 seconds of HERE TODAY; the good ending
uses eight main-score shots and four extra coda shots across an additional
16 seconds. Those shots revisit recognizable street, letter, BORE-office,
Mara, studio, rooftop and record-shop environments rather than a static card.
The story does not reveal Danny's eventual fictional record success until the
good route's posthumous epilogue. The neutral route keeps his final death
non-graphic and follows with identifiable earlier memories. Credits dialogue
only unlocks after the music has played. Loading an ending save restarts both
music and film at zero to prevent an out-of-sync resume. No new SRAM fields or
framebuffers. See `docs/ENDING_CINEMATICS.md`; host tests cover both timings.

## Next-objective guidance, cutscene art and render optimization

The overhead map and 3D exploration share one world-coordinate objective query.
The HUD shows the next primary destination and cardinal direction, while the
overhead view pulses a small marker on that *actual town tile*. The progression
is letter → BORE stamp → Mara → music archive → rooftop canvas → last bus.
During the numbered-day neutral story, medical appointments take precedence;
after the final doctor visit the compass directs Danny back to his last canvas,
without making the interaction automatic. The Mirror Orchard investigation
remains optional and does not replace the main objective.

The 20 authored cutscene types now give Danny, Mara, the clerk, and other
characters more individual clothing, facial details, distinct hairstyles,
blinking and arm/leg gestures. Rooftop water tanks, street infrastructure,
tar seams and physical art supplies remain anchored across shots. Paint
strokes accumulate on the same skyline canvas rather than randomizing.

The fixed-resolution first-person renderer precomputes its 40 floor-distance
values in ROM rather than repeating the same divide for all 120 columns:
**4,800 per-frame divisions removed**. Projection coordinates are reused
for floor color and tile detail, preserving the same geometry. No extra frame
buffer, sample allocation, heap work, new art textures, or 3D camera modes.
GBA hardware FPS remains unmeasured; these are code-level optimizations.
`tests/objective_test.c` checks objective ordering, life-stage overrides,
render bounds and identical guidance in the overhead and first-person HUD.

## Optional daily moments between appointments

After choosing the neutral route, numbered days now have five optional,
world-positioned activities: walk with Mara, revisit the family letter, humor
the BORE clerk, mix a reel at the music archive, and paint the rooftop skyline.
Each has animated dialogue with a second script after the first clinic visit.
The guidance compass suggests an unfinished activity and the HUD displays
`MOMENTS 0/5` through `5/5`. Finishing all five opens a short closing
reflection; tomorrow resets the suggestions. You can ignore every one of these
activities without affecting clinic notifications or ending access. The first
clinic visit no longer prevents painting while Danny waits for the second.

Two formerly unused bytes in v3's 24-byte SRAM record now hold the daily
activity mask and cumulative moments. No save format or slot stride changed,
and all old saves begin with zero moments. No framebuffer or heap allocation was
added. See `docs/DAILY_MOMENTS.md`; a dedicated host test checks day reset,
post-clinic dialogue, optionality, objective targeting and 2D/3D render guards.

### Daily choices and creative work (v4)
Five repeatable optional daily moments now offer two responses each. A opens
a contextual choice, LEFT/RIGHT selects, A confirms, B cancels. Energy, spark,
bond and crafted work respond to actions; no resource can block an ending,
doctor visit or story objective. The HUD is shared across map and first-person
views. Save v4 is 28 bytes within the original 32-byte slot stride and retains
v1–v3 compatibility. See docs/DAILY_MOMENTS.md and tests/life_choices_test.c.

### Optional interactive creative projects (SRAM v5)
The BORE tape and rooftop canvas are now independently persistent four-stage
projects rather than counters. Returning to a creative workstation after its
daily moment offers BUILD/REVISE-style options; LEFT/RIGHT and A confirm,
B cancels. Real studio and canvas details appear as the work progresses,
and completed pieces unlock additional BORE clerk and Mara conversations.
Morning and closing-time dialogue makes their daily routine more believable
without hiding NPCs. New SRAM v5 uses 31 of the same 32 bytes per slot and
migrates v1–v4. Tests validate project completion, visual frame bounds,
appointments, endings, and save checksums.

### Mara's preventable rescue chapter and playable bad ending
Four *intentional* harmful choices are available with B at the letter,
BORE clerk, music archive and Mirror Orchard terminal. Every risk requires
RIGHT + A confirmation. Three distinct bad checks make Mara disappear;
follow the guided witness → terminal → safe house rescue. The player can
open the door and rescue her, or explicitly leave, with an ambiguous,
non-graphic failure. A fourth bad check before rescue also fails.
Rescuing Mara reopens neutral/good options at the bus; choosing another
harmful check afterward can still cause a bad ending that correctly notes
Mara's survival. An eight-byte checksummed SRAM extension stores this
branch without changing legacy v5 slot layout. See docs/MARA_RESCUE.md.

### Life Record: actual gameplay consequences, not save/checksum marks
While exploring, press **START** and **R** to view an accessible three-page
list of 15 live game conditions: main story, work/relationships/community,
and consequential bad choices plus Mara's survival. **R** changes page,
**B** closes the record, **START** resumes play. Checks are derived
directly from existing quest flags and state; no additional SRAM marks or
loading-time dependency. Choices preview their stat effects, and earlier
investigation, trust and art milestones influence later rescue conversations.
See docs/CONSEQUENCES.md and tests/consequence_journal_test.c.

### Cinematic direction pass: staged actor movement and coherent film sets
Danny Steel's GBA scene director now gives characters eased walk-ins,
connected reaching hands, grounded documents, phone and brush, the same café
when Mara is present or missing, a physically continuous rescue door/reunion,
and an evolving skyline that never erases the final painting. The bad-ending
montage now selects different *visual* shots depending on whether Mara survived.
No extra framebuffer/large assets were introduced. See
docs/ENDING_CINEMATICS.md and tests/cinema_direction_test.c.

### Temporal cutscene continuity pass
Clouds and skyline now scroll in seamless repeating layers, indoor
window geometry stays physically anchored, buses arrive and remain
parked, and music/legacy scenes use rotating tape and vinyl plus
live concert choreography. The good-ending rooftop canvas is visibly
finished; the bad-ending unanswered phone no longer flashes the
whole screen. Regression tests check actual frame pixels across wrap
boundaries. See docs/ENDING_CINEMATICS.md.

### Expressive character and movie-editor follow-up
The native GBA cutscene renderer gives characters distinct listening,
relieved and worried faces/gestures during the café, clinic, rescue and
bad ending. Cinematic shot beats now restart separately from the
continuous world/record-player animation clock, eliminating abrupt
background and vinyl resets during score-timed editing. Regression
tests inspect the real indexed-frame pixels at a film cut.

### Film storyboard expansion (neutral/good/bad)
The neutral song's five returning rooftop sections now follow Mara
through a continuous aftermath with the real finished painting and a
folded letter. Good-ending record-shop visits now evolve through record
discovery, releases, listeners and an intimate final coda. Bad-ending
rooftop visuals distinguish an unanswered phone when Mara is missing
from her confirmed survival after the rescue. See docs/ENDING_CINEMATICS.md
and tests/ending_storyboard_test.c.

### Mara's unanswered phone: an unverified promise
A failed rescue now has a **two-day playable hope subplot** instead of
jumping immediately to the bad ending. Someone promises Mara will call.
One day later Danny finds there is still no verified recovery. He keeps
his phone available; another day passes before the bad-ending film.
Visit the café phone, witness or terminal, or press R for the notebook.
Mara's death is never implied or confirmed. Existing saved clocks persist
the story. See docs/MARA_RESCUE.md and tests/hope_phone_test.c.

### BORE Music Studio — actual capabilities
The playable music-studio workstation is at the **M** archive location.
Its ARRANGE/LISTEN daily activity and the four-stage BUILD/SOFTEN tape
project change Danny's work, energy, spark and saved song progress.
Completing all four sessions preserves a named master recording and
unlocks story reactions from the BORE clerk; the score reuses authored
PSG music cues. This is a story-driven arranging minigame, **not** a
free-form piano roll, live sampling DAW or user-composed audio export.
Erasing an early demo does not erase a different completed master.

### Unlockable BORE Advanced Studio — Bogotchi-style hierarchy
After four normal recording sessions, the BORE desk offers **LISTEN**
(the original simple mode) or **STUDIO**. The latter opens six readable
SONG/NOTES/ORDER/LYRICS/MIXER/PERFORM tabs. The 8-step note grid and
four-phrase order control genuine PSG playback; tempo and four instrument
levels are editable, while lyrics are displayed **text cues**, not
sampled vocals. L/R changes tabs, D-pad edits, A changes a value,
SELECT previews, B exits. Every slot saves its own arrangement in
a checksummed 24-byte extension without changing the main SRAM format.
See docs/BORE_ADVANCED_STUDIO.md.


The new ambient street observations describe five areas of Old Quarter; A on a neutral approach to the Last Bus prioritizes the marked objective. A skillful FACTS parry can restore a point of focus, while CARE prevents one missed hit. These actions are optional and preserve the same save and story layout.

The basic studio now offers Song, Notes, Mixer and Live before the four-take unlock. START then A opens the goal picker directly. See docs/STUDIO_CAMPAIGN_ACCESS.md.

### Mirror Orchard street fights

Press **A** beside Ratio Rat, Badge Lord or Lore Warden to fight on that street. Danny starts in FACTS. Press **R** during a street fight to switch between the longer FACTS counter and the CARE guard. The second round begins as soon as you win the first. **START** lets you walk away. Afterward, **B TALK** recalls the original encounter dialogue.

Use the D-pad to approach, retreat and sidestep. **B** jabs, **L** kicks and **A** counters. A raised guard stops a jab and a lowered guard stops a kick. A clean block pushes Danny back. Change level or step off the center line. Tap **L** after a landed jab to link the kick, or after a successful timed **A** counter to launch a counter-kick follow-up. The HUD identifies high/low guards, an imminent reachable counter, and the brief **L RIPOSTE** window. The kick still has to connect. Four damaging contacts win a round. The new counter-kick and guard cues await integrated verification.

The oblique street camera shares the town's projection and depth data. The fighters plant, extend and recoil at native 240×160. The town, fighters and furniture use independently implemented fixed-point math. [Development handoff](docs/DEVELOPMENT_HANDOFF.md)

For a sporting match, stand one tile past the **Park Shed** door on the park side and press **B** to check in. Choose a tactic for a two-round match, or press **R** at the first tactics menu to toggle the **Coach Drill**. Press **SELECT** to cycle free spar, jab + linked kick, timed counter and dodge + kick. The counter lesson finishes only on a successful timed A counter. For footwork, step away from the threatened line during windup without retreating, then return to the center and land L during an opening. On-screen coaching cues show the next action. **START** leaves any activity. All lessons and bouts are optional practice with no extra save fields or compulsory reward gates. [Before and after the same kick](docs/screenshots/badge-before-after.mp4) · [Street fight from start to finish](docs/screenshots/street-quick-start.mp4) · [All three street rivals](docs/screenshots/combat-bouts.mp4) · [Park Shed footage](docs/screenshots/park-coach.mp4) · [Performance measurements](docs/screenshots/combat_cadence.txt)
