// MuteMe network box: enclosure for a Waveshare ESP32-S3-ETH with PoE module.
//
// Two halves that sandwich the board, split on the plane of the board's RJ45-side surface.
// The board's faces are called the RJ45 side (RJ45, PoE module, ESP32) and the USB side
// (USB-C, SD slot, ACT/LINK LEDs, WS2812).
//
//   back  - goes against the wall, with the RJ45 side facing it. Deep enough for the RJ45 and
//           the PoE module. Carries the wall flange with four countersunk holes, and a lip
//           around its rim that locates the front half.
//   front - the visible shell, chamfered. The board screws to standoffs on its inside, USB side
//           facing the face. Light pipes carry the board's ACT, LINK and WS2812 LEDs to the
//           face, with debossed labels, plus an optional debossed name.
//
// Fixing: the board screws to the front half with four short M2 screws, fitted before the PoE
// module is plugged in. The back half then snaps on: a bead swept along the outside of its lip
// clicks into a groove in the front half's wall. The walls bow along their length to let it
// past, which is in line with the print layers. The bead skips the corners, which are too stiff
// to give. A notch at the far end takes a screwdriver to prise the halves apart.
//
// Both connectors sit at the same end of the board, one on each face, so they leave through
// windows that meet at the split line.
//
// Units: mm. Origin: inside corner of the cavity at the far (antenna) end, on the split plane.
// X runs along the board towards the connectors, Y across it, Z out from the wall. Seen from
// the front, X is to the right and Y is up.
//
// Values marked MEASURE are estimates. Check them with calipers on the real board.

part = "assembly"; // [assembly, back, front, print]
explode = 0;       // assembly view only: gap between the halves

/* [Board: Waveshare ESP32-S3-ETH] */
pcb_l   = 73.0;   // measured (72.8 on the Waveshare drawing)
pcb_w   = 21.0;   // measured, matches the drawing
pcb_t   = 1.6;    // measured
hole_x0 = 1.58;   // far edge to first hole column centre (drawing)
hole_dx = 54.15;  // hole pitch along the board (drawing)
hole_dy = 18.25;  // hole pitch across the board (drawing)

/* [Connectors, at the PCB's connector edge] */
rj45_w = 16.4;      // measured: RJ45 body width
rj45_h = 13.0;      // measured: RJ45 height off the RJ45-side surface
usb_h = 3.3;        // USB-C receptacle height off the USB-side surface
usb_plug_h = 6.7;   // measured: USB-C adapter's plug moulding, which must fit the port window
usb_plug_w = 11.0;  // measured
usb_plug_clr = 0.3; // above the plug moulding in the window
port_dy = 0;        // checked: connectors' centre offset from the PCB centreline

/* [LEDs (on the USB side)] */
led_x = 72.2;       // measured, approximate: far edge to the LEDs
led_pitch = 17.78;  // drawing: ACT to LINK, centred on the board; ACT is on the BOOT side
ws_x = 59.0;        // measured: far edge to the WS2812
ws_y = 6.0;         // measured: LINK-side edge to the WS2812
led_h = 0.9;        // LED height off the PCB
pipe_d = 1.75;      // unprinted clear filament, pushed into the guide
pipe_fit = 0.2;     // 1.95 mm bore, as on the Plum case
pipe_gap = 0.3;     // rod end to LED
led_label_size = 2.6;

/* [PoE module (on the RJ45 side)] */
poe_w = 21;     // module width across the board: no wider than the PCB, from photos
poe_gap = 11;   // MEASURE: board's RJ45-side surface to the near face of the module's PCB
poe_t = 1.6;    // MEASURE: module PCB thickness
poe_top = 20;   // module stack measured at 18.5 to 19 off the RJ45-side surface, plus 1 margin

/* [Case] */
wall = 2.8;         // split between the lip, the groove and the skin outside it
face_t = 2.4;       // front face
floor_t = 2.4;      // back face
corner_r = 5.0;     // vertical corner radius, outside
inner_r = 0.8;      // inside corners: small, so the PCB's square corners clear them
chamfer = 1.5;      // front edge chamfer, and the back edge when there are no ears
usb_side_h = 5.6;   // PCB's USB-side surface to the inside of the face: set by the USB plug
far_clr = 1.0;      // far end of the PCB to the wall
conn_clr = 0.3;     // connector end of the PCB to the wall
side_clr = 0.5;     // each long side of the PCB to the wall
standoff_d = 5.0;
m2_pilot = 1.7;     // M2 threading itself into PETG
pilot_depth = 6.6;  // from the PCB's USB-side surface; runs into the face, leaving 1.4
nut_relief_d = 5.0; // back half's wall is cut back around the screws for M2 nuts and heads

