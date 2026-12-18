# Tasks

## 1. Export pipeline

- [x] 1.1 Create `art/` and `scripts/export_frames.sh`: threshold each
  `art/bear-<face>.png` (1-bit 200x200) to XBM via ImageMagick `convert`,
  extract the byte arrays, and write `src/frames.h` with one frame per
  `Expression` in enum order; verify by generating from placeholders and
  inspecting the header sizes (5000 bytes/frame).
- [x] 1.2 Make the script reject bad inputs: wrong pixel dimensions, and
  any ink inside the new ladder box (x 176-199, y 8-23); verify with a
  deliberately bad test PNG for each case (non-zero exit, no header
  written).
- [x] 1.3 Add the plumbing-check pattern from design.md decision 6: a
  tiny black-diagonal PNG run through the real script and committed as
  the initial placeholder frames; verify the generated header compiles
  (`pio run`).

## 2. Bitmap rendering

- [ ] 2.1 Replace `drawFace`'s vector composition in `src/display.cpp`
  with a `drawXBitmap` blit of `frames[face]`, then delete the now-unused
  eye/mouth/markings/ear/fur/polygon code; verify the diagonal placeholder
  shows on hardware with the correct orientation (no mirroring).
- [ ] 2.2 Keep the refresh semantics identical around the new blit (full
  refresh on face change, ladder partial path, gate, ghost count); verify
  by cycling all four faces over the encoder/console/MQTT on hardware and
  seeing one flashing full refresh per settled change.

## 3. Three-bar ladder and bands

- [ ] 3.1 Shrink `kLadder*` to 24x16 at (176,8) and redraw `drawLadder`
  with 3 bars of rising height (band 0 = empty box), keeping x/w
  8-aligned; verify on hardware that a band-only change still updates
  just the box with no screen flash.
- [x] 3.2 Collapse bands 1-4 to 1-3: drop the -72 dBm floor from
  `kBandFloorDbm` in `include/link_state.h` and update
  `test/test_link_state` expectations to the new table; verify
  `pio test -e native` passes.
- [x] 3.3 Update stale band-range comments (`displayShow`, `PanelRequest`
  docs) to 0-3; verify `pio run` builds and `grep` finds no remaining
  "band 4" wording in `src/` and `include/`.

## 4. Integration check

- [ ] 4.1 On hardware: watch a face change and a ladder change land
  within the 2 s gate, band 3 fills all bars, band 0 empties the box, and
  after many ladder-only updates the periodic full refresh clears
  ghosting as before.

## Workflow follow-up

- Draw the four real cool-cartoon frames in `art/`, re-run
  `scripts/export_frames.sh`, and flash — the artwork swap itself needs
  no code change.
- Archive the change (`openspec-archive-change`) after hardware
  verification so the epaper-display and wifi-link deltas merge into the
  permanent specs.
