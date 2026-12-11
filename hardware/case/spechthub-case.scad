// SpechtHub handheld case, v1 (original design).
//
// Two printed shells split behind the screen glass:
//   part = "front" : bezel, screen window, button/stick openings
//   part = "back"  : tray with standoffs for every board, vents, speaker grille
//   part = "caps"  : printed button caps (one plate)
//   part = "assembly" : both shells with board outlines, for checking
//
// Coordinates: millimetres, origin at the screen centre, +X right,
// +Y up, +Z towards the user. z = 0 is the outside of the back shell.
//
// Screen data: Waveshare 8.8inch DSI LCD drawing 2024-10-25
// (glass 240.50 x 68.00, VA 219.88 x 55.72, driver board 109 x 64,
// Pi 5 on M2.5 H8 standoffs). Grip and core-board positions come from
// the KiCad files in hardware/*/ (KiCad page coordinates, Y down).

part = "assembly";
$fn = 48;

// ---------------------------------------------------------------- general
wall      = 2.4;     // shell wall
depth     = 42;      // total thickness (Pi 5 ports need ~16 mm behind it)
split_z   = 28;      // front/back shell split height
r_edge    = 6;       // plan-view corner radius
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
pi_holes  = [[83.95, 13.5], [141.95, 13.5], [83.95, 62.5], [141.95, 62.5]];

function glass_pt(p) = [glass_x0 + p[0], glass_y0 - p[1]];

// ---------------------------------------------------------------- grips
grip_gap = 8;                         // screen edge to grip PCB inner edge
lg_off = [-(glass_w / 2 + grip_gap) - 175, 138];  // left grip KiCad -> case
rg_off = [  glass_w / 2 + grip_gap  - 100, 138];  // right grip KiCad -> case
function lg(p) = [p[0] + lg_off[0], lg_off[1] - p[1]];
function rg(p) = [p[0] + rg_off[0], rg_off[1] - p[1]];

grip_pcb_z = depth - lip - 12;        // back of the grip PCBs (6x6x5 switches + caps)

left_outline = [[175,100],[125,100],[115,102],[107,108],[102,117],[100,130],
                [102,150],[108,172],[117,190],[127,199],[137,200],[146,195],
                [155,182],[165,168],[173,162],[175,158]];
right_outline = [[100,100],[150,100],[160,102],[168,108],[173,117],[175,130],
                 [173,150],[167,172],[158,190],[148,199],[138,200],[129,195],
                 [120,182],[110,168],[102,162],[100,158]];

// Controls (KiCad coordinates of the switch centres).
dpad_c   = [121.75, 122.75];
select_c = [157.75, 105.75];
face_c   = [[146.75,109.75],[134.75,122.75],[158.75,122.75],[146.75,135.75]];
start_c  = [110.75, 105.75];
home_c   = [110.75, 118.75];
lstick_c = [150, 172];                // stick bay centres (grip PCB cut-outs)
rstick_c = [125, 172];
lg_holes = [[115,108],[135,190]];
rg_holes = [[160,108],[140,190]];

// ---------------------------------------------------------------- core board
// 110 x 58 board, KiCad origin (100,100); placed behind the left part of
// the screen, next to the Pi, USB end towards the Pi.
core_z = 5;                           // back of the core PCB
function cb(p) = [p[0] - 100 - 150, 26 - (p[1] - 100)];
core_holes = [[104,104],[134,104],[206,144],[196,152]];

// ---------------------------------------------------------------- sizes
face_d   = 11;    // face button cap
dpad_arm = 9.5;   // D-pad cross arm width
dpad_len = 30;    // D-pad cross length
small_d  = 7;     // Start / Select / Home
stick_d  = 24;    // stick opening
standoff_d = 6;   // M2.5 boss
insert_d   = 3.6; // M2.5 heat-set insert hole

// ================================================================ outline
module grip_shape(pts, off_fn) {
    offset(r = 4) polygon([for (p = pts) off_fn == 0 ? lg(p) : rg(p)]);
}

