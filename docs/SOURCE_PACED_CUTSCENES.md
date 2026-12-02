# Source-paced Potheads cutscenes

## December 2 street take

After Danny turns and the sign clears the sun, the camera holds across the
street. A dark SUV and two light sedans pass from left to right in their
recorded order. Danny's cast shadow stays still near the bottom of the
frame. The parked pickup, shopfronts and rounded garage roof mark the far
side of the road.

The owner supplied `VID_20261202_133120655.mp4`, SHA-256
`a724011c9907ccf0b524a34181718738ecd40ea140194952cc330b2f43a71d48`.
The working frames were registered to the first picture. Each vehicle
has its own wheel, bumper and height measurements and corresponding body,
glass and light contours. The intervening poses are interpolated. The
horizon is reframed by 18 native pixels to show both the rooflines and the
foreground shadow. The game uses 164 of the 165 source pictures' time slots.
At the native GBA clock the street shot runs 5.49 seconds. The previous
profile and dance timings carry over.

[Watch the silent mGBA capture of the turn and three-car pass](screenshots/profile-to-traffic.mp4)

## Earlier December 2 profile and street pass

That cut starts with a foreshortened side profile, turns to the
measured frontal view, and lets the sunlight clear the sign. At the flash
the camera cuts to a fixed street composition. Danny's cast shadow holds
across asphalt, curb and concrete while the silver sedan turns away and a
second car passes in the far lane. The silver sedan's body panels share a
single projection driven by the recorded wheel and bumper positions.
The new profile in-betweens and far-lane car motion were authored for the
game. Both shots retain their original playback lengths.

[Watch the real-cartridge excerpt](screenshots/profile-to-traffic.mp4)

## November 29 reference and timing record

This November 29 pass continues directly from main's verified Lending Shelf
release. It improves the third-caption insert, using the owner's recovered
original clips. The dance, city descent, final roll, all seven captions and
complete campaign remain present.

## What changes on screen

The sun shot now begins with the large inverted Potheads sign and the small
cropped yellow costume edge. Danny's face enters from the left as the camera
pulls back. Independent head/hood and cardboard transforms follow measured
positions, scale and rotation; the board is no longer attached to the head's
camera transform. Its late movement follows the source instead of adding an
exaggerated thirteen-pixel dip. The existing canonical Potheads print stays on
one rigid plane. The virtual card extends past the source crop; these are not
claims that its offscreen corners were observed.

The sun emerges beside the hood late in the shot. A restrained palette veil
keeps sunglasses, beard and cloth distinct. The large opaque discs and face
stipple were rejected in native visual review. The brief final bright flash
remains an authored transition, rather than a claim that the source becomes
fully white. The initial crop uses only observed yellow-edge positions; it
does not fabricate an offscreen head. Last head keys under strong flare retain
the previous source-reviewed estimates because color registration there is
less reliable.

Traffic now follows one prominent silver sedan, from the large clipped side
and wheels through its receding rear view at the upper right. A late background
vehicle retains the observed street context. The curb and cast shadow move
continuously with the camera instead of changing only every ten ticks. The
car does not loop back across the screen. All previous car art remains in
source history and the artwork file.

| Insert | Prior duration | Current duration | Independent pictures |
| --- | ---: | ---: | ---: |
| Sign, face and sun | 132 ticks | 180 ticks, about 3.014 s | 90 |
| Sedan, curb and shadow | 84 ticks | 206 ticks, about 3.449 s | 103 |

These are source-guided native game pictures, not embedded video or a claim
of pixel-exact photographic rotoscoping. The source streams last 3.0315 and
3.432856 seconds. Game timing follows the GBA's approximately 59.7275 video
ticks/s and presents one picture every two ticks.

## References and preservation

Original files were decoded with timestamp passthrough so the initial longer
exposure in the sun clip did not create a duplicated frame during analysis.
The original video, extracted frames and analysis images remain private.
Public data consists of compact measured coordinates and authored game art.

| Private source identity | Decoded frames | SHA-256 |
| --- | ---: | --- |
| `3791.mp4`, 1920×1080 | 90 | `68d9122f858627051035796b393cbd15c42643bba731c6f080689cce44a5fdb5` |
| `3788.mp4`, 1920×1080 | 103 | `7688ddf74e62f78cb395a42db9c5d898d04840bbc72c1ee679fcb1d992c63804` |
| `307530.mp4`, 1280×720 | 548 | `9181173802c83b52e945ea2f7043eb3367ecbf78401c0f76bdf9911fca8971b8` |

