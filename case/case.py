# /// script
# requires-python = ">=3.11,<3.13"
# dependencies = ["build123d==0.15.0"]
# ///
"""Sauna thermometer enclosure. Run `uv run case.py` to regenerate the STL files.

Millimetres. The origin is the inside floor, in the corner by the battery and USB-C. Board dimensions come from
SparkFun's and Seeed's published Eagle files, the battery's from the shop page.
"""
from pathlib import Path

from build123d import (Align, Axis, Box, Cylinder, Pos, export_stl, fillet)

WALL = 2.0
FLOOR = 2.0
LID = 2.0
PCB = 1.6
LOW = (Align.MIN, Align.MIN, Align.MIN)
UP = (Align.CENTER, Align.CENTER, Align.MIN)

# Snap tabs: hang from the lid, with a bump that clicks into a groove in the wall.
TAB_GAP = 0.2
TAB_THICK = 1.2
TAB_LONG = 5.0
BUMP = 0.55


def box(x0, x1, y0, y1, z0, z1):
    return Pos(x0, y0, z0) * Box(x1 - x0, y1 - y0, z1 - z0, align=LOW)


def rod(x, y, z0, z1, d):
    return Pos(x, y, z0) * Cylinder(d / 2, z1 - z0, align=UP)


def tube(x, y, z0, z1, d, bore):
    return rod(x, y, z0, z1, d) - rod(x, y, z0, z1, bore)


def ridge(axis, wall, a, b, z, depth):
    """Triangular ridge along a wall, for both the bump and (enlarged) its groove."""
    r = Box(b - a, depth * 2**0.5, depth * 2**0.5).rotate(Axis.X, 45)
    if axis == "y":
        r = r.rotate(Axis.Z, 90)
        return Pos(wall, (a + b) / 2, z) * r
    return Pos((a + b) / 2, wall, z) * r


def shell(x0, x1, y0, y1, h):
    outer = box(x0 - WALL, x1 + WALL, y0 - WALL, y1 + WALL, -FLOOR, h)
    outer = fillet(outer.edges().filter_by(Axis.Z), 3)
    return outer - box(x0, x1, y0, y1, 0, h)


def lid_plate(x0, x1, y0, y1, h):
    plate = box(x0 - WALL, x1 + WALL, y0 - WALL, y1 + WALL, h, h + LID)
    return fillet(plate.edges().filter_by(Axis.Z), 3)


def snap(base, lid, axis, wall, inward, a, b, h):
    """Adds one snap tab on the wall at `wall`; `inward` is +1 or -1."""
    face = wall + inward * TAB_GAP
    back = face + inward * TAB_THICK
    lo, hi = sorted((face, back))
    z = h - TAB_LONG + 1.3
    tab = box(lo, hi, a, b, h - TAB_LONG, h) if axis == "y" else box(a, b, lo, hi, h - TAB_LONG, h)
    bump = ridge(axis, face, a + 1.5, b - 1.5, z, BUMP)
    groove = ridge(axis, wall, a + 1, b - 1, z, BUMP + 0.1)
    return base - groove, lid + tab + bump


# Inside of the box.
WIDTH, LENGTH, HEIGHT = 64.2, 68.0, 17.2

# The battery (63 x 36 x 4.7) lies in the left half, the ESP32 board on the right. The
# board's posts are tall enough to hold its cable plugs clear of the battery.
BOARD_X, BOARD_Y, BOARD_Z = 40.6, 1.3, 3.6  # corner next to USB-C
BOARD_HOLES = [(2.54, 2.54), (20.32, 2.54)]
RESET = (BOARD_X + 16.51, BOARD_Y + 25.146)
SWITCH_TOP = BOARD_Z + PCB + 2.0

# A loose shelf over the battery carries the Grove sensor board. It rests on a ledge
# along the left wall and on the rib between the battery and the ESP32 board.
SHELF_Y = (26.0, 67.7)
SHELF_Z = (5.6, 7.2)

# Centre of the Grove board. Its connector faces the USB end; the sensor is 10.9 mm
# from the centre towards the far end.
GROVE_X, GROVE_Y, GROVE_Z = 13.5, 45.2, SHELF_Z[1] + 1
GROVE_EARS = [(GROVE_X + 10, GROVE_Y - 10), (GROVE_X - 10, GROVE_Y - 10), (GROVE_X, GROVE_Y + 20)]
VENTS_Y = [GROVE_Y + d for d in (2, 6, 10, 14)]


