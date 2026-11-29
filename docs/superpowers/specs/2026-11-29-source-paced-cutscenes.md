# Source-paced opening cutscenes

## Goal and evidence

Improve the Potheads opening against the owner's recovered original clips,
continue development directly on main, and retain the complete game. The
current main baseline is `093f13bf12b62eb9fe99c33809eda09d90f6974e`.

The actual decoded `3791.mp4` has 90 frames and a 3.0315-second video stream.
It starts on a large, inverted, diagonally cropped sign. Danny enters from
the left before the camera settles on his face. The sun emerges beside his
hood near source frame 76; sunglasses, beard and cloth remain distinguishable
through the flare. The old insert starts near source frame 20, projects sign
and actor with one transform and paints opaque concentric glare discs.

The decoded `3788.mp4` has 103 frames and a 3.432856-second video stream.
A large silver sedan passes across the upper crop, turning from side to rear
as it recedes. The camera pans across the cast signholder shadow and curb.
The old insert uses three periodically repeating cars and nine coarse pans.
The original dance `307530.mp4` is also recovered and its established SHA-256
is verified. This pass retains its 120 reviewed pose keys and full choreography.

All original videos and analysis images remain private. Public additions
contain authored game geometry and compact measured coordinates only.

## Chosen behavior

1. Present the 90 sun pictures over 180 video ticks and the 103 traffic
   pictures over 206 ticks, at the existing approximately 30 Hz film cadence.
   The 386-tick insert pauses the dance clock, then resumes it exactly.
   A still advances captions and B skips; pause and long reading remain safe.
2. Restore the sign-first reveal, independent actor and board camera tracks,
   measured early rotation/scale, and the modest late board movement. The
   sign uses the game's existing Potheads print; actual clipped anatomy is
   not invented. Add palette-safe veiling glare that preserves
   facial features, followed by the existing brief authored transition flash.
3. Replace stepped traffic pans and looping traffic with continuous source
   framing and a single dominant silver car transitioning from side to rear,
   plus the observed late background vehicle. Existing car artwork remains.
4. Bake expensive drawing offline. Keep independent frame seeks, bounded
   decoding, exact cached/live pixel equality, palette and canvas guards.
   Traffic uses an independently addressed compressed word dictionary,
   decoded directly into the existing display buffer. The initial LZ4
   prototype was rejected after GBA cycle measurements exceeded the budget.

## Binding constraints

- Story remains 62 bytes; save versions 1–5, workshop sidecar v2 and studio records are unchanged.
- IWRAM static limit is 24,576 bytes; EWRAM static limit is 196,608 bytes.
- Cache limits remain dance 1,258,291; camera 1,048,576; sun 786,432; traffic 409,600 bytes.
- No additional framebuffer, heap, source video, private matte or palette expansion in the cartridge.
- Preserve every campaign route, all three endings, Mara rescue, Spare Chair, Lending Shelf, all 28 workshop rooms and 192 worlds.
- Preserve original dance keys, contacts, release, crop, authored roll and seven complete dialogue pages.
- Main publication uses a normal fast-forward; deliver a new ROM only after exact-source main build, capture and rotoscope workflows pass.

## Alternatives and verification

Keeping the short insert would retain its rushed source motion. Adding raw
traffic plates cannot provide smooth movement within the existing limit.
The selected design uses the otherwise idle transient editor bytes for a
bounded nine-bit insert clock, and immutable compressed pictures for motion.

Tests must catch the old 255-tick overflow, incorrect dance resume, accidental
early face exposure, coupled board/head motion, opaque premature flare,
stepped curb/shadow movement, car looping and bad compressed-frame bounds.
Visual review compares native frames to private references and baseline art.
Cartridge checks measure both complete inserts, inspect the complete opening,
exercise skip/input behavior, and retain the existing campaign regression gates.
The final record must distinguish source-guided game art from pixel-exact video.