The original 120 dance poses and generated motion header are unchanged. The
28 workshop rooms, 42 rounds, 192 worlds, Spare Chair, Lending Shelf, rescue,
studio records, three endings and saved-game layouts are retained.

## Clock and cache design

The 386-tick insert uses the existing two transient editor bytes. One stores
the elapsed tick pair plus one; the low bit of the other stores parity while
retaining its opening tag. Story remains 62 bytes. The scene clock reserves
the complete insert window before its saturation point, so even a player who
waits about eighteen minutes before advancing gets an exact held dance clock.
The reserved window is specific to the opening dialogue; paid work shifts
and other scenes keep their existing clock ceilings. A advances freely, B or
A+B skips, pause freezes, and a finished insert does not repeat.

Sun uses the existing independently addressed CAM1 format. Both CAM1 callers
check the actual linked bank length, including a short-header guard, before
reading its dictionary or map. The live sun painter rounds each tick to its
source-picture pair, so all 180 live ticks match the 90 cached pictures.
Traffic uses TRF2:
an immutable dictionary of four-pixel words and independent compressed picture
records. Common indices take one byte, rare indices two; short runs reuse the
previous word or the corresponding previous row. Decoding writes directly to
the existing frame, with actual linked-size, table, index, run and output
bounds checked. Failed cache access uses the source painter. No extra static
RAM or framebuffer is allocated, and the palette remains at 64 entries.

| Cache | Current bytes | Unchanged limit |
| --- | ---: | ---: |
| Dance ROT3 | 872,060 | 1,258,291 |
| Descent CAM1 | 896,928 | 1,048,576 |
| Sun CAM1 | 720,404 | 786,432 |
| Traffic TRF2 | 295,633 | 409,600 |

The old traffic plates used 399,600 bytes. The new bank saves 103,967 bytes
while increasing from nine stepped backgrounds to 103 complete pictures.
An LZ4 picture prototype fit but required over 1.26 million GBA cycles per
picture, so it was discarded. The chosen Thumb/size-optimized decoder in ROM
measured 327,516 mean and 352,105 worst-case cycles in isolation. The ARM
alternative failed the actual-game two-video-frame interval; the selected
version restored 103 flips across 206 video frames in the diagnostic game.
The final integrated ROM confirms the same 103/206 traffic cadence and 90/180
sun cadence. Every complete interval in both inserts is two video frames.

## Verification and captures

New regressions cover ordinary-input clock overflow and saturation, pause,
early advance, skips, independent sign/head projection, initial face crop,
readable glare, final flash, measured wheel landmarks, continuous ground
movement, palette/buffer guards and malformed independent picture records.
CAM1 regressions cover separately allocated short banks, inconsistent lengths,
overflowing map extents, unaligned pointers and invalid dictionary indices.
The cache builder restores all 90 sun and 103 traffic pictures in reverse
order and compares exact native pixels. Existing dance, gameplay, save and
rendering regressions remain enabled.

All 75 host workflow groups passed after the final review corrections. The
matching-ROM emulator run reports zero runtime failures, emulator errors or
dropped input samples. The capture workflow now requires complete phases,
one flip per picture with a one-boundary allowance, and no internal interval
over two video frames. It rejects the previously measured 74/206 traffic
regression instead of simply reporting it.

The gallery retains every previous filename and adds seven source-corresponding
views: sign first, face entry, face reveal, pre-sun hold, readable flare,
near sedan entry and the final traffic composition. Actual-ROM filming now
lasts 38 seconds and derives its caption inputs from the insert duration.
See the [development handoff](DEVELOPMENT_HANDOFF.md) for the final source,
workflow outcomes, artifact hashes and measured runtime results.

Source `5cc5fee215fa5aae5759c81723696eb7984fbf0b` passed all three required
main workflows. The official 6,532,804-byte ROM matches the opening capture
and the ROM inside the published ZIP. The 38.006-second capture confirms the
two-VBlank cadence throughout both inserts and reaches all seven captions;
ordinary-input runtime and all four campaign/save routes also pass. The
handoff records the exact identities and retained performance limitations.