def enclosure():
    base = shell(0, WIDTH, 0, LENGTH, HEIGHT)
    lid = lid_plate(0, WIDTH, 0, LENGTH, HEIGHT)
    top = BOARD_Z + PCB

    # ESP32 board: pins through the two holes, ledges under the far corners, and
    # matching pillars on the lid that hold it down.
    for hx, hy in BOARD_HOLES:
        x, y = BOARD_X + hx, BOARD_Y + hy
        base += rod(x, y, 0, BOARD_Z, 5) + rod(x, y, 0, top + 1, 2.8)
        lid += tube(x, y, top + 0.15, HEIGHT, 5, 3.5)
    y0, y1 = BOARD_Y + 54.5, BOARD_Y + 57.5
    base += box(BOARD_X - 0.4, BOARD_X + 1.8, y0, y1, 0, BOARD_Z)
    base += box(BOARD_X + 21.06, WIDTH, y0, y1, 0, BOARD_Z)
    lid += box(BOARD_X - 0.4, BOARD_X + 1.8, y0, y1, top + 0.15, HEIGHT)
    lid += box(BOARD_X + 21.06, WIDTH - 0.2, y0, y1, top + 0.15, HEIGHT)

    # Battery bay: a rib towards the board, low where the cable plugs pass over it.
    # Both shelf supports have a raised end that stops the shelf sliding.
    base += box(38.7, 40.0, 10, SHELF_Y[0], 0, 4)
    for x0, x1 in ((0, 1.5), (38.7, 40.0)):
        base += box(x0, x1, SHELF_Y[0] - 1.8, LENGTH, 0, SHELF_Z[0])
        base += box(x0, x1, SHELF_Y[0] - 1.8, SHELF_Y[0] - 0.2, 0, SHELF_Z[1])

    # USB-C, sized for the plug's plastic body.
    usb_x, usb_z = BOARD_X + 11.43, top + 1.6
    base -= box(usb_x - 6.5, usb_x + 6.5, -WALL, 0, usb_z - 3.75, usb_z + 3.75)

    # RESET button in a guide sleeve, and a thin window over the charge and
    # heartbeat LEDs.
    lid += rod(*RESET, SWITCH_TOP + 4, HEIGHT, 8)
    lid -= rod(*RESET, SWITCH_TOP + 4, HEIGHT + LID, 5.6)
    led_x, led_y = BOARD_X + 12.3, BOARD_Y + 30.3
    lid -= box(led_x - 1.7, led_x + 1.7, led_y - 2, led_y + 2, HEIGHT, HEIGHT + LID - 0.6)

    # Pillars that hold the Grove board, and with it the shelf, down.
    for x, y in GROVE_EARS:
        lid += tube(x, y, GROVE_Z + PCB + 0.15, HEIGHT, 4.4, 2.5)

    # Vents around the sensor, through lid, side and end.
    for y in VENTS_Y:
        lid -= box(GROVE_X - 9, GROVE_X + 9, y - 1, y + 1, HEIGHT, HEIGHT + LID)
        base -= box(-WALL, 0, y - 1, y + 1, 8, 14)
    for x in (GROVE_X + d for d in (-8, -4, 0, 4, 8)):
        base -= box(x - 1, x + 1, LENGTH, LENGTH + WALL, 8, 14)

    # Hanging loop at the USB end: the sensor hangs lowest, so heat from the
    # electronics rises away from it.
    loop = box(9, 23, -WALL - 11, -WALL + 1, -FLOOR, 0.5)
    loop = fillet(loop.edges().filter_by(Axis.Z).sort_by(Axis.Y)[:2], 5)
    base += loop - rod(16, -WALL - 5.5, -FLOOR, 1, 5)

    for a, b in ((6, 18), (20, 32)):
        base, lid = snap(base, lid, "y", 0, 1, a, b, HEIGHT)
    for a, b in ((10, 24), (36, 50)):
        base, lid = snap(base, lid, "y", WIDTH, -1, a, b, HEIGHT)
    base, lid = snap(base, lid, "x", LENGTH, -1, 25, 37, HEIGHT)
    base -= box(44, 56, LENGTH + 1, LENGTH + WALL, HEIGHT - 1.2, HEIGHT)  # pry slot
    return base, lid


def shelf():
    part = box(0.2, 39.8, *SHELF_Y, *SHELF_Z)
    for x, y in GROVE_EARS:
        part += rod(x, y, SHELF_Z[0], GROVE_Z, 4.4) + rod(x, y, SHELF_Z[0], GROVE_Z + PCB + 0.8, 1.8)
    # Screens the sensor from warm air rising off the ESP32.
    return part + box(27.6, 29, SHELF_Y[0], SHELF_Y[1] - 1.7, SHELF_Z[0], HEIGHT - 0.4)


def reset_button():
    """Drops into the lid from inside; its flange keeps it from falling out."""
    z = SWITCH_TOP
    end = HEIGHT + LID + 1.5
    return rod(*RESET, z, end, 5.0) - tube(*RESET, z, z + 1.5, 6, 3.4) + rod(*RESET, z + 1.5, z + 2.7, 7)


def parts():
    base, lid = enclosure()
    return {"base": base, "lid": lid, "shelf": shelf(), "reset-button": reset_button()}


def print_ready(name, part):
    """Lids and the button print upside down, and everything sits on z = 0."""
    if name.endswith(("lid", "button")):
        part = part.rotate(Axis.X, 180)
    bb = part.bounding_box()
    return Pos(-bb.center().X, -bb.center().Y, -bb.min.Z) * part


if __name__ == "__main__":
    out = Path(__file__).parent / "stl"
    out.mkdir(exist_ok=True)
    for name, part in parts().items():
        size = part.bounding_box().size
        export_stl(print_ready(name, part), str(out / f"{name}.stl"), tolerance=0.02)
        print(f"{name}: {size.X:.1f} x {size.Y:.1f} x {size.Z:.1f} mm, "
              f"{len(part.solids())} solid, valid {part.is_valid}")
