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

Ready-made STL files are in [stl/](stl/). The body is a rounded rectangle,
416 × 110 × 54 mm, made to stand on a table with the kickstand. Print in PETG or
PLA, 0.2 mm layers, front shell face down. Hardware: M2.5 heat-set inserts
(Ø3.6 holes) and M2.5 screws.

Layout: screen in the middle; rectangular grip PCBs (75 × 100 mm) on both sides;
Raspberry Pi 5 on a Geekworm X1200 UPS (2 × 18650) behind the free left part of
the glass, turned 90°, linked to the display by the DSI ribbon; core board behind
the right part of the glass.

Stack (z from the back): back wall 2.4 → X1200 cells → X1200 PCB at ~22 → Pi PCB
at ~26.4 (ports to ~44) → glass back at 45.6 → 2 mm bezel. Core board at 5,
KY-023 PCBs at 30, grip PCBs at 40.

## How to view

- OpenSCAD (installed): open `spechthub-case.scad`, press F5 and rotate with the
  mouse. Change `part` at the top to `assembly`, `layout`, `front`, `back`,
  `caps` or `stand`.
- STL files in [stl/](stl/) open in Windows 3D Viewer, any slicer, or on the
  GitHub file page (interactive 3D preview).

## Fit checks

Every run prints `FIT ...` clearances (Pi ports vs glass, 18650 cells vs back
wall, DevKitC vs grip PCB, core JST plugs vs stick modules, switch tops vs front
wall, stick height) and stops with an error if two parts would collide. Button
caps are sized from the stack: 9.9 mm long, 2.5 mm above the front face.

## VERIFY before printing

- X1200 height with cells, its standoffs and the side of its USB-C input
  (parameters `ups_pcb_z`, `pi_pcb_z` and the USB-C cut-out in `back_openings`).
- Thumbstick: KY-023 module (34 × 26 mm, 4 × M3 holes 27 × 20 mm). Sellers disagree
  on the hole size; measure the module. It sits on back-shell bosses and the stick
  passes through the grip PCB cut-outs (28 × 25 mm left, 28 × 22 mm right). Wire it
  to J3 with jumpers: +5V pin → 3V3, GND, VRx, VRy, SW.
- Kickstand: right triangle, 86 × 86 mm legs, hinged in the middle of the back with
  a 2 mm steel pin (90 mm). Open, the case leans back about 25°.
- Speaker diameter (28–40 mm) and its mount behind the grille.

## Renders

![Front](renders/front.png)

Board placement seen from the front (`part = "layout"`): green = grip PCBs,
blue = core board, orange = Raspberry Pi 5 + X1200, black = screen glass.

![Layout](renders/layout.png)

Back with the kickstand open:

![Back](renders/back.png)
