// SpechtHub handheld case, v2 (original design): rectangular body, screen in
// the middle, rectangular grips, Pi 5 + Geekworm X1200 UPS behind the left part
// of the screen, core board behind the right part.
//
// Two printed shells split behind the screen glass:
//   part = "front" : bezel, screen window, button/stick openings
//   part = "back"  : tray with standoffs for every board, vents, speaker grille
//   part = "caps"  : printed button caps (one plate)
//   part = "stand" : right-triangle kickstand (hinged on the back)
//   part = "assembly" : both shells with board outlines, for checking
//
// Coordinates: millimetres, origin at the screen centre, +X right,
// +Y up, +Z towards the user. z = 0 is the outside of the back shell.
//
// Screen data: Waveshare 8.8inch DSI LCD drawing 2024-10-25
// (glass 240.50 x 68.00, VA 219.88 x 55.72, driver board 109 x 64).
// The Pi is not on the display's standoffs: it sits on the X1200 UPS and
// connects to the display with the DSI ribbon. Grip and core-board positions come from
// the KiCad files in hardware/*/ (KiCad page coordinates, Y down).

part = "assembly";
open_stand = 90;   // assembly view: 0 = folded, 90 = open
$fn = 48;

// ---------------------------------------------------------------- general
wall      = 2.4;     // shell wall
depth     = 54;      // total thickness: X1200 with 18650 cells + Pi 5 + glass
split_z   = 30;      // front/back shell split height
r_edge    = 8;       // plan-view corner radius
case_w    = 416;     // outside, rectangular body
case_h    = 110;
tol       = 0.3;     // print clearance

// ---------------------------------------------------------------- screen
glass_w = 240.5;  glass_h = 68.0;  glass_t = 6.45;
va_w    = 219.88; va_h    = 55.72;
lip     = 2.0;                        // bezel thickness over the glass
glass_top = depth - lip;              // front face of the glass
glass_x0  = -glass_w / 2;             // glass left edge
glass_y0  =  glass_h / 2;             // glass top edge (Y up)

// Driver-board holes, measured from the glass top-left corner (drawing).
drv_holes = [[72.45, 5.5], [173.45, 5.5], [72.45, 62.5], [173.45, 62.5]];
drv_back  = glass_top - 8.5;          // back of the driver PCB

// ---------------------------------------------------------------- Pi 5 + UPS
// Geekworm X1200 (2 x 18650, 5.1 V 5 A, 85 x 56 mm, same holes as the Pi);
// the Pi sits on top of it on pogo pins. Rotated 90 degrees, behind the free
// left part of the glass. Heights are estimates: VERIFY with the parts.
pi_c       = [-80, 0];                // centre of the Pi / X1200 footprint
ups_pcb_z  = 22;                      // X1200 PCB bottom (cells hang below it)
pi_pcb_z   = 26.4;                    // Pi PCB bottom; ports reach ~ +17.6
pi_holes   = [[-24.5, -29], [24.5, -29], [-24.5, 29], [24.5, 29]];  // 49 x 58

function glass_pt(p) = [glass_x0 + p[0], glass_y0 - p[1]];

// ---------------------------------------------------------------- grips
grip_gap = 8;                         // screen edge to grip PCB inner edge
lg_off = [-(glass_w / 2 + grip_gap) - 175, 150];  // left grip KiCad -> case (grips centred on the screen)
rg_off = [  glass_w / 2 + grip_gap  - 100, 150];  // right grip KiCad -> case
function lg(p) = [p[0] + lg_off[0], lg_off[1] - p[1]];
function rg(p) = [p[0] + rg_off[0], rg_off[1] - p[1]];

grip_pcb_z = depth - lip - 12;        // back of the grip PCBs (6x6x5 switches + caps)

// Grip PCBs are 75 x 100 mm rectangles (KiCad 100..175 x 100..200).
left_outline  = [[100,100],[175,100],[175,200],[100,200]];
right_outline = left_outline;