/* [Joint] */
lip_h = 3.2;        // lip on the back half's rim
lip_t = 1.25;       // lip thickness
lip_fit = 0.15;     // lip to the front half, each side
bead = 0.4;         // bead depth; grip is this less lip_fit. Tune after a test print
bead_z = 1.9;       // bead's peak, above the split
bead_corner = 7;    // bead starts this far from the corners on the long sides
bead_end_w = 10;    // bead length on the far-end wall
flex_clr = 0.5;     // room inside the lip for it to bow inwards
pry_w = 8;          // screwdriver notch in the far-end wall
pry_h = 1.2;

/* [BOOT/RESET buttons (on the USB side, overhanging the long edges)] */
btn_x = 61.7;       // measured: far edge to the buttons' centre
btn_w = 7;          // relief width
btn_h = 4;          // relief height off the PCB
btn_relief = 0.7;   // relief depth into the wall

/* [Wall flange] */
ears = true;        // screw ears; false gives a plain back, for tape or Velcro
flange_w = 12;      // how far it sticks out each side
flange_t = 4;
flange_hole = 4.5;  // for 4 mm countersunk screws
flange_cs = 8.6;    // countersink diameter
flange_hole_inset = 9; // from each end

/* [Label] */
label = "MUTEME";
label_size = 7;
label_depth = 0.6;
label_font = "Liberation Sans:style=Bold";

$fn = 48;

// ---- Derived ----
inner_w = max(pcb_w, poe_w) + 2 * side_clr;
inner_l = far_clr + pcb_l + conn_clr;
outer_l = inner_l + 2 * wall;
outer_w = inner_w + 2 * wall;

usb_face = pcb_t;                          // z of the PCB's USB-side surface
face_in = usb_face + usb_side_h;           // z of the inside of the front face
front_h = face_in + face_t;                // split plane to the front face
back_depth = poe_top + floor_t;            // split plane to the wall

pcb_x0 = far_clr;
pcb_y0 = (inner_w - pcb_w) / 2;
pcb_cy = pcb_y0 + pcb_w / 2;
port_cy = pcb_cy + port_dy;

holes = [for (dx = [0, hole_dx], dy = [0, hole_dy])
    [pcb_x0 + hole_x0 + dx, pcb_y0 + (pcb_w - hole_dy) / 2 + dy]];
leds = [["ACT",  [pcb_x0 + led_x, pcb_cy + led_pitch / 2]],
        ["LINK", [pcb_x0 + led_x, pcb_cy - led_pitch / 2]],
        ["STATUS", [pcb_x0 + ws_x, pcb_y0 + ws_y]]];  // WS2812, driven by the firmware

// port windows: RJ45 below the split, USB plug moulding above it
usb_cz = usb_face + usb_h / 2;
port_z0 = -(rj45_h + 0.5);
port_z1 = usb_cz + usb_plug_h / 2 + usb_plug_clr;
rj45_win_w = rj45_w + 1.0;      // back half
usb_win_w = usb_plug_w + 1.0;   // front half, narrower to clear the light pipes

assert(port_z1 < face_in, "USB plug moulding doesn't fit under the face: raise usb_side_h");
assert(poe_gap + poe_t < poe_top, "PoE module is deeper than the cavity: raise poe_top");
assert(wall - lip_t - lip_fit - bead >= 0.8, "wall too thin outside the groove");

assert(usb_side_h + face_t - pilot_depth >= 1.2, "screw pilots too close to the front face");

eps = 0.01;

// ---- Helpers ----
module rrect2d(size, r) {
    r2 = max(min(r, size.x / 2 - eps, size.y / 2 - eps), eps);
    offset(r = r2) offset(delta = -r2) square([size.x, size.y]);
}

module rrect(size, r, h) { linear_extrude(h) rrect2d(size, r); }

// rounded box with its top edge chamfered
module chamfer_box(size, r, h, c) {
    hull() {
        rrect([size.x, size.y], r, h - c);
        translate([c, c, 0]) rrect([size.x - 2 * c, size.y - 2 * c], r - c, h);
    }
}

module outer2d() { translate([-wall, -wall]) rrect2d([outer_l, outer_w], corner_r); }
module inner2d() { rrect2d([inner_l, inner_w], inner_r); }

module port_window(z0, z1, w) {
    translate([inner_l - 1, port_cy - w / 2, z0])
        cube([wall + 2, w, z1 - z0]);
}

