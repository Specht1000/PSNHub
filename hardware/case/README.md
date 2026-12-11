# Case (v1)

Original two-shell design in OpenSCAD: [spechthub-case.scad](spechthub-case.scad).
The screen sits in the middle with a grip on each side. Dimensions come from the
Waveshare 8.8inch DSI LCD drawing (2024-10-25) and the KiCad boards in `hardware/`.

| Part | Command |
|------|---------|
| Front shell | `openscad -D 'part="front"' -o front.stl spechthub-case.scad` |
| Back shell | `openscad -D 'part="back"' -o back.stl spechthub-case.scad` |
| Button caps | `openscad -D 'part="caps"' -o caps.stl spechthub-case.scad` |
| Kickstand | `openscad -D 'part="stand"' -o stand.stl spechthub-case.scad` |
| Fit check | open the file; `part = "assembly"` shows shells and board outlines |

Ready-made STL files are in [stl/](stl/). Overall size is about 414 × 116 × 42 mm;
the screen is centred and the grips are symmetric above and below it. Print in PETG or PLA, 0.2 mm layers,
front shell face down. Hardware: M2.5 heat-set inserts (Ø3.6 holes) and M2.5 screws.

Stack (z from the back): back wall 2.4 → core board at 5 → Pi 5 on 8 mm standoffs
behind the screen driver board → glass in a pocket under a 2 mm bezel.

## VERIFY before printing

- Thumbstick: KY-023 module (34 × 26 mm, 4 × M3 holes 27 × 20 mm). Sellers disagree
  on the hole size; measure the module. It sits on back-shell bosses (module PCB at
  z = 18) and the stick passes through the grip PCB cut-outs (28 × 25 mm left,
  28 × 22 mm right). Wire it to J3 with jumpers: +5V pin → 3V3, GND, VRx, VRy, SW.
  The left module uses 3 screws (the fourth hole is over the core board).
- Kickstand: right triangle, 72 × 72 mm legs, hinged on the back with a 2 mm steel
  pin (75 mm). Open, the handheld leans back about 25° on the grip bottoms.
- Charging/USB-C position depends on the UPS board (not chosen yet).
- Speaker diameter and its mount behind the grille.

## Renders

![Front](renders/front.png)

Board placement seen from the front (`part = "layout"`): green = grip PCBs,
blue = core board, orange = Raspberry Pi 5, black = screen glass.

![Layout](renders/layout.png)

Back with the kickstand open:

![Back](renders/back.png)
