# Source-observed floor animation

This pass refines Danny's first inversion and the final right-cropped floor
sequence. It uses the recovered `307530.mp4` reference, whose SHA-256 is
`9181173802c83b52e945ea2f7043eb3367ecbf78401c0f76bdf9911fca8971b8`.
The original video, private source pictures and analysis masks remain outside
the public repository. The new public data is compact, authored vector art.

## What the pictures correct

The earlier joint-driven costume could point up the inverted torso instead
of hanging around the shoulders. It also covered observed waist exposure and
left background showing through the cropped hip near the right camera edge.
The new material track separates the hanging yellow lip and underside, dark
shirt, visible flank and finite trouser contour. Small fold and cuff parts
provide depth without changing the palette. The bag strap sits behind the
hanging garment where the source shows that overlap; the raised sleeve crosses
in front during the final turn.

These are material corrections around the existing choreography. All 120
anatomical pose keys, sign geometry, measured supports, source crop and timing
remain intact. No missing knee or lower leg is added outside the camera. The
face stays behind cloth only during the observed concealment and becomes
visible again as the shoulder turns.

## How the material track works

`src/potheads_floor_trace.h` stores twenty-eight material keys and two small
fold tracks, plus a three-key cuff facet for the partial face reappearance.
The five read-only tables occupy 2,156 linked ROM bytes. Their
points use the settled 240×135 film plane; each paint part has at most eight
vertices and uses the existing clipped polygon painter. No extra framebuffer,
palette, heap or writable static work area is required.

The source-only override is confined to two dance-local intervals. The first
is ticks 581–689; the final-crop interval begins at 1001. Sixteen-tick seams
match and interpolate the regular tunic perimeter into the authored material,
so the edges join the neighboring poses. The anatomical motion track remains
independent. Installing any of the existing optional source matte layers
retains that pipeline's previous behavior and precedence.

At the end of the measured source, the material shares the existing roll's
palm pivot, squash, rotation and travel. The last measured picture and first
cached hold are identical. The sleeve binding moves with the turning body
and leaves through the right edge, while the existing bag and cleared stage
remain. It is not an overlay held in screen coordinates.

## Verification and preservation

The native regression test checks source-observed material windows, the
returning face, actual palm pixels and support flags, the absence of late waist,
subtitle rows, buffer guards, the entire first hold, moving roll footprints
and the final empty stage. The existing body-raster test separately verifies
shoe coverage at the sole. The material test's expected regions were selected
from the source before implementing the corresponding corrections. The baseline failed the
missing-material probes; each fix was then checked in the production painter.
Both the build and standalone rotoscope workflows run this test.

An independent all-tick comparison checks the 1,142 native live pictures
against a separately compiled baseline. All 892 pictures outside the edited
intervals retain every one of their 38,400 bytes. Synthetic optional-layer
fixtures separately cover cloth, leg, combined lower and all three source
layers. The cache builder verifies every baked picture against the live
painter, presented pictures, dialogue recovery and bounded catch-up. The
ordinary cartridge build retains the existing cache and static RAM limits.

The gallery adds four views of the shoulder cuff, exposed waist, cropped hip
and raised sleeve. All previous gallery names remain. Campaign routes, all
three endings, rescue, Spare Chair, Lending Shelf, 28 workshop rooms, 42
rounds, studio records and 192 world layouts are unchanged. Story remains
62 bytes; main saves 1–5, workshop sidecar v2 and studio saves keep their
formats. Exact final build, gallery and cartridge checks are recorded in the
[development handoff](DEVELOPMENT_HANDOFF.md).

## Remaining visual limits

This is source-guided game art. It is not pixel-exact playback of the video.
The fast loose-flap turn around source frame 520 remains less exact than the
slower inverted poses, and the unchanged articulated limb widths retain some
angularity at close range. In the local material-placement check, the yellow
silhouette's approximate intersection-over-union improves from 0.122 to 0.733
at frame 325 and from 0.011 to 0.483 at frame 520. That check uses a local
yellow color component in the photograph; lighting, noise and sleeve
occlusion affect it, so it is supporting evidence rather than a complete
art-quality score.

The source comparison and independent visual review remain necessary next to
the numerical tests. Future refinement should focus on the fast flap and the
transitioning limb contours while retaining the measured supports and crop.