module body_2d(grow = 0) {
    offset(r = grow) union() {
        // Centre band around the screen.
        offset(r = r_edge) offset(delta = -r_edge)
            square([glass_w + 2 * grip_gap + 20, glass_h + 22], center = true);
        // Grips, joined to the band with a hull for a smooth shoulder.
        hull() {
            grip_shape(left_outline, 0);
            translate([-glass_w / 2 - 4, 0]) square([8, glass_h + 22], center = true);
        }
        hull() {
            grip_shape(right_outline, 1);
            translate([glass_w / 2 + 4, 0]) square([8, glass_h + 22], center = true);
        }
    }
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
    // Pi 5 vents (behind the Pi cooler).
    pc = (glass_pt(pi_holes[0]) + glass_pt(pi_holes[3])) / 2;
    for (i = [-4 : 4]) translate([pc[0] + i * 6, pc[1], -1])
        linear_extrude(wall + 2) offset(r = 1) square([1, 34], center = true);
    // Speaker grille (28-40 mm speaker), behind the right part of the screen.
    for (x = [-3 : 3], y = [-3 : 3])
        if (x * x + y * y <= 10)
            translate([75 + x * 4.5, y * 4.5, -1]) cylinder(d = 2.5, h = wall + 2);
    // USB-C for power/charging, bottom edge below the Pi (VERIFY with the UPS).
    translate([pc[0], -glass_h / 2 - 11, 10]) rotate([90, 0, 0])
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
    // Screen driver board: bosses up to its back (Pi hangs between them).
    for (h = drv_holes) boss(glass_pt(h), wall - 0.1, drv_back - 1.6 - wall + 0.1);
    // Shell screw tubes (M2.5 x 30 from the back into front-shell inserts).
    for (p = shell_screws()) translate(concat(p, wall - 0.1))
        cylinder(d = 7, h = split_z - wall + 0.1);
}

function shell_screws() = [
    [-glass_w / 2 - 2, glass_h / 2 + 6], [glass_w / 2 + 2, glass_h / 2 + 6],
    [-glass_w / 2 - 2, -glass_h / 2 - 6], [glass_w / 2 + 2, -glass_h / 2 - 6],
    lg([140, 194]), rg([135, 194])];

module front_bosses() {
    // Stick modules mount on the front shell (2 x M2.5 each, VERIFY module).
    for (s = [lg(lstick_c), rg(rstick_c)]) for (dx = [-13, 13])
        translate(concat(s + [dx, -10], split_z)) difference() {
            cylinder(d = 6, h = depth - lip - split_z + 0.1);
            translate([0, 0, -1]) cylinder(d = 2.2, h = 8);
        }
    // Shell screw bosses with M2.5 heat-set inserts.
    for (p = shell_screws()) translate(concat(p, split_z)) difference() {
        cylinder(d = 7, h = depth - lip - split_z + 0.1);
        translate([0, 0, -1]) cylinder(d = insert_d, h = 7);
    }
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
    for (i = [0 : 3]) translate([i * 16, 0, 0]) {
        cylinder(d = face_d + 3, h = 1.2);
        cylinder(d = face_d, h = 6);
        translate([0, 0, 6]) scale([1, 1, 0.35]) sphere(d = face_d);
    }
    // Small buttons.
    for (i = [0 : 2]) translate([i * 12, 20, 0]) {
        cylinder(d = small_d + 3, h = 1.2);
        cylinder(d = small_d, h = 6.5);
    }
    // D-pad cross.
    translate([80, 10, 0]) {
        linear_extrude(1.2) offset(r = 1.5) {
            square([dpad_arm, dpad_len], center = true);
            square([dpad_len, dpad_arm], center = true);
        }
        linear_extrude(6.5) {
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
    color("orange", 0.6)  // Pi 5 hanging on 8 mm standoffs behind the driver board
        translate(concat(glass_pt([80.45, 66]), drv_back - 8 - 1.6)) cube([85, 56, 1.6]);
}

if (part == "front") front_shell();
else if (part == "back") back_shell();
else if (part == "caps") caps();
else if (part == "layout") {
    // Top view of where every board sits: back shell, boards, screen outline.
    color("gray") back_shell();
    color("dodgerblue", 0.9) translate(concat(cb([100, 158]), core_z)) cube([110, 58, 1.6]);
    color("orange") translate(concat(glass_pt([80.45, 66]), 30)) cube([85, 56, 1.6]);
    color("green") translate([0, 0, grip_pcb_z]) linear_extrude(1.6) {
        polygon([for (p = left_outline) lg(p)]);
        polygon([for (p = right_outline) rg(p)]);
    }
    color("black") translate([0, 0, 40]) linear_extrude(0.5) difference() {
        square([glass_w, glass_h], center = true);
        square([glass_w - 3, glass_h - 3], center = true);
    }
}
else {
    color("gray") back_shell();
    color("white", 0.5) front_shell();
    boards();
}
