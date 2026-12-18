# epaper-display Specification

## Purpose

How and when the 1.54-inch black/white e-paper panel refreshes for a new
face or a moved signal ladder.

## Requirements

### Requirement: Face rendering
The pal SHALL display the current expression as its stored 1-bit artwork
frame on the 200x200 black-and-white e-paper panel; each of the four
expressions has exactly one frame, containing only black and white pixels
and leaving the ladder box region clear. Faces SHALL not be composed from
vector drawing at runtime.

#### Scenario: Happy face
- **WHEN** the Happy face is displayed
- **THEN** the panel shows Happy's stored frame with arc eyes and an open
  smile

#### Scenario: Other faces have no red
- **WHEN** any face is displayed
- **THEN** the picture contains only black and white pixels

#### Scenario: Ladder region clear in art
- **WHEN** any face frame is shown
- **THEN** no artwork pixel lies inside the ladder box

### Requirement: Signal ladder
The panel SHALL reserve a ladder box in its free top-right corner
(x 176-199, y 8-23) showing the current signal band 1-3 as three bars of
rising height, band 0 as an empty box; the ladder belongs to every face
picture and every ladder-only update, and the box is the region every
artwork frame leaves clear.

#### Scenario: Strong signal
- **WHEN** a refresh happens with band 3
- **THEN** all three bars are filled

#### Scenario: No link
- **WHEN** a refresh happens with band 0
- **THEN** the box is empty

### Requirement: Fast ladder updates
A change of the ladder alone SHALL use the panel's fast partial
waveform, confined to the ladder box, with no screen-wide flash; a face
change SHALL keep using the flashing full refresh that draws face and
ladder together.

#### Scenario: Band moves quietly
- **GIVEN** a face is displayed
- **WHEN** only the signal band changes
- **THEN** only the ladder box visibly changes, in about half a second

#### Scenario: Face change draws everything
- **WHEN** the face changes
- **THEN** one full refresh shows the new face with the current ladder

### Requirement: Periodic full clears
No more than 500 consecutive ladder-only partial updates SHALL happen
without a full refresh clearing ghosting; a face refresh resets the
count. (Verified on the unit: 400 consecutive partials left the test
card clean.)

#### Scenario: Ghost budget spent
- **GIVEN** 500 ladder updates since the last full refresh
- **WHEN** the next ladder update is due
- **THEN** it is a full refresh

### Requirement: Refresh pacing
The panel SHALL not refresh: closer than 2 s after the previous refresh,
or when neither the face nor the ladder band differs from what is
displayed. A face change lands about 400 ms after the last encoder
detent, so a continuous spin costs one refresh; a band change lands
within its sample period, a link loss at once, both behind the same gap.

#### Scenario: Unchanged face skipped
- **GIVEN** the panel shows Calm with the current band
- **WHEN** the face is set to Calm again
- **THEN** no refresh happens

#### Scenario: Spin costs one update
- **GIVEN** the last refresh is more than 2 s ago
- **WHEN** the knob is turned five detents in one second
- **THEN** exactly one refresh shows the final face

#### Scenario: Within the gap
- **GIVEN** a refresh completed less than 2 s ago
- **WHEN** the face or the band changes
- **THEN** the refresh is delayed until the 2 s gap has passed

#### Scenario: Nothing to show
- **GIVEN** the panel shows the current face and band
- **WHEN** an RSSI sample confirms the same band
- **THEN** no refresh happens

### Requirement: Refresh never blocks input
A panel refresh SHALL run outside the main loop so the encoder and buzzer keep responding while the screen flashes.

#### Scenario: Turning during a refresh
- **GIVEN** a refresh is in progress
- **WHEN** the knob is turned
- **THEN** notes play immediately for each detent
