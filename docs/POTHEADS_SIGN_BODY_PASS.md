# Potheads — sign and body refinement
The existing Studio Mixer ROM (source f9228c7, 3,328,460 bytes) was inspected by decoding its real ROT3 cache; the reference video is not embedded or re-annotated. The original 120 measured pose keys and all joint/contact coordinates are unchanged. Two additional flags preserve whether the arrow tip is actually visible and whether the board is clipped, taken directly from the existing JSON annotations. The sign uses a convex envelope of the measured vertices and an observed tip only; text is attached to the measured face via two fixed-point textured triangles. Thin, folded or clipped poses deliberately omit unreadable text rather than scatter glyph pixels outside the board. Behind-torso layering, observed release and crop timing remain intact; a visible wrist is redrawn over a front-held sign only when it is within the measured board envelope. Tapered connected sleeve/trouser panels follow the measured shoulder/elbow/wrist and hip/knee/ankle positions, with the original fallback for missing/cropped joints; reduce excessive foreground thigh thickening and add a gravity-following tunic seam. Optional owner-private body mattes retain their existing path. The native frame cache is still 30 Hz sampled and lossless; generation now searches multiple sparse span gaps and stronger host-only LZ4 compression to retain the 1.2 MiB budget. Build tests exercise geometry, source packing, all original floor poses, cache equality and emulator cadence. No claim of newly observed reference motion or measured hardware performance until verified.

The second refinement requires a minimum projected face height at both ends of the sign and uses a bounded underpaint bevel at each connected joint. The raster test draws the actual production sign and limb functions at two camera positions across the measured timeline, checking clip bounds, all written palette indices, guard bytes, and coverage at visible joints.

## Contact and surface pass
The verified 9e00f05 cartridge measured 29.366 page flips/s, and its ROT3 clip was 1,163,260 bytes. Inspection of the decoded pictures showed abrupt blank board faces and simplified wrist/shoe caps. A graded printed-face mode retains quieter lettering at valid moderately foreshortened angles; severely folded/cropped areas receive only a narrow material rim, with no false outline along a measured crop edge. Floor palms and soles now use the actual source support coordinates; a bounded wrist-to-palm connection and a compact planted shoe wedge replace large circular caps. All measured coordinates, masks, timing and private matte paths are retained. Dedicated tests check every sampled projected sign and visible floor contact, plus the existing raster and compression gates. No new source measurements are claimed.

## Motion continuity
Verified 2c1bf791: 29.565 page flips/s over the 600-frame opening benchmark; no dropped inputs and at most one tick of film/clock error over the 24-second capture. The next pass uses bounded, signed monotonic cubic interpolation between compatible joint keys, with secant-limited tangents and exact measured endpoints. Changes of joint visibility, support, facing and depth retain the original interpolation; private matte frames use the original pose unchanged. No new reference measurements. The visible-to-unobserved arrow-tip transition now converges on the corresponding measured envelope edge rather than the generator's placeholder coordinate; the four measured sign corners are unchanged. An arithmetic and full-timeline regression checks endpoints, monotonicity, support invariance, matte equality, and tip bounds. The original clip limit, cache equality and emulator gates remain mandatory.

## Projective sign and anatomical silhouette pass (November 27)
The source-only render now applies a single planar inverse mapping to the
sign's print. It no longer has two independently affine halves with a
diagonal change in lettering scale. Extremely skewed/singular faces remain
paper-only. Well-supported unclipped near-parallelogram faces can receive a
one-pixel-per-axis corner correction, preserving centre and observed arrow
tip; private-matte builds bypass that correction. No measured key, crop,
contact, visibility flag or sign-release timing is modified.

Torso cross-sections use the measured shoulder and hip centres, a shared
perpendicular body axis and bounded width, preventing a twisted bow-tie
shirt when estimated hip ordering reverses. The fallback costume hem is
scaled to the measured torso, and tight elbow/knee reversals now taper
both bones to their actual distal widths rather than inflate forearms and
ankles. These are authored contour improvements, not a fresh video trace.
The original reference and private matte assets were not found in the
accessible file library. Re-review the actual opening film before claiming
visual approval. The host cache builder evaluates ten span-gap options,
choosing by padded size then raw packet length; existing ROT3 format,
30-Hz sampling, scene limit and runtime RAM allocation are unchanged.