// the y = 0 side, and a mirrored copy for the other long side
module both_sides() {
    children();
    translate([0, inner_w, 0]) mirror([0, 1, 0]) children();
}

// ---- Snap rim ----
// Band from the cavity outwards by d, with a bead of depth b peaking at bead_z. The lower face is
// 45 degrees, so it holds but still releases; the upper one is a gentler lead-in.
module bead_solid(d, b) {
    hull() {
        translate([0, 0, bead_z - b - 0.1]) linear_extrude(eps) offset(delta = d) inner2d();
        translate([0, 0, bead_z - 0.1]) linear_extrude(0.2) offset(delta = d + b) inner2d();
        translate([0, 0, bead_z + 2 * b]) linear_extrude(eps) offset(delta = d) inner2d();
    }
}

// where the bead runs: the straights, clear of the corners
module bead_zone() {
    translate([bead_corner, -wall, 0]) cube([inner_l - bead_corner - 1, inner_w + 2 * wall, lip_h]);
    translate([-wall, (inner_w - bead_end_w) / 2, 0]) cube([wall + 1, bead_end_w, lip_h]);
}

module lip() {
    difference() {
        union() {
            translate([0, 0, -eps]) linear_extrude(lip_h + eps) offset(delta = lip_t) inner2d();
            intersection() { bead_solid(lip_t, bead); bead_zone(); }
        }
        translate([0, 0, -1]) linear_extrude(lip_h + 2) inner2d();
        // none across the connector end, where the ports are, nor beside the ACT/LINK light pipe guides
        translate([inner_l - inner_r, -wall - 1, 0]) cube([wall + inner_r + 1, inner_w + 2 * wall + 2, lip_h + 1]);
        // gaps for the BOOT/RESET buttons
        translate([pcb_x0 + btn_x - btn_w / 2, -wall - 1, 0]) cube([btn_w, inner_w + 2 * wall + 2, lip_h + 1]);
    }
}

// matching recess in the front half
module lip_recess() {
    intersection() {
        union() {
            translate([0, 0, -eps]) linear_extrude(lip_h + 0.2) offset(delta = lip_t + lip_fit) inner2d();
            bead_solid(lip_t + lip_fit, bead);
        }
        translate([-wall - 1, -wall - 1, -1]) cube([inner_l + wall + 1.2, inner_w + 2 * wall + 2, lip_h + 2]);
    }
    translate([-wall - 1, (inner_w - pry_w) / 2, -eps]) cube([wall + 1 - lip_t - lip_fit, pry_w, pry_h]);
}

// ---- Back half (against the wall, RJ45 side) ----
module back() {
    difference() {
        union() {
            // shell; without the ears its back edge is chamfered to match the front
            if (ears) translate([0, 0, -back_depth]) linear_extrude(back_depth) outer2d();
            else translate([-wall, -wall, 0]) mirror([0, 0, 1])
                chamfer_box([outer_l, outer_w], corner_r, back_depth, chamfer);
            lip();
            // flange
            if (ears) translate([-wall, -wall - flange_w, -back_depth])
                chamfer_box([outer_l, outer_w + 2 * flange_w], corner_r, flange_t, 1.0);
        }
        // cavity
        translate([0, 0, -back_depth + floor_t]) linear_extrude(back_depth) inner2d();
        // room for nuts and screw heads, which overhang the PCB's long edges
        for (h = holes) translate([h.x, h.y, -back_depth + floor_t])
            cylinder(d = nut_relief_d, h = poe_top);
        // port window, RJ45 part (the lip is cut too)
        port_window(port_z0, lip_h + 1, rj45_win_w);
        // flange holes, countersunk on the visible side
        if (ears) for (x = [-wall + flange_hole_inset, inner_l + wall - flange_hole_inset],
             y = [-wall - flange_w / 2, inner_w + wall + flange_w / 2])
            translate([x, y, -back_depth - 1]) {
                cylinder(d = flange_hole, h = flange_t + 2);
                translate([0, 0, 1 + flange_t - (flange_cs - flange_hole) / 2])
                    cylinder(d1 = flange_hole, d2 = flange_cs, h = (flange_cs - flange_hole) / 2 + eps);
            }
    }
}

