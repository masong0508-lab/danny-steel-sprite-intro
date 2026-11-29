# Danny Steel — runtime, rendering and release validation

## Local ARM measurement of clipped diamond copies

The next town pass specializes the four common horizontally clipped tile
positions without changing their pixels. At the stationary Potheads storefront,
the ordinary devkitARM 16.1.0 ROM now presents a completed page every four video
frames instead of every five: **14.932 versus 11.946 page changes/s**, a 25%
increase for this measured route. The opening and both first-person windows
retain their earlier cadence. This is an mGBA 0.10.2 measurement, not a physical
hardware result or an all-world frame-rate claim.

Actual ARM instruction sampling identified the diamond detail painter and its
ROM edge helper as about 31% of the measured overhead draw. The new helper
batches the same contiguous visible bytes at x = -24, -8, 216 and 232, only
when all painted rows are visible and the buffer is aligned. Other clipping
positions and buffer alignments retain the existing path. It adds no work RAM,
framebuffer, palette entry or game-state mutation.

The local baseline is source `5d49db9af6919472cdb37fd4aaf28e5c7d9ac0c2`;
the isolated renderer change is `ab67423b1d04154caf013395d4458f8ae0a0a3ea`.
Both used the ordinary source-only Makefile, devkitARM 16.1.0 and identical
opening-cache payloads.

| Local cartridge | ROM bytes | ROM SHA-256 |
| --- | ---: | --- |
| Baseline | 6,532,804 | `a427280e91f44a88345001226fd5ad9155db807c8fcd3f32eaf230ff2c9f5134` |
| Clipped diamond copies | 6,534,652 | `da9687789b5cee354493e9297b9d76b0738d81ad049247cbd921191f4dd6f8d6` |

| Standard 600-video-frame window | Baseline page changes/s | Candidate page changes/s |
| --- | ---: | ---: |
| Opening | 29.764 | 29.764 |
| Potheads storefront | 11.946 | 14.932 |
| First person, stationary | 28.968 | 28.968 |
| First person, walking | 15.031 | 15.031 |

The read-only instruction observer followed the matching ELF entry and return
addresses and checked the same Story position. The faster presentation changes
the draw count: 119 complete baseline draws versus 150 candidate draws in the
window. Consequently the existing paired `overhead_cycles` equal-call-count
guard correctly refuses to pair these two runs. Collect each ROM's trace
independently, then compare common game ticks, rather than pairing rows by
index or weakening the guard.

| Complete draws at the 30 shared game ticks | Minimum cycles | Mean cycles | Maximum cycles |
| --- | ---: | ---: | ---: |
| Baseline | 1,027,933 | 1,028,331.03 | 1,028,687 |
| Clipped diamond copies | 926,395 | 926,793.97 | 927,149 |
| Paired savings | 101,534 | 101,537.07 | 101,542 |

The average saving is **9.874% per draw**. The
[30 matching-tick readings](measurements/overhead-diamond-cycles.csv) cover
ticks 965 through 1545 in steps of 20; their SHA-256 is
`123f4a47fda69a5adfc13302699af14a68a30430faf4938c4572c4d0abf0c86e`.
Every corresponding 38,400-byte framebuffer was also compared directly:
**1,152,000 bytes matched**. An independent reviewer repeated this comparison.
The concatenated pages in ascending tick order have SHA-256
`b8b44afe1488284a239afe21df5cc9fd7bb948e344eded71b122755cf817b61d`
for both runs; the CSV's FNV column is an additional diagnostic, not the
byte-comparison procedure.

The host checks cover 64,064 independent material-copy fixtures, including
all 26 materials, four destination alignments, the four specialized x values
and their immediate neighbors, and both vertical clip edges. A separately
compiled frozen baseline and the checked-in scalar crop oracle both match all
26,880 seeded scenes and 412 boundary fixtures. The atlas data and scene
traversal are unchanged. Address and undefined-behavior sanitizers pass the
primitive/scene suite. Static IWRAM remains 24,328/24,576 bytes and EWRAM
190,768/196,608 bytes. The isolated optimization costs 1,848 additional ROM
bytes; final combined-release sizes are recorded in the development handoff.

## Local ARM measurement of whole-building clipping

Skipping fully offscreen buildings at the Potheads storefront reduced the
mean cost of an overhead draw by **13,954 emulated CPU cycles (1.34%, or
0.832 ms)**. The displayed interval remained five video frames there. The
painter includes the chimney and blade sign when deciding whether a building
can contribute a pixel.

