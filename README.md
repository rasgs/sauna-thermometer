# Sauna thermometer

Shows live temperature and humidity on a phone over Bluetooth, using Sensirion's free
MyAmbience app. The phone keeps its normal WiFi or cellular connection.

Hardware: SparkFun ESP32 Thing Plus USB-C, an SHT35 connected with a Qwiic cable, and a
single-cell LiPo battery.

## ⚠️ Keep it below 60 °C

Battery, board and sensor share one box, so the temperature in the app is also roughly the
temperature the battery is in. The battery is rated to **60 °C** in use and 45 °C while
charging. Beyond that a LiPo can swell, vent or catch fire.

- Place the box low down, away from the stove and thrown water. The air is much hotter
  near the ceiling.
- If the app shows more than 60 °C, move the box lower or take it out.
- Never charge it in the sauna or while it's still hot, and stop using a battery that swells.

## Use

1. Install **Sensirion MyAmbience** on the phone
   ([iPhone](https://apps.apple.com/dk/app/sensirion-myambience/id1529131572),
   [Android](https://play.google.com/store/apps/details?id=com.sensirion.myam)) and allow
   it to use Bluetooth.
2. Press **RESET** to switch it on. The small LED lights for a second, then blinks every
   2 seconds while it runs.
3. Open the app. The board shows up by itself, with no pairing. Its device ID is printed
   over USB at startup.
4. Press **RESET** again to switch it off. The LED flashes three times quickly.

| In the app                | Meaning                                                   |
|---------------------------|-----------------------------------------------------------|
| Values change now and then | Working; the board sends a reading every 2 seconds        |
| **−45 °C and 0 %**        | The board works but the sensor doesn't: check its cable   |
| No updates                | Out of range, battery empty, or switched off: press RESET |

If nobody switches it off, it does so by itself 4 hours after it started, to save the battery.

Connecting power counts as a press, for example after the battery has run flat. If the LED
isn't blinking afterwards, press RESET once more.

The battery percentage means nothing when no battery is attached.

## Case

One box, 68 × 72 × 21 mm plus a hanging loop. `case/stl/` holds the `base`, the `lid`, the
`shelf` and the `reset-button`, already turned the right way up for printing.

Print in PETG, ABS or ASA with 0.2 mm layers, 3 walls and no supports. **Don't use PLA**: it
softens at around 55–60 °C. If the lid is too tight or loose, change `BUMP` or `TAB_GAP` in
`case/case.py` and run `uv run case.py`.

The case assumes there are no pin headers soldered to the ESP32 board.

To assemble:

1. Fix the battery in the wide half with thin double-sided foam tape, wires towards the
   USB end. Nothing may press on or poke it.
2. Put the ESP32 board on its two pins with USB-C in the opening, and plug in the battery.
3. Put the Grove sensor on the three pins of the shelf, connector away from the end pin.
   Plug the cable into both boards, then lower the shelf over the battery onto its two
   ledges, with the sensor by the vents. Lay any extra cable loosely at the USB end.
4. Put the button in the lid from the inside, hold it with a bit of tape on the outside,
   and press the lid on. Remove the tape.

Hang it by the loop so the vented end points down, or lay it flat with the vents clear.

To open the lid, twist a flat screwdriver in the slot at the vented end.

## Build and flash

```bash
pio run -t upload -t monitor
```

Flashing, and sometimes opening the monitor, resets the board, which also switches it on or
off. If nothing is printed, press RESET.

The switch-off time and device name are in `src/config.h`.
