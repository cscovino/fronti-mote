# Spec Delta

## MODIFIED Requirements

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
