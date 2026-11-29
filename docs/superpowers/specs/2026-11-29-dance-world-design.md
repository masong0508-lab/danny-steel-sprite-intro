# Danny: floor-posing and town-raster refinement

## Intent and authorization

Continue the owner's requested visual and performance improvements from main
`5d49db9af6919472cdb37fd4aaf28e5c7d9ac0c2`. The owner has already authorized
implementation and normal publication directly to main. Local worktrees keep
the two independent changes isolated; approval prompts and new remote PRs are
not needed for this continuation.

## Source-grounded floor materials

The recovered 548-frame dance video matches SHA-256
`9181173802c83b52e945ea2f7043eb3367ecbf78401c0f76bdf9911fca8971b8`.
At inversion the current yellow garment points upward instead of falling
around the shoulders. The photographed waist becomes visible briefly. During
the final turn a substantial visible trouser segment at the right crop is
missing, exposing scenery inside the photographed silhouette.

Add compact, authored material contours for these observed intervals. The
original 120 joint keys, timing, visibility, palm/sole contacts, sign geometry
and camera projection remain unchanged. Preserve standing poses and the
middle floor routine outside the selected intervals. Existing private matte
layers keep precedence. The final contour follows the existing authored roll
and reaches the same empty stage; no clipped limb is reconstructed.

Approaches considered: changing generic limb widths cannot describe loose
cloth or the cropped hip; embedding private raster mattes would breach the
source boundary and consume much more ROM. Small keyed vector material shapes
are the selected implementation choice. They are native game art informed by
the source, not a pixel-exact photographic trace. Raw masks, coordinate-analysis
records and original footage remain outside the public repository.

## Isometric raster cost

Actual devkitARM 16.1.0 / mGBA 0.10.2 profiling attributes 30.8% of the sampled
town draw cost to ground/roof diamonds, including 14.6% in the side-clipping
helper. Specialize the common stationary horizontal crop origins -24, -8,
216 and 232 for aligned buffers and fully visible diamond rows. Compile-time
source spans remove repeated clipping and variable-length loops. Retain the
current byte-safe fallback for every other alignment or clipping case.

Approaches considered: facade center rows are only 9% of actual cycles;
cached town pictures would require extra memory and invalidation logic. Exact
fixed-span edge copies target the larger measured cost without changing a
pixel or scene behavior. Retain the optimization only after a worthwhile
measured cycle reduction (target at least 3%) or presentation-interval gain.

## Invariants and release

- Story stays 62 bytes; all save versions, studio and workshop records remain compatible.
- Preserve all campaign routes, three endings, Mara rescue, Spare Chair, Lending Shelf, 28 workshop rooms, 42 rounds and 192 worlds.
- Preserve all seven opening captions, both source-paced inserts and the final roll.
- Keep the 64-color palette, one existing framebuffer, and no heap or added static work RAM.
- Static IWRAM limit 24,576 bytes; static EWRAM limit 196,608 bytes.
- Cache limits: dance 1,258,291; camera 1,048,576; sun 786,432; traffic 409,600 bytes.
- Compare optimized town pixels with an independently linked frozen baseline, including all layouts and clipped/unaligned fixtures.
- Validate source-only host and ARM builds, cache/live equality, native art, ordinary controller input, actual-ROM cadence and full campaign regressions.
- Require fresh independent review and exact-source main build/capture/rotoscope success before delivering new ROM/ZIP files.
- Publish with expected-head protection, preserve history, verify package/source/capture identities, and update the persistent handoff.
