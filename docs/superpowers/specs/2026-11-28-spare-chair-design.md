# The Spare Chair — campaign and cinematic milestone

## Intent and authorization
The user asks to start building the larger Danny Steele campaign and improve the world, writing, pacing, playability, cutscenes and sculpted rotoscope style. Earlier instructions authorize autonomous development. This milestone expands the existing bittersweet comedy adventure; it does not claim to finish the entire campaign. Preserve source-framed opening revision ebd9bf5, which replaces the rejected c6c0929 cartoon montage.

## Campaign
Add an optional causal chapter between clinic visits. At the cafe Danny may MAKE PLAN or keep CAFE TIME, then choose TAKE NOTES or WAIT OUTSIDE. Both are valid caring responses with unchanged ending eligibility. A rooftop rehearsal lets Danny say a question aloud without gating care. A day-three phone call reflects the agreement; the player walks to the clinic, meets Mara on its steps, then enters the consultation. The notes branch includes Mara inside; outside leaves her waiting at the real exterior bench. A shared pencil or umbrella supports the optional cafe reflection. REFLECT / CAFE TIME preserves ordinary cafe interactions.

A late first appointment still permits arranging company on the morning of the final consultation. Missing, unrescued and lost Mara never speaks or appears as physically present; rescued Mara may participate. B and A+B cancel without cost. Held modal-dismissal directions must not move Danny after closing; a fresh direction remains responsive. Ordinary creative work, neighborhood revisits and daily activities stay reachable.

Use the high three bits of the existing flags byte for agreement, outside choice and rehearsal. STORY_FULL stays 31. Normalize orphan outside/prepared bits and clear new bits on v1–4 migration; v5 remains 31 bytes and Story remains 62 bytes. Reuse four dialogue IDs with conditional scripts to remain within 255 IDs. Menus, notes, goal routing and native/fallback attendance use shared semantic queries.

## Cinematics
Separate head facing from pupil gaze. Later close portraits gain distinct head, neck, shoulder, cheek, jaw and costume planes with connected gestures and mouth/blink animation. Neutral legacy portrait callers retain their original pixels. These new portraits are authored geometric acting, not newly traced video performances. Original 120 source pose keys, dance contacts, cache frame equality, held film clock, 132-tick daylight insert, 84-tick traffic insert and music stay intact.

BORE approval visibly raises, strikes, inks and lifts one stamp once. Anchor the action to its actual caption, including readers who saturate the scene clock. One hand holds the stamp; no duplicated hands. Shot direction follows the actual speaker and partner. Review native game frames and exact-ROM emulator scanout, not concept art. An empty chair must read clearly when Mara waits outside.

## World and controls
New first-person left/right edges act immediately during translation cooldown without walking on that tick or repeating held turns. Opposing turns cancel. Modal precedence remains. The overhead horizon uses the fixed overhead camera heading and interpolated position, while first-person scenery uses player heading. Optimize diamond and tree atlas work only with exact-pixel clipping/equivalence checks. Host timing is not handheld FPS; measure the matching ROM and disclose any remaining low cadence.

## Constraints and validation
Preserve 192 layouts and seed-stable saves, hidden World Tools, landscape and hiking, city studies, studio, cafe exhibition, rescue and every ending. Keep native 240x160 indexed output and palette below 64, no extra framebuffer or heap state, existing ROM/cache caps and conservative RAM gates (24,576 static IWRAM; 196,608 static EWRAM). Raw reference videos/private mattes stay out of public git.

Use failing behavioral regressions, then full host workflow and exact cache checks, independent code/visual review, committed-source ARM build, normal-input emulator routes and real SRAM resume. Deliver only the exact verified ROM and ZIP with source and hashes. Preserve draft PR #68; do not merge.
