# Danny Steele: The Lending Shelf and outdoor rendering

## Intent and authority

The user explicitly asked to push future work directly to main and to expand,
improve and optimize Danny. This pass adds a connected optional chapter to
the preserved complete game and reduces proven overhead-renderer waste.
Root selected the implementation details below under that continuing request;
the existing C11/GBA architecture, artwork and save compatibility remain.
All completed work goes to main. Local isolated worktrees are implementation
tools; no new remote feature branch or pull-request stack is part of this pass.

## Approaches and decisions

For the chapter, deriving only four phases from spare workshop flag bits would
limit the story and mix unrelated state. A dedicated relay byte is clearer:
pack the transient scene (only values 0, 1, 2) into two unused combat-mask bits
and reuse its former byte. The host and ARM Story size must remain 62 bytes.
Version 2 of the existing eight-byte workshop sidecar stores that byte; version
1 still migrates every original workshop completion.

For rendering, another screen cache would consume scarce RAM and the archived
first-person experiments already show poor trade-offs. A conservative building
visibility check needs no new cache or artwork and avoids constructing objects
whose entire pixel envelope is outside the screen. Keep the shared scene
traversal broad, including signs and other tall objects. Defer facade copy
specialization unless measured evidence after this change warrants it.

## The Lending Shelf

Unlock after letter, BORE stamp and Mara's promise under the existing safe
exploration predicate. Add LENDING SHELF as destination index 5 / target 19
in START → A, preserving all five existing choices. Make six rows actually fit
both native and fallback layouts, without covering the hint/footer.

| Phase | Place and action | Durable result |
| --- | --- | --- |
| 0 | Annex: MAKE A COPY / LATER | Agreement → 1 |
| 1 | Repair: finish its workshop, COLLECT / LATER | Listening set → 2 |
| 2 | Music studio: complete four saved takes, COPY MASTER / EDIT MORE | Actual saved music copied → 3 |
| 3 | Annex: finish workshop, MY NAME / OUR STREET | Sleeve credit choice → 4 |
| 4 | Post: finish workshop, LAUNDRY / PARK | Venue choice → 5 |
| 5 | Selected venue: finish workshop, SET IT DOWN / LATER | Listening shelf prepared → 6 |
| 6 | Venue: PLAY / LATER | Authored listening scene → 7 |
| 7 | Annex: FILE RECEIPT / LATER | One-time +1 bond and +1 spark, each capped at STORY_STAT_MAX; phase 8 |
| 8 | Selected venue: LISTEN / LEAVE | Replay the current saved master, no extra reward |

Existing workshop completions and recorded takes count. Every new handoff still
requires an explicit action and completed dialogue; a veteran save must not
skip the story. A fresh route connects four workshops (12 rounds), the four-take
project and real walking. The player may change the tracked destination to
restore ordinary A interactions; street B workshop/risk and R revisit controls
remain available. The studio editor remains accessible.

Write roughly 30–40 concise pages, including both venues, both sleeve choices,
existing-work acknowledgments and truthful wording after an erased early music
session. Respect the existing 24-character line/22-character speaker limits.
No crowd or instant fame; this is a practical copy used in everyday life.

Only final A confirmation commits phase, pending choice and final reward.
B and A+B cancel menus and dialogue before the phase changes. Canceling keeps
completed workshop/studio work but changes no relay choices or resources.
Directional dismissal follows the existing held-key suppression contract.
Completed listening is replayable without rewards or duplicate progression.

## Presentation

Reuse original room artwork and palette in a focused new renderer if useful.
Animate the repaired set being handed over, the sleeve label being inserted,
and ordinary neighbors listening with small physical gestures. Draw the selected
credit on the sleeve. Play the actual edited/saved master through existing PSG
playback, without inventing a substitute track. Retain a set and sleeve on the
chosen room's counter/shelf after completion. Leave all original art banks intact;
the consequence is an overlay. No additional framebuffer or runtime image cache.

## State and persistence

Pack `cult_pre_wins:3, cult_post_wins:3, scene:2` in one uint8_t unit. Replace
the former standalone scene byte with `relay_state`. Validate all mask/scene
combinations and ABI offsets; save codecs serialize named fields.

Relay low nibble is phase 0..8; 0x10 means OUR STREET; 0x20 means PARK.
Bits 6–7 are reserved. OUR STREET cannot precede phase 4; PARK cannot precede
phase 5. Encode only canonical state and reject malformed v2 records atomically.
Keep `INTERIOR_EXT_OFFSET=0x1a0`, `INTERIOR_EXT_LEN=8`, existing CRC and slot tag.
Version 2 stores relay_state at byte 6; bytes 4–5 remain 14 workshop bits.
Version 1 retains its 0x67 marker and migrates relay_state=0. Main SRAM v1–v5
and all other companion regions remain unchanged.

There are 255 existing dialogue IDs. Reserve only ID 255 as D_RELAY and select
its ROM-backed script through an explicit transient cue in the mutually
exclusive studio bytes. Keep dialogue uint8_t. Do not open relay dialogue inside
an active workshop/editor. Query/commit by its captured cue, so re-entry cannot
advance the wrong phase. The story audit must cover every new script variant.

## Priorities and continuity

Urgent rescue and clinic objectives override the relay at every phase. The
normal day clock continues; an appointment due during dialogue is delivered
when it ends. Rescued-Mara continuation may proceed, without erasing harm.
The chapter never gates an ending or requires the cafe show, rooftop art,
city tour or Mirror Orchard. Do not grant missing core promises, STORY_ART,
or remove bad choices. Use transformed site coordinates in all 192 worlds.

## Renderer contract

Inside building(), reject sy<=-16 or sx>=240 before preparation. After obtaining
canonical identity and district height h, reject sx<=-32 for ordinary buildings
or sx<=-84 for Potheads; reject sy-h>=164 ordinary or >=173 Potheads. These are
conservative envelopes for all roof, eave, chimney, cutaway and sign pixels.
Keep global tile/depth limits, painter order and all visible artwork unchanged.
Prove complete-frame equality against the frozen pre-change painter, including
all world seeds, movement interpolation, clipping boundaries and sign/cutaway.
Measure baseline and candidate with the same ARM compiler and emulator. No FPS
claim comes from host timings or operation counts. Keep only a non-regressing
candidate; report actual saved cycles or presentation rate honestly.

## Release acceptance

Keep Story=62, static IWRAM<=24576 and EWRAM<=196608; all existing four cache
budgets, original 132-/84-tick shots, 28 rooms, 42 rounds and 192 layouts remain.
Run focused regressions, the complete host workflow, local ARM memory/runtime
checks, independent review, then direct-main CI and actual controller/SRAM
playthrough. Deliver the matching ROM and ZIP with source and hash provenance.