// Controls (KiCad coordinates of the switch centres).
dpad_c   = [121.75, 122.75];
select_c = [157.75, 105.75];
face_c   = [[146.75,109.75],[134.75,122.75],[158.75,122.75],[146.75,135.75]];
start_c  = [110.75, 105.75];
home_c   = [110.75, 118.75];
lstick_c = [151, 174.5];              // centres of the grip PCB stick cut-outs
rstick_c = [124, 176];

// Thumbstick: KY-023 module (34 x 26 mm PCB, 4 x M3 holes 27 x 20 mm; VERIFY
// against the bought module). Mounted on back-shell bosses, the stick passes
// through the grip PCB cut-out. Module PCB at stick_pcb_z puts the stick top
// about 8 mm above the front face (module height 32 mm).
ky_holes    = [[-13.5, -10], [13.5, -10], [-13.5, 10], [13.5, 10]];
stick_pcb_z = depth - 24;
lg_holes = [[115,108],[135,190]];
rg_holes = [[160,108],[140,190]];

// ---------------------------------------------------------------- core board
// 110 x 58 board, KiCad origin (100,100); behind the right part of the
// screen (under the display FPC), above the right stick module.
core_z = 5;                           // back of the core PCB
function cb(p) = [p[0] - 43, 147 - p[1]];
core_holes = [[104,104],[134,104],[206,144],[196,152]];

// ---------------------------------------------------------------- sizes
face_d   = 11;    // face button cap
dpad_arm = 9.5;   // D-pad cross arm width
dpad_len = 30;    // D-pad cross length
small_d  = 7;     // Start / Select / Home
stick_d  = 26;    // stick opening (KY-023 throw)
standoff_d = 6;   // M2.5 boss
insert_d   = 3.6; // M2.5 heat-set insert hole

// ---------------------------------------------------------------- button caps
switch_h   = 5;     // 6 x 6 x 5 mm tactile switch, actuator top above the PCB
cap_out    = 2.5;   // how far a cap stands above the front face
cap_flange = 1.2;
// Cap length from the switch actuator to the top of the cap.
cap_len = depth - (grip_pcb_z + 1.6 + switch_h) + cap_out;

// ================================================================ fit checks
// Clearances between the parts, from the dimensions above. OpenSCAD stops
// with an error if a change makes two parts collide. Part heights marked
// VERIFY come from data sheets or sellers, not from measured parts.
glass_back   = glass_top - glass_t;
pi_ports_top = pi_pcb_z + 1.6 + 16;            // Pi 5 USB/Ethernet stack
devkit_top   = core_z + 1.6 + 8.5 + 1.6 + 3.2;  // socket + DevKitC + module
cell_d       = 18.5;                           // 18650 (VERIFY holder)
ky_height    = 32;                             // KY-023 PCB bottom to stick top
fit = [
    ["Pi ports below the glass",          glass_back - pi_ports_top],
    ["X1200 cells above the back wall",   ups_pcb_z - wall - cell_d],
    ["DevKitC below the grip PCB",        grip_pcb_z - devkit_top],
    ["Core JST plugs below the KY-023",   stick_pcb_z - (core_z + 1.6 + 16)],
    ["Switch top below the front wall",   depth - lip - (grip_pcb_z + 1.6 + switch_h)],
    ["KY-023 module above the back wall", stick_pcb_z - wall - 4],
];
for (f = fit) {
    echo(str("FIT ", f[0], ": ", f[1], " mm"));
    assert(f[1] >= 0.5, str("Collision: ", f[0], " (", f[1], " mm)"));
}
stick_out = stick_pcb_z + ky_height - depth;
echo(str("FIT stick top above the front: ", stick_out, " mm"));
assert(stick_out >= 5 && stick_out <= 11, "Stick height out of range");
echo(str("FIT cap length: ", cap_len, " mm, stands ", cap_out, " mm proud"));

// ================================================================ outline
module body_2d(grow = 0) {
    offset(r = r_edge + grow) square([case_w - 2 * r_edge, case_h - 2 * r_edge], center = true);
}

