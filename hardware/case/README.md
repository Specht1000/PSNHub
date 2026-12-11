# Case (v1)

Original two-shell design in OpenSCAD: [spechthub-case.scad](spechthub-case.scad).
The screen sits in the middle with a grip on each side. Dimensions come from the
Waveshare 8.8inch DSI LCD drawing (2024-10-25) and the KiCad boards in `hardware/`.

| Part | Command |
|------|---------|
| Front shell | `openscad -D 'part="front"' -o front.stl spechthub-case.scad` |
| Back shell | `openscad -D 'part="back"' -o back.stl spechthub-case.scad` |
| Button caps | `openscad -D 'part="caps"' -o caps.stl spechthub-case.scad` |
| Fit check | open the file; `part = "assembly"` shows shells and board outlines |

Overall size is about 414 × 111 × 42 mm. Print in PETG or PLA, 0.2 mm layers,
front shell face down. Hardware: M2.5 heat-set inserts (Ø3.6 holes) and M2.5 screws.

Stack (z from the back): back wall 2.4 → core board at 5 → Pi 5 on 8 mm standoffs
behind the screen driver board → glass in a pocket under a 2 mm bezel.

## VERIFY before printing

- Thumbstick module and its mounting holes (front-shell bosses at ±13 mm).
- The grip PCBs need a stick cut-out around the stick centres (KiCad 150,172 left /
  125,172 right, about 32 × 28 mm); not yet in the PCB files.
- Charging/USB-C position depends on the UPS board (not chosen yet).
- Speaker diameter and its mount behind the grille.

## Renders

![Front](renders/front.png)

Board placement seen from the front (`part = "layout"`): green = grip PCBs,
blue = core board, orange = Raspberry Pi 5, black = screen glass.

![Layout](renders/layout.png)
