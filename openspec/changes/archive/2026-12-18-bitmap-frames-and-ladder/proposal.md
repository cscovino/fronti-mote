# Proposal

## Why

The bear is drawn as parametric vector polygons in `display.cpp`, so every art
iteration is a firmware change — rebuild and reflash just to move a line. The
look should also shift from round/kid-style to a cooler cartoon style, which
means several art passes. And the signal ladder is visually loud for its
information: a smaller 3-band ladder reads just as well and frees screen for
art.

## What Changes

- Face rendering moves from vector drawing to pre-rendered 1-bit bitmap
  frames: `art/*.png` are converted by a script into a generated
  `src/frames.h` (XBM byte arrays), and the display blits one frame per
  expression instead of composing polygons.
- New asset pipeline: `scripts/export_frames.sh` (ImageMagick `convert`)
  regenerates `frames.h` from the four PNGs, asserting each is exactly
  200x200, 1-bit after threshold, and that the ladder box region is clear.
- The ladder shrinks from a 40x24 box at (160,4) to 24x16 at (176,8) and
  shows 3 bars instead of 4.
- **BREAKING** Signal bands change from 1-4 to 1-3: the -72 dBm tier is
  dropped, floors are -80/-65/-55 dBm (band 0 = no link, ~4 dB hysteresis,
  15 s sampling unchanged).
- Behavior otherwise unchanged: face change = flashing full refresh,
  ladder-only change = fast partial in the box, ghost and pacing budgets
  identical.

## Capabilities

### New Capabilities

(none — the bitmap pipeline is an implementation detail; its guarantees
become requirements of the existing display capability)

### Modified Capabilities

- `epaper-display`: "Face rendering" becomes bitmap-frame display (art
  contract: 200x200 1-bit, clear ladder box); "Signal ladder" becomes the
  smaller 3-bar box at its new coordinates.
- `wifi-link`: "RSSI signal bands" changes from bands 1-4 at
  -55/-65/-72/-80 dBm to bands 1-3 at -55/-65/-80 dBm.

## Impact

- `src/display.cpp`: `drawFace`/`drawEye`/`drawMouth`/`drawMarkings`/
  `drawEar` and fur/polygon helpers replaced by a frame blit; `drawLadder`
  and `kLadder*` constants resized.
- `include/link_state.h`: `kBandFloorDbm` shrinks to three floors;
  `test/test_link_state` expectations follow.
- New files: `art/` (four PNGs), `scripts/export_frames.sh`, generated
  `src/frames.h`.
- Dev-tool requirement: ImageMagick (`convert`) on the workstation; the
  firmware itself gains no library dependency beyond GxEPD2/Adafruit_GFX's
  existing `drawXBitmap`.
- Out of scope: Tamagotchi-style animation gestures (blink, gaze, zzz) —
  a follow-up change that this pipeline unlocks; the artwork content itself.