module shell_solid() {
    // Soft front and back edges: chamfer the outline by 2 mm.
    hull() {
        translate([0, 0, 2]) linear_extrude(depth - 4) body_2d();
        linear_extrude(depth) body_2d(-2);
    }
}

module cavity() {
    translate([0, 0, wall]) linear_extrude(depth - wall - lip) body_2d(-wall);
}

// ================================================================ openings
module front_openings() {
    // Screen window (VA + 0.8 mm each side) and glass pocket.
    translate([0, 0, depth - lip - 1])
        linear_extrude(lip + 2)
            offset(r = 1) square([va_w + 1.6 - 2, va_h + 1.6 - 2], center = true);
    translate([0, 0, glass_top - glass_t - 0.01])
        linear_extrude(glass_t + 0.01)
            offset(r = 2) square([glass_w + 2 * tol - 4, glass_h + 2 * tol - 4], center = true);

    hz = depth - lip - 1;  // through the front wall
    // D-pad cross.
    translate(concat(lg(dpad_c), hz)) linear_extrude(lip + 2) {
        square([dpad_arm + 2 * tol, dpad_len + 2 * tol], center = true);
        square([dpad_len + 2 * tol, dpad_arm + 2 * tol], center = true);
    }
    // Face buttons.
    for (c = face_c) translate(concat(rg(c), hz))
        cylinder(d = face_d + 2 * tol, h = lip + 2);
    // Small buttons.
    for (p = [lg(select_c), rg(start_c), rg(home_c)]) translate(concat(p, hz))
        cylinder(d = small_d + 2 * tol, h = lip + 2);
    // Sticks.
    for (p = [lg(lstick_c), rg(rstick_c)]) translate(concat(p, hz))
        cylinder(d = stick_d, h = lip + 2);
    // Status LED window, centred under the screen.
    translate([0, -glass_h / 2 - 6, hz])
        linear_extrude(lip + 2) offset(r = 1) square([28, 2], center = true);
}

module shoulder_slots() {
    // L / R shoulder openings in the top wall, above each grip.
    for (sx = [-1, 1])
        translate([sx * (glass_w / 2 + grip_gap + 38), glass_h / 2 + 11, split_z - 4])
            cube([30, 30, 10], center = true);
}

module back_openings() {
    // Pi 5 vents: slots in the top and bottom walls beside the Pi.
    for (sy = [-1, 1], i = [-4 : 4])
        translate([pi_c[0] + i * 6, sy * case_h / 2, pi_pcb_z + 9])
            cube([2.5, 10, 12], center = true);
    // Back vents behind the X1200 cells.
    for (i = [-3 : 3]) translate([pi_c[0] + i * 7, pi_c[1], -1])
        linear_extrude(wall + 2) offset(r = 1) square([1.5, 50], center = true);
    // Speaker grille (28-40 mm speaker), below the core board.
    for (x = [-3 : 3], y = [-3 : 3])
        if (x * x + y * y <= 10)
            translate([92 + x * 4.5, -32 + y * 4.5, -1]) cylinder(d = 2.5, h = wall + 2);
    // X1200 USB-C charging input, bottom wall (VERIFY the side on the board).
    translate([pi_c[0], -case_h / 2, ups_pcb_z - 3]) rotate([90, 0, 0])
        linear_extrude(20, center = true) offset(r = 1.5) square([9, 3.5], center = true);
}

// ================================================================ bosses
module boss(p, z0, h, d = standoff_d) {
    translate(concat(p, z0)) difference() {
        cylinder(d = d, h = h);
        translate([0, 0, h - 5]) cylinder(d = insert_d, h = 6);
    }
}