Both local builds used devkitARM 16.1.0 and the same source-only Makefile.
The baseline used `dbdd7e074e224b3cd31d251a980c7b12995abe37`. The candidate
added only the building rejection to those cartridge sources. SHA-256 identifies
these local measurements separately from published cartridge evidence.

| Local cartridge | ROM bytes | ROM SHA-256 |
| --- | ---: | --- |
| Baseline | 6,448,384 | `61769461a88cafa48c39149bc8c8827a3010186266f6200a181ea730376f8ffd` |
| Building rejection | 6,448,568 | `aa32562f1373b7355bfcc856efaca7414c8a3d7e1841a89978846f8cb98aa3ec` |

The ordinary mGBA 0.10.2 cadence probe counted Mode-4 page changes in four
600-video-frame windows. Both local ROMs produced the following results.

| Scene | Page changes | Changes/s | Complete intervals, min / mean / max (video frames) |
| --- | ---: | ---: | --- |
| Opening | 299 | 29.764 | 1 / 2.007 / 3 |
| Overhead town | 120 | 11.946 | 5 / 5.000 / 5 |
| First-person, stationary | 291 | 28.968 | 2 / 2.062 / 3 |
| First-person, walking | 151 | 15.031 | 2 / 3.973 / 5 |

For finer timing, a separate mGBA 0.10.2 observer followed the same controller
route and stepped the uninstrumented ROMs through the overhead window. At
each `hd_isometric_draw` entry it checked the matching ELF address, the
prefetched instruction and the Story position `(20,11)`. It recorded the
unsigned difference in `mTimingCurrentTime` from entry to the caller's return
address. These elapsed cycles include interrupts during the call. Both windows
contained **119 complete calls at the same game ticks**, from 965 through
1555 in steps of five. The window boundaries exclude partial calls.

| Cycles per complete overhead draw | Minimum | Mean | Maximum |
| --- | ---: | ---: | ---: |
| Baseline | 1,041,523 | 1,042,234.18 | 1,042,582 |
| Building rejection | 1,027,576 | 1,028,280.53 | 1,028,627 |
| Savings at matching ticks | 13,947 | 13,953.66 | 13,959 |

The [119 paired readings](measurements/overhead-visibility-cycles.csv) have
SHA-256 `fcfd5471fd53551a68633eea7dceb66b3c1f657e68dcc2704b3c51a68cd7913a`.
The observer counted 168,537,608 and 168,537,612 cycles respectively across
the 600-frame windows (nominal 168,537,600). To reproduce with mGBA
0.10.2 headers and library,
set `BASE` and `CAND` to the two build paths including the ROM basename
without its extension. Use the ELF produced alongside each ROM.

```sh
set -eu
cc -std=c11 -O2 -Wall -Wextra -Werror -Isrc tools/overhead_cycles.c -lmgba -lm -pthread -o overhead_cycles
entry() { arm-none-eabi-nm "$1.elf" | awk '$3=="hd_isometric_draw" {print $1}'; }
./overhead_cycles "$BASE.gba" "$(entry "$BASE")" "$CAND.gba" "$(entry "$CAND")" > overhead-trace.txt
awk '/^tick,|^[0-9]+,/' overhead-trace.txt > overhead-trace.csv
cmp docs/measurements/overhead-visibility-cycles.csv overhead-trace.csv
sha256sum overhead-trace.csv
```

The two builds each used 24,328 bytes of static IWRAM and 190,768 bytes
of static EWRAM. Story occupied 62 bytes. The additional 184 ROM bytes
were linked text. The actual-ROM runtime probe reported zero failures,
zero dropped input samples and 12/12 single-frame camera taps. A separate
mGBA 0.10.5 capture produced eight byte-identical pairs of 240×160 PNGs
along the same route.

The host equivalence test compares the complete 38,400-pixel canvas against
the frozen pre-change painter for 26,880 scenes and 412 clipped-building
fixtures. It covers all 192 layouts, both sides of the town/landscape camera
transition, four facings, idle and all four moving phases. The fixtures
include the last column of the blade sign, its top row, its cutaway pier and
an ordinary chimney's final visible row. Both frames have independent guards,
and every scene comparison checks that each painter preserved Story.

## Verified production release — full-reference opening, PR #16

