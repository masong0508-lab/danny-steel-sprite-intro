# Interactive Old Quarter interiors

This adds another 1,048,320 bytes of visible, ROM-backed artwork (28
240×140 rooms and 14 240×32 workbench strips). The background and solid
furniture use the exact same authored collision layout; no additional
image RAM or framebuffer is allocated.

- **Entry:** from the first evening, choose a site at the Potheads job board (B) or in START → SELECT,
  follow the outdoor route, then press B when the street HUD shows B WORKSHOP.
  At every eligible door, START → SELECT → R also enters the building shown
  in the journal. R on the street opens notes or the existing revisit. A
  opens the illustrated branch encounter.
- **Inside:** D-pad walks; A on the door enters the second room, A next
  to a numbered workstation opens its activity. While walking, R opens
  instructions and START exits and pauses. At a workbench, B first returns
  to the room; from the room, B exits.
- **Games:** every building contains three sequential tasks, with one
  dial setting, one moving-needle stop, and one three-direction pattern.
  Wrong attempts are retryable, with no penalty or accidental reward.
- **Writing and consequences:** each task has location-specific
  instructions, a result, and a callback to the chosen illustrated
  side story. Work rewards are bounded and one-time. Mara reacts to
  helping the community and the BORE clerk to the annex work.
- **Saves:** an independent, CRC-checked per-slot record at 0x1A0
  preserves completed buildings; it does not alter the original save
  record or first expansion's record. Completing a workshop saves immediately;
  reloading that checkpoint resumes on the outdoor entry tile. Entering a
  building alone does not create a checkpoint, so a reset before the next
  autosave can return to the preceding saved position. A due clinic appointment
  interrupts optional activity.

| Building | Station order |
| --- | --- |
| Laundry | Sort, wash, fold |
| Photography | Frame, focus, print |
| Rooftop studio | Measure, sketch, shade |
| Repair shop | Check, tune, test |
| Post office | Address, stamp, file |
| Neighbor's house | Find, write, shelve |
| Market | Sort, weigh, pack |
| Archive annex | Label, splice, sleeve |
| Clinic garden | Seed, water, plan |
| Potheads staff room | Clean, fold, sign out |
| Park pavilion | Repair, paint, share |
| Phone office | List, dial, message |
| Canal boathouse | Sort, clean, sketch |
| Bus shelter | Check, mark, post |

## Verification

A host input test verifies all 14 relocated doors and returns in each of
the 192 layouts, including the active tracked destination, street revisits,
urgent-quest restrictions and risk controls.

The original workshop regression drives all 14 entries and 28 rooms with
button presses, completes all 42 rounds, validates all 42 artwork
hashes, tests wrong attempts, cancellation, replay rewards, plot
interruptions and save integrity. It preserves the sub-64-byte Story
budget and runs before the existing host and GBA gates.

The [actual-cartridge workshop probe](screenshots/campaign_workshops.txt)
starts a fresh ordinary ROM, earns the entrance prerequisites, walks to a
relocated laundry, completes all three rounds, checks the actual slot-tagged
SRAM record and CRC, reloads the same slot through Load Game, and completes
the rounds again without receiving another reward. Its
[workroom](screenshots/cartridge-workshop-room.png),
[saved result](screenshots/cartridge-workshop-result.png) and
[return to the street](screenshots/cartridge-workshop-resumed-slot.png)
are native emulator scanouts. This exercises a menu reload within the emulator;
physical cartridge power-cycle testing remains separate.