// ---- Front half (visible, USB side) ----
module front() {
    difference() {
        union() {
            difference() {
                translate([-wall, -wall, 0]) chamfer_box([outer_l, outer_w], corner_r, front_h, chamfer);
                translate([0, 0, -eps]) linear_extrude(face_in + eps) inner2d();
                lip_recess();
            }
            // board standoffs and light pipe guides, hanging from the face. Trimmed back from the
            // walls so the lip can bow inwards past them.
            intersection() {
                union() {
                    for (h = holes) translate([h.x, h.y, usb_face]) cylinder(d = standoff_d, h = usb_side_h + eps);
                    for (l = leds) translate([l[1].x, l[1].y, usb_face + led_h + pipe_gap])
                        cylinder(d = pipe_d + 2.0, h = face_in - usb_face - led_h - pipe_gap + eps);
                }
                translate([flex_clr, flex_clr, 0]) cube([inner_l, inner_w - 2 * flex_clr, face_in + 1]);
            }
        }
        // relief for the BOOT/RESET buttons, which overhang the board's edges
        both_sides() translate([pcb_x0 + btn_x - btn_w / 2, -btn_relief, -eps])
            cube([btn_w, btn_relief + eps, usb_face + btn_h]);
        // M2 pilots for the board screws
        for (h = holes) translate([h.x, h.y, usb_face - 1]) cylinder(d = m2_pilot, h = pilot_depth + 1);
        // light pipe bores
        for (l = leds) translate([l[1].x, l[1].y, 0]) cylinder(d = pipe_d + pipe_fit, h = front_h + 1);
        // port window, USB part
        port_window(-1, port_z1, usb_win_w);
        face_text();
    }
}

module face_text() {
    translate([0, 0, front_h - label_depth]) linear_extrude(label_depth + 1) {
        if (label != "")
            translate([inner_l * 0.36, inner_w / 2])
                text(label, size = label_size, font = label_font, halign = "center", valign = "center");
        for (l = leds)
            translate([l[1].x - pipe_d / 2 - 1.5, l[1].y])
                text(l[0], size = led_label_size, font = label_font, halign = "right", valign = "center");
    }
}

// the bare PCB, minus its mounting holes, for the clash check
module pcb_solid() {
    difference() {
        translate([pcb_x0, pcb_y0, 0]) cube([pcb_l, pcb_w, pcb_t]);
        for (h = holes) translate([h.x, h.y, -1]) cylinder(d = 2.6, h = pcb_t + 2);
    }
}

// M2 nuts on the board's RJ45 side (4.62 mm across corners), for the clash check
module nuts_solid() {
    for (h = holes) translate([h.x, h.y, -1.7]) cylinder(d = 4.62, h = 1.6);
}

// ---- Board stand-in, for the assembly view only ----
module board_dummy() {
    color("darkgreen") translate([pcb_x0, pcb_y0, 0]) cube([pcb_l, pcb_w, pcb_t]);
    color("silver") translate([pcb_x0 + pcb_l - 21, port_cy - rj45_w / 2, -rj45_h]) cube([21, rj45_w, rj45_h]);
    color("silver") translate([pcb_x0 + pcb_l - 7.5, port_cy - 4.5, usb_face]) cube([7.5, 9, usb_h]);
    for (l = leds) color("yellow") translate([l[1].x - 0.8, l[1].y - 0.5, usb_face]) cube([1.6, 1, led_h]);
    // PoE module PCB: its length is a guess from photos
    color("orange", 0.6) difference() {
        translate([pcb_x0 + 22, (inner_w - poe_w) / 2, -(poe_gap + poe_t)]) cube([36, poe_w, poe_t]);
        for (h = holes) translate([h.x, h.y, -poe_top]) cylinder(d = 2.2, h = poe_top);
    }
}

// ---- Output ----
if (part == "back") {
    translate([0, 0, back_depth]) back();
} else if (part == "front") {
    translate([0, 0, front_h]) rotate([180, 0, 0]) front(); // printed face down
} else if (part == "print") {
    translate([0, 0, back_depth]) back();
    translate([0, outer_w * 2 + flange_w * 2 + 10, front_h]) rotate([180, 0, 0]) front();
} else if (part == "pull") {
    // Front half pulled 0.4 mm off: the bead must be in its way, so this must NOT be empty.
    intersection() { back(); translate([0, 0, 0.4]) front(); }
} else if (part == "clash") {
    // Anything rendered here is an overlap in the assembled case: must be empty. Faces that
    // are meant to touch (the halves at the split, the board on its standoffs) are separated
    // by a hair so that only real overlaps show.
    intersection() { back(); translate([0, 0, 0.02]) front(); }
    intersection() { back(); translate([0, 0, 0.01]) pcb_solid(); }
    intersection() { back(); nuts_solid(); }
    intersection() { translate([0, 0, 0.02]) front(); translate([0, 0, 0.01]) pcb_solid(); }
} else {
    color("dimgrey") back();
    board_dummy();
    color("slategrey", 0.5) translate([0, 0, explode]) front();
}