[PR #16](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/16)
merged as `00fc2b1296ff2b591771e4ee39aa15ec39cb84df`. The main
[build workflow](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/44983584093)
passed all 45 host gates, devkitARM compilation and the static-memory gate.
The main
[capture workflow](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/44983584095)
passed the actual-ROM runtime route and recorded the whole opening in mGBA
0.10.2. The production compiler is devkitARM 16.1.0; the immutable build-image
identity and compiler output are retained in `screenshots/arm_build_toolchain.txt`.

The 899,440-byte ROM was published in commit
`497398be0f5b3904271a98fe746ea493997555da`. Its downloaded bytes were checked
against Git blob `a54395d72c427d2f54c428faa5d55de5fad4f72d` and the exact
ROM SHA256 recorded by the opening-film capture:

`5179c81d3e7bbb951d5a33571757b9be186ded54117b46ec3958264f48423159`.

The production film has 1,434 video intervals over 24.009041 seconds. It reaches
all seven captions through six normal A taps, with zero cinematic/runtime clock
discrepancy, dropped input samples or emulator errors. The separate runtime
probe reports zero failures. The source dance includes the final hand-supported
floor rotations and partial right-edge crop; the held final pose is measured
separately from the moving choreography.

| Production opening phase | Video samples | Page changes | Changes/s |
|---|---:|---:|---:|
| Aerial descent | 181 | 31 | 10.230 |
| Standing/sign work | 569 | 190 | 19.944 |
| Floor work | 523 | 189 | 21.584 |
| Final hold | 161 | 81 | 30.049 |

These finite-window counts include completed pages with identical pixels.
The final hold is not an animation-rate claim. The slowest complete descent
gap is six video intervals (100.456 ms); 30 FPS throughout the opening remains
unmet. This release has not been measured on physical GBA hardware.

The downloaded production ROM was tested again in local mGBA 0.10.5. Its
600-video-frame route windows reproduce CI's 19.810 opening, 14.932 town and
9.955 first-person page changes/s. Complete intervals are respectively three,
four and six video frames. The prior published PR #15 first-person result was
8.461 changes/s with seven-frame intervals. Full timing and hash evidence is
in `screenshots/pr16_release_verification.txt`.

Production static IWRAM is 20,112 bytes (11,064 code + 9,024 BSS + 24 data),
below the 24,576-byte gate. EWRAM remains 38,400 bytes. Source motion is 7,480
ROM bytes and the immutable settled storefront is 22,476 ROM bytes; neither
introduces an additional runtime framebuffer or heap allocation.

## Full-reference opening: local verification

The opening now covers all 548 source frames with 110 measured key poses,
including inversion, changing palm support, repeated floor rotations and the
partial right-edge exit. This pass also preserves the exact first-person
occlusion optimization and corrects hand-held paper/record-player staging.

The final local ARM build uses GCC 14.2.1 (`15:14.2.rel1-1`, 20241119) and mGBA
0.10.5. Its ROM is 903,228 bytes with SHA256
`ac7c726fa4640608e4166a0175144d6f05c04261c3b202305f302d9b77949378`.
The production devkitARM binary is built and measured separately by CI; the
film manifest records that exact compiler/container and binary identity.
Do not substitute local compiler measurements for production evidence.

The normal-input local 24.009-second film retains 1,434 video scanouts, advances
all seven captions using six A taps, and reports zero lost input samples,
emulator errors or cinematic/runtime clock discrepancy. The 600-video-frame
route probe measured 19.710 opening page changes/s, 14.932 town and 9.955 first
person. The opening route includes a partial transition at its window edge;
its complete standing intervals are three video frames each.

A separate breakdown of the full capture keeps the held final image out of the
motion rate:

| Observed cinema-clock window | Video samples | Page changes | Changes/s |
|---|---:|---:|---:|
| Aerial descent, <180 | 181 | 30 | 9.900 |
| Standing/sign work, 180–749 | 568 | 189 | 19.874 |
| Floor work, 750–1273 | 524 | 188 | 21.429 |
| Final hold, 1274+ | 161 | 81 | 30.049 |

These are finite-window page-transition counts; partial boundary intervals
can shift the rates slightly. They include repeated completed pages, not just
changed image content. The aerial descent remains the slowest phase, with a
maximum observed seven-video-frame gap (117.199 ms). This is not a claim of
30 FPS throughout the game or the opening.

Static memory is 20,272 bytes IWRAM (11,224 code + 9,024 BSS + 24 data) and
38,400 bytes EWRAM. The immutable settled-storefront stream costs 22,476 ROM
bytes and adds no framebuffer or runtime cache. It is generated from the same
projected architecture and tested against every pixel at four alignments.
The measured motion itself occupies 7,480 ROM bytes.

All 45 host workflow gates passed locally. The full-duration opening also
passed ASan/UBSan; the actual ARM runtime probe reported zero failures, lost
inputs or emulator errors. Eleven real ARM drawing samples were compared with
the portable painter across aerial, standing and floor phases. CI reruns the
complete source checks, RAM gates, runtime route, presentation measurements
and full film before publication.

Current production evidence lives in `docs/screenshots/opening_film.json`,
`arm_build_toolchain.txt`, `opening_capture.txt`, `emulator_cadence.txt` and
`runtime_verification.txt`. The reports below preserve prior-release baselines.


This gate records what the GBA build actually does and which evidence is
required before publishing it. The current continuation fixes missed input
and lost elapsed time during slow rendering, accelerates existing painters,
and makes the six studio pages reflect the real editor and sequencer.
Save formats, story branches, map collision and the shared 240×160 canvas
remain unchanged. The rendering fast paths must preserve their reference
pixels; deliberate studio presentation changes have separate functional
and visual checks.

## Runtime and presentation contract

- **VBlank captures time and input.** The interrupt records one key sample
  per video frame in a fixed 64-entry `uint16_t` queue: 128 bytes plus its
  counters, with no heap or second framebuffer. It also extends the existing
  music timer and publishes a completed hidden page when one is ready.
  Story mutation, painting and audio sequencing remain on the main thread.
- **Main processes samples chronologically.** A slow draw can delay when
  an action is applied, but its press/release history and elapsed simulation
  ticks are retained within the queue's capacity. At most 64 samples are
  consumed in one call. Overflow discards the oldest sample, retains recent
  chronology and increments a diagnostic; acceptance probes require zero
  overflow. This is a bounded recovery policy, not unlimited buffering.
- **Rendering uses elapsed video frames.** A new draw requires consumed
  input, no outstanding page publication and at least two real video frames
  since the preceding draw started. The old alternating-call idle update
  is gone. This is a pacing rule, not a guarantee of 30 completed frames/s.
- **A complete page reaches VRAM before publication.** The renderer paints
  into the existing 38,400-byte shared EWRAM canvas. DMA3 transfers the whole
  aligned page into hidden VRAM, and only then can VBlank flip the display.
  The two hardware VRAM pages do not require another EWRAM bitmap.
- **Clock continuity is distinct from response latency.** The music IRQ
  extension prevents timer wraps from being lost while main is painting;
  it does not run PSG sequencing in the interrupt. Note events can still
  be delayed until main resumes. Likewise, an accepted button sample may
  need another completed presentation before its result becomes visible.
- **Menu handoff preserves the held button state.** The A press used to
  confirm New Game no longer becomes an extra opening-dialogue press.
  Menu and gameplay transitions are covered by the actual-ROM probe.

The earlier synchronous runtime did not process gameplay every VBlank when
rendering overran. Claims that it guaranteed that behavior were incorrect;
its software tick counter advanced only when main returned from drawing.

## Local ARM validation for the continuation after PR #14

These measurements were collected with **Debian ARM GCC 14.2.1 and the
official devkitPro CRT/specs**, running the resulting ARM ROM in **mGBA
0.10.5**. Both columns use locally rebuilt ARM binaries. The baseline is
the PR #14 source rebuilt with that compiler, not the downloaded PR #14
production binary. Final production acceptance is recorded separately below.

### Presentation cadence

Each window covers 600 emulated video frames. Rates count displayed Mode-4
page changes, including identical content, per elapsed emulated second.
They do not measure host execution speed.

| State | Local PR #14 source rebuild | Local candidate | Baseline / candidate interval |
|---|---:|---:|---:|
| Potheads opening | 14.932 page flips/s | 19.909 page flips/s | 4 / 3 video frames |
| Overhead town | 9.955 page flips/s | 14.932 page flips/s | 6 / 4 video frames |
| First-person town | 1.394 page flips/s | 7.466 page flips/s | 43 / 8 video frames |

The candidate's sampled first-person interval is **133.942 ms**, corresponding
to 7.466 page flips/s, still below the intended 30 FPS. Three scripted samples do not
certify worst-case behavior in every location, studio page, battle or ending,
and no physical-GBA performance result is established here.

### Input and simulation timing

The completed local `runtime_probe` run verified:

- 600 processed simulation ticks for 600 video frames, with queue depth
  0 → 0, in each of the opening, overhead and first-person samples.
- All **12/12 one-video-frame camera taps** retained, compared with **2/12**
  in the local PR #14-source baseline test. Observed simulation-state response was
  1–6 video frames; this is not a measurement of final visible response.
- Four short first-person turns applied once, with observed state-response
  intervals of 1, 7, 8 and 3 video frames.
- Zero queue overflow, one action for a held camera button, correct held
  movement, and successful pause, quit, menu and restart transitions.
- Correct held-A handoff from the menu and exactly one dialogue-page advance
  for a fresh one-frame A press.

All **43 host workflow checks** also passed locally. The actual-ROM probe
uses symbols from the matching ELF and reads state without patching the ROM,
writing game state, injecting cheats or loading a user's save. Companion
screenshots verify that its route reached the intended scenes.

### Linked memory at this local checkpoint

| Static section budget | Measured candidate | CI limit |
|---|---:|---:|
| EWRAM | 38,400 bytes | 196,608 bytes |
| Total IWRAM: `.bss + .data + .iwram` | 17,296 bytes | 24,576 bytes |

The IWRAM total includes fast executable code, the input queue and static
state. These are linked static-section measurements, not measured peak
stack usage. The queue adds no image buffer. Final CI must report the exact
linked sections and ROM bytes for the source that is actually published.

## Verified production release — PR #15

[PR #15](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/15)
merged as `fd73feee131650313906c44cbf84cbf7bc28afbe`. The main
[build workflow](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/44977185075)
passed all 43 host checks, devkitARM compilation and the memory gate. It
reported 17,264 bytes static IWRAM (9,024 BSS + 24 data + 8,216 code),
38,400 bytes EWRAM and an 860,972-byte ROM.

The main
[emulator workflow](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/44977185083)
passed in mGBA 0.10.2 with zero runtime failures or emulator errors,
12/12 short camera taps, exactly one held-button toggle, all four turns,
timed movement, pause, menu exit and restart. Peak queue loss was zero.
All three clock windows account for exactly 600 video frames. The first-person
window processes 602 ticks while draining two previously queued samples;
opening and town each process 600 with no queue change.

The published ROM was downloaded, verified against its Git blob, and tested
again in mGBA 0.10.5. The previous downloaded PR #14 ROM was checked with the
same three-scene probe and emulator. Both raw runs and SHA256 hashes are in
[`screenshots/published_rom_comparison.txt`](screenshots/published_rom_comparison.txt).

| Published ROM comparison | PR #14 | PR #15 | Complete presentation interval |
|---|---:|---:|---:|
| Opening | 14.932 page flips/s | 19.909 page flips/s | 4 → 3 video frames |
| Overhead town | 9.955 page flips/s | 14.932 page flips/s | 6 → 4 video frames |
| First-person town | 1.493 page flips/s | 8.461 page flips/s | 41 → 7 video frames |

The final first-person interval is 117.199 ms, down from 686.451 ms in the
previous published binary. The local baseline's 1.394 page flips/s and
43-frame interval must not be labeled as the production baseline. The
production result still does not achieve the intended 30 FPS target.

Published ROM SHA256:
`9813e417aa3237f66d6e9c65c5cc906531999b5ba1d24d05482a3f9ad9e75b07`.

## Completed rendering and studio work

| Area | Mechanism and preserved behavior |
|---|---|
| Canvas primitives | Aligned word fills, contiguous full-width spans and ARM/IWRAM primitives retain the exact palette indices and clipping. |
| Isometric tile copies | Inline alignment-safe spans remove thousands of tiny library-copy calls; all 7,168 atlas bytes remain unchanged. |
| Town sprites | Person and tree painters clip bounds once and run their transparency loops in ARM/IWRAM, with unchanged art and foot anchors. |
| First-person walls | Columns with identical original quantized ray directions reuse traversal and shading work while retaining every native column and depth entry. |
| First-person floor | Walls are established first; exact depth comparisons skip only floor pixels that those opaque walls cover. Pixel loops execute from ARM/IWRAM. |
| Page transfer | DMA3 copies exactly one completed 38,400-byte canvas into the hidden VRAM page before display publication. |
| Studio interface | Real patch values, transposed note previews and sequencer events drive the six pages. Correct controls, stopped transport and lyric cues replace misleading feedback. |
| Studio overdraw | Nonoverlapping page bands and thin borders eliminate 46,536 redundant commanded rectangle pixels per frame with identical output for that isolated optimization. |

The full studio presentation pass reduces measured rectangle-write area by
42–51% across its six tabs. For example, NOTES falls from 95,426 to 49,306
commanded pixels, and LIVE from 100,251 to 53,111. These counts describe
renderer work; they are not emulator FPS measurements. No extra framebuffer,
heap allocation or decoded image atlas is introduced.

## Regression and release gates

- [`tests/frame_runtime_test.c`](../tests/frame_runtime_test.c) checks
  chronological taps and holds, elapsed ticks through blocked painting,
  completed-page publication, bounded overflow and counter wrap.
- [`tests/music_clock_test.c`](../tests/music_clock_test.c) checks timer-wrap
  continuity, main/IRQ sampling without double counting, restoration of
  interrupt state and absence of PSG sequencing in the clock callback.
- [`tests/video_present_test.c`](../tests/video_present_test.c) checks the
  full-page transfer contract and page boundaries.
- [`tests/hd_perspective_equivalence_test.c`](../tests/hd_perspective_equivalence_test.c)
  preserves **3,456 complete reference frames** across town positions,
  facings, animation and weather states, plus **136,140** independent
  floor/wall-depth comparisons. Four actual ARM-rendered frames at ticks
  729, 737, 745 and 753 also matched the original 38,400-byte pixel output
  exactly in local verification.
- [`tests/hd_studio_test.c`](../tests/hd_studio_test.c) verifies all six pages,
  stopped transport, visible grid/notes, actual transposed pitches,
  **384** voice-event combinations, palette/guards and read-only rendering.
- Existing exact-pixel checks retain **48,412** rectangle-span cases,
  **25,088** golden tile copies, **500** ellipse and **363** line cases.
  Story, rescue, save migration, music, endings and native graphics checks
  remain mandatory.
- [`tools/frame_cadence.c`](../tools/frame_cadence.c) measures the built ROM's
  opening, overhead and first-person presentation. It is informational and
  must be reviewed with the accompanying screenshots.
- [`tools/runtime_probe.c`](../tools/runtime_probe.c) verifies actual ROM
  timing, input and transitions using its matching ELF. Its assertions are
  a required runtime gate, with source-tagged results in
  [`screenshots/runtime_verification.txt`](screenshots/runtime_verification.txt).
- The devkitARM CI build must pass and emit its real linker-map budgets.
  The screenshot workflow must produce fresh captures and
  [`screenshots/emulator_cadence.txt`](screenshots/emulator_cadence.txt) from
  the same source. A published ROM must then be checked against that source
  and exercised in mGBA before claiming a playable release was updated.

The existing host render-cost probe remains a useful regression indicator
for the CI runner. Host microseconds cannot be converted into GBA FPS.
Future graphics work must keep its visible benefit proportional to its
measured cost, retain these gates, and prioritize the slowest remaining
scene rather than assuming that a scheduled two-frame interval is achieved.

## Historical measurements — earlier accepted builds

### PR #7 optimization acceptance — 2026-11-21

[PR #7](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/7)
merged after host tests and the devkitARM build passed on its feature branch
([workflow 44936047192](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/44936047192)).
That build measured 38,400 bytes EWRAM; 8,880 bytes IWRAM BSS plus 20 bytes
IWRAM data and zero explicit IWRAM code; and a 604,548-byte ROM. These are
historical totals, not the memory footprint of the current candidate.

Its exact-pixel optimizations carried ellipse scanline radii forward,
replaced per-pixel wall-texture division with a remainder accumulator,
encoded ten immutable town overlays in the existing 24×18 map, and used
single spans for axis-aligned lines. Measured operation checks reduced wall
texture divisions from 11,325 to 300 for 150 heights and ellipse comparisons
from 128,960 to 25,700; 363 line cases and 775 town coordinates matched.
These operation counts did not establish a real-device frame rate.

### PR #13 and PR #14 presentation history

The published PR #13 ROM measured 9.955 opening and 4.977 overhead-town page
flips/s in mGBA 0.10.5. After the art, visibility and first drawing pass,
the published PR #14 ROM measured 14.932 and 9.955 respectively on the same
emulator version. The downloaded PR #14 first-person sample measured 1.493
page flips/s; the local GCC 14.2.1 rebuild measured 1.394. The local and
published three-state comparisons appear separately above; historical rates
must not be presented as current results.