module back_bosses() {
    // Core board, M2.5 inserts.
    for (h = core_holes) boss(cb(h), wall - 0.1, core_z - wall + 0.1);
    // Grip PCBs: tall bosses up to the grip PCB.
    for (h = lg_holes) boss(lg(h), wall - 0.1, grip_pcb_z - wall + 0.1);
    for (h = rg_holes) boss(rg(h), wall - 0.1, grip_pcb_z - wall + 0.1);
    // Thumbstick modules (M3 self-tapping, 2.5 mm pilot).
    for (c = [lg(lstick_c), rg(rstick_c)], h = ky_holes)
        translate(concat(c + h, wall - 0.1)) difference() {
            cylinder(d = 6, h = stick_pcb_z - wall + 0.1);
            translate([0, 0, 2]) cylinder(d = 2.5, h = stick_pcb_z);
        }
    // X1200 UPS (the Pi is screwed on top of it with its own standoffs).
    for (h = pi_holes) boss(pi_c + h, wall - 0.1, ups_pcb_z - wall + 0.1);
    // Screen driver board: bosses up to its back.
    for (h = drv_holes) boss(glass_pt(h), wall - 0.1, drv_back - 1.6 - wall + 0.1);
    // Shell screw tubes (M2.5 x 30 from the back into front-shell inserts).
    for (p = shell_screws()) translate(concat(p, wall - 0.1))
        cylinder(d = 7, h = split_z - wall + 0.1);
}

// Between the glass and the grips, and above/below the glass; clear of the
// core board (top right) and the grip PCBs.
function shell_screws() = [
    [-124.5, 44], [-124.5, -44], [124.5, -44], [0, 46], [0, -46], [40, 46]];

module front_bosses() {
    // Shell screw bosses with M2.5 heat-set inserts.
    for (p = shell_screws()) translate(concat(p, split_z)) difference() {
        cylinder(d = 7, h = depth - lip - split_z + 0.1);
        translate([0, 0, -1]) cylinder(d = insert_d, h = 7);
    }
}

// ================================================================ kickstand
// Right-triangle stand hinged along a vertical axis in the middle of the
// back. Closed it lies flat on the back; swung out 90 degrees, its bottom leg
// rests on the table and the case leans back about 25 degrees on its flat
// bottom edge (leg = depth + 15 mm / tan 25). Pin: 2 mm steel rod, 90 mm.
st_leg   = 86;            // both legs of the triangle
st_t     = 3;             // plate thickness
st_x     = 43;            // hinge axis X (plate spans X -43..43 when closed)
st_y0    = -case_h / 2 + 15;  // bottom of the hinge (right-angle corner)
st_zc    = -3;            // hinge axis Z (outside the back)
knuckle_d = 6;  pin_d = 2.2;
back_knuckles  = [[0, 14], [36, 50], [72, 86]];
stand_knuckles = [[14.6, 35.4], [50.6, 71.4]];

module knuckles(spans) {
    for (k = spans) translate([0, k[0], 0]) rotate([-90, 0, 0])
        difference() {
            cylinder(d = knuckle_d, h = k[1] - k[0]);
            translate([0, 0, -1]) cylinder(d = pin_d, h = k[1] - k[0] + 2);
        }
}

module stand_local() {
    // Local frame: hinge axis on the Y axis, plate in the XY plane towards -X.
    difference() {
        union() {
            translate([0, 0, -st_t / 2]) linear_extrude(st_t)
                polygon([[-1, 0], [-st_leg, 0], [-1, st_leg - 1]]);
            knuckles(stand_knuckles);
        }
        // Room for the back knuckles.
        for (k = back_knuckles) translate([0, k[0] - 0.6, 0]) rotate([-90, 0, 0])
            cylinder(d = knuckle_d + 0.8, h = k[1] - k[0] + 1.2);
        translate([0, -1, 0]) rotate([-90, 0, 0]) cylinder(d = pin_d, h = st_leg + 2);
        // Weight relief.
        translate([0, 0, -st_t]) linear_extrude(2 * st_t)
            offset(r = 2) polygon([[-14, 10], [-st_leg + 22, 10], [-14, st_leg - 22]]);
    }
}

module stand_hinge_back() {
    translate([st_x, st_y0, st_zc]) {
        knuckles(back_knuckles);
        // Feet joining each knuckle to the back wall.
        for (k = back_knuckles) translate([-knuckle_d / 2, k[0], 0])
            cube([knuckle_d, k[1] - k[0], -st_zc + 0.5]);
    }
}

