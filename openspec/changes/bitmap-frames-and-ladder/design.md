# Design

## Context

See proposal.md - Why. Current state: `display.cpp` composes each face at
runtime from polygons (`fillPolygon`, `furRing`, `fillFur` dither, per-
expression `drawEye`/`drawMouth` switches) and draws the 4-bar ladder in a
40x24 box at (160,4). Bands 1-4 come from `link_state.h::nextBand` over
floors `{-80,-72,-65,-55}` dBm. Refresh machinery (full-vs-partial choice,
2 s gate, 500-partial ghost budget, depth-1 request queue) lives in
`displayTask` and stays untouched.

## Goals / Non-Goals

**Goals:**
- Art iteration = edit a PNG + run one script + reflash; no C++ edits.
- The bitmap path is provably correct (bit order, geometry) before any
  real art is drawn, so the first art swap cannot fail on plumbing.
- The ladder keeps its exact update semantics (partial window, ghost
  count, pacing) with new geometry and 3 bars.

**Non-Goals:**
- Animation frames and gesture scheduling (follow-up change; this design
  only keeps them cheap to add — frames are data, so new poses are new
  files).
- Art style itself, and whether dithered fur survives — both are purely
  `art/*.png` decisions with zero code impact.

## Decisions

**1. XBM as the interchange format, `drawXBitmap()` as the blitter.**
XBM is a C header with LSB-first bit packing, which is exactly what
`Adafruit_GFX::drawXBitmap` expects — no conversion layer. Alternatives:
`drawBitmap` (MSB-first packing, easy to mirror accidentally — rejected),
raw PNG decode on device (needs a decoder library and RAM — rejected).

**2. Generate `src/frames.h` with a script, and commit it.**
`scripts/export_frames.sh` runs `convert art/bear-<face>.png -threshold
50% -monochrome XBM:-` per face, extracts the byte arrays, and writes one
header with `frames[kExpressionCount][...]` plus a 200x200 size and
ladder-box-clear assert per input. Committing the generated header keeps
`pio run` free of toolchain dependencies (ImageMagick stays a workstation
tool); a pre-build hook would force every build — and every CI box — to
have it. Regeneration is a deliberate, visible step: `bash
scripts/export_frames.sh`.

**3. Frame index = the `Expression` enum order** (sleepy, calm, happy,
surprised), with filenames `art/bear-<name>.png` matching the lowercase
face names the specs already fix. No new name mapping to drift.

**4. Ladder stays code-drawn, at 24x16, (176,8), 3 bars.**
Baked ladder art would multiply frames by band count. The new box keeps
x and w multiples of 8 (`displayWindow` requirement at rotation 0) and
its top-right corner free, like the old one. Exact bar pixels are set at
implementation; four bars become three of rising height, band 0 empty.

**5. Bands collapse 4 -> 3 by dropping the -72 dBm tier**, leaving
`{-80,-65,-55}`. Rejected: keeping 4 bands and clamping display to 3
bars (two bands indistinguishable — lying ladder). Hysteresis (4 dB),
sampling period and `nextBand`'s shape are unchanged; it already loops
over the table. Touches `kBandFloorDbm`, `test_link_state` expectations,
and wording in `displayShow`/`PanelRequest` doc comments only — the
uint8_t band type flows through unchanged.

**6. Plumbing check before art: a generated test pattern.**
The first "art" is a trivial PNG (e.g. a black diagonal from top-left)
converted through the pipeline and displayed; if the on-panel diagonal
runs the expected direction, bit order and y-orientation are proven
without depending on the real bear.

**7. The artwork frames must leave the new ladder box clear; the script
asserts it** rather than clipping silently, so an art slip fails at
export time, not on glass.

## Risks / Trade-offs

- [Full-frame blit (5 KB) is slower to draw than vector code] →
  irrelevant: refresh takes ~0.4-4 s; the buffer write is milliseconds.
- [Threshold at 50% may crush soft-edged art] → the artist controls the
  1-bit result by drawing in hard pixels or pre-dithering; the script's
  `-monochrome` step keeps any manual dither deterministic.
- [`frames.h` drifts from `art/*.png` if someone forgets to re-run the
  script] → cheap, visible regeneration step; the flash-time picture is
  whatever was generated, so stale header = "my edit didn't land", fixed
  by running the script.
- [180 DPI e-ink rendering of new cartoon art unknown at 200x200] → the
  point of the pipeline: judge on glass, iterate on PNG only.
- [Merging two signal tiers loses resolution of mid-range RSSI] →
  accepted: three visibly-spaced bars read better than four cramped ones
  in a 24x16 box.

## Migration Plan

Single direction, revertible as one topic: land script + frames.h +
display.cpp blit + ladder/band shrink; `git revert` restores vector
faces. No stored data, no external contract changes except the spec
wordings in the deltas.

## Open Questions

- Whether the first real frames keep dithered fur or go hard-edged
  cartoon — an `art/` decision, answered by drawing, not code.
- The idle-gesture set (blink cadence, zzz corner) — deferred to the
  animation change on purpose.