### Cadence follow-up
Emulator capture of the first projective pass succeeded, but the opening
benchmark fell to 26.579 presented pictures/s from 29.466. The cache
became 13,180 bytes smaller. Replace per-pixel divisions with exact
incremental rounded quotients, and permit bounded eight-sample cache
catch-up for small stalls. No new buffers or frame dropping. These
changes must pass the full host, cartridge and emulator cadence gates
before release; cause of regression and final performance not yet proven.

### Narrow-face wordmark and cloth contour pass

The preceding cadence correction recovered the opening from 26.579 to
28.968 page flips/s in the scripted mGBA window with the 1,139,980-byte
cache unchanged. The full host job failed a GCC maybe-uninitialized
warning in the new sign test; initialize the two output variables and run
both sign/body tests in the dedicated rotoscope workflow as well.
Moderately readable faces now use a compact 36x13 wordmark rather than
downsampling the 64x26 artwork. Clipped or edge-on boards still omit
unverified print, but receive one subtle shade plane inset from a real
measured long edge. Costume corners and hem are bevelled, with matching
inset lighting and a head-scaled collar. No new framebuffer, raw reference
media, or changes to pose keys. Fresh cache and cadence checks pending.

### Connected fabric and measured arrow extension
The previous narrow-face/costume release passed full host, cartridge,
emulator and rotoscope checks. It measured 29.167 opening page flips/s
and a 1,125,440-byte cache. Review of actual captured inversion and
bridge frames still found an oversized dark hip junction and rigid
double-outline seams. The next pass uses a bounded pelvic garment
contour from measured hips/knees, layers limb fabric before edge
strokes, and avoids support-dependent trouser width pops. A restrained
shade plane follows a real observed arrow tip and adjacent board edge,
with no new geometry outside the measured hull. No raw video or private
matte recovered; this remains a source-guided authored refinement.
Fresh tests and actual cartridge measurements are required.

### Bounded board motion, folded fabric and lossless cache (November 28)

Baseline `45e3213a7c934530e0897869e9db6d920ac9fd73` was actually delivered (3,771,488-byte ROM, SHA256 `566b71e8b1c615a6357c36701e986640e12f21163e5bbd274970d5e461d73c17`). All three required workflows passed (46096315224, 46096315255, 46096315249); opening 29.167 page flips/s, cache 1,139,248 bytes, EWRAM 190,768 / 196,608, IWRAM 23,664 / 24,576. The ROM and ZIP were rechecked, and 14 real cached frames were decoded from its cartridge for this pass: coarse oblique lettering, blank genuinely uncertain sign faces, and angular dark folded trouser joints remain visible. Original private footage/mattes have not been recovered; no new trace or visual approval of the candidate is claimed.

The continuation preserves the 120 measured keys, source contacts, existing pelvic contour, tip shading, sign release, crop and private matte paths. Compatible held unclipped sign envelopes receive a bounded one-trace-unit in-between corner adjustment; only same-winding faces with bounded local area and unchanged observed-tip half-plane relationships qualify. Independent arithmetic model: 231 eligible ticks, 196 changed, 30 rejected, 5 unchanged. Large projected faces retain detailed art, medium ones use the heavier compact wordmark, genuinely thin/cropped faces remain material-only. Folded short and reversed limbs replace black parallel rails with a bounded material ribbon and preserve the original joint/contact coordinates; trouser shadows use slate instead of near-black. Host cache builder tries a deeper LZ4 parse only on the selected packet and only keeps it when padded size decreases; every chosen packet still decodes and reproduces its exact native frame. Sign print scanline edge equations now advance by addition, stopping after leaving the convex face; independent cross-product and UV checks exercise the exact span. No new runtime image buffer or decoder format.

Dedicated regression passed for pre-final source `a9677f181a044db608725f47e0fefc4a514e86c4` ([run 46193920739](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46193920739)), including continuity, geometry, folded fabric and all-tick painter tests. Fresh source-specific build, capture and regression are required for the final continuation commit; compare cadence/cache/RAM to the baseline before ROM delivery. Inspect fresh output instead of claiming the candidate has already improved visual quality.