module stand_in_place(open = 0) {
    translate([st_x, st_y0, st_zc]) rotate([0, -open, 0]) stand_local();
}

// ================================================================ parts
module front_shell() {
    difference() {
        intersection() {
            shell_solid();
            translate([-500, -500, split_z]) cube([1000, 1000, depth]);
        }
        cavity();
        front_openings();
        shoulder_slots();
        // Clearance holes for the shell screws pass from the back.
    }
    front_bosses();
}

module back_shell() {
    difference() {
        union() {
            difference() {
                intersection() {
                    shell_solid();
                    translate([-500, -500, -1]) cube([1000, 1000, split_z + 1]);
                }
                cavity();
            }
            back_bosses();
            stand_hinge_back();
        }
        back_openings();
        shoulder_slots();
        // Countersunk screw holes from the outside.
        for (p = shell_screws()) translate(concat(p, -1)) {
            cylinder(d = 2.8, h = split_z + 2);
            cylinder(d1 = 6, d2 = 2.8, h = 2.6);
        }
    }
}

module caps() {
    // Face buttons: dome cap with a retaining flange.
    // Length runs from the switch actuator to cap_out above the front face.
    for (i = [0 : 3]) translate([i * 16, 0, 0]) {
        cylinder(d = face_d + 3, h = cap_flange);
        cylinder(d = face_d, h = cap_len - 1.5);
        translate([0, 0, cap_len - 1.5]) scale([1, 1, 0.27]) sphere(d = face_d);
    }
    // Small buttons.
    for (i = [0 : 2]) translate([i * 12, 20, 0]) {
        cylinder(d = small_d + 3, h = cap_flange);
        cylinder(d = small_d, h = cap_len - 0.5);
    }
    // D-pad cross.
    translate([80, 10, 0]) {
        linear_extrude(cap_flange) offset(r = 1.5) {
            square([dpad_arm, dpad_len], center = true);
            square([dpad_len, dpad_arm], center = true);
        }
        linear_extrude(cap_len - 0.5) {
            square([dpad_arm, dpad_len], center = true);
            square([dpad_len, dpad_arm], center = true);
        }
    }
}

// Board outlines for checking the fit (not printed).
module boards() {
    color("green", 0.6) {
        translate([0, 0, glass_top - glass_t]) linear_extrude(glass_t)
            square([glass_w, glass_h], center = true);
        translate(concat(cb([100, 158]), core_z)) cube([110, 58, 1.6]);
        translate([0, 0, grip_pcb_z]) linear_extrude(1.6) {
            polygon([for (p = left_outline) lg(p)]);
            polygon([for (p = right_outline) rg(p)]);
        }
    }
    color("orange", 0.6) {  // X1200 with cells, Pi 5 on top
        translate(concat(pi_c - [28, 42.5], wall)) cube([56, 85, ups_pcb_z + 1.6 - wall]);
        translate(concat(pi_c - [28, 42.5], pi_pcb_z)) cube([56, 85, 1.6]);
    }
}

if (part == "front") front_shell();
else if (part == "back") back_shell();
else if (part == "caps") caps();
else if (part == "stand") rotate([90, 0, 0]) stand_local();
else if (part == "layout") {
    // Top view of where every board sits: back shell, boards, screen outline.
    color("gray") back_shell();
    color("dodgerblue", 0.9) translate(concat(cb([100, 158]), core_z)) cube([110, 58, 1.6]);
    color("orange") translate(concat(pi_c - [28, 42.5], pi_pcb_z)) cube([56, 85, 1.6]);
    color("green") translate([0, 0, grip_pcb_z]) linear_extrude(1.6) {
        polygon([for (p = left_outline) lg(p)]);
        polygon([for (p = right_outline) rg(p)]);
    }
    color("black") translate([0, 0, depth - 2]) linear_extrude(0.5) difference() {
        square([glass_w, glass_h], center = true);
        square([glass_w - 3, glass_h - 3], center = true);
    }
}
else {
    color("gray") back_shell();
    color("white", 0.5) front_shell();
    color("dimgray") stand_in_place(open_stand);
    boards();
}
