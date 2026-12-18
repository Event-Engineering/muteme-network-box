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
// Fixing: M2 screws hold the board to the front half: short ones at the far end, and long ones at
// the socket end that also go through the PoE module and its spacer. Pegs on the back half locate
// the module's other end. The back half then snaps on: a bead swept along the outside of its lip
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

part = "assembly"; // [assembly, back, front, inlay, print, spacer]
slide = 0.3;       // [-0.3, 0.3]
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
rj45_clr = 0.2;     // around the RJ45 in its pocket
rj45_proud = 0.3;   // the RJ45's face past the PCB's edge: "barely", so about up to the wall's inner face
rj45_pocket = 0.4;  // pocket in the end wall's inner face, in case the RJ45 stands a little prouder
rj45_frame = 1.0;   // the window overlaps the RJ45's face by this at the bottom, below the jack's mouth,
                    // so there's no line of sight past it into the case. Across, it matches the USB recess
port_chamfer = 0.6; // on the outside edges of both port openings
usb_h = 3.3;        // USB-C receptacle height off the USB-side surface
usb_plug_h = 6.7;   // measured: USB-C adapter's plug moulding, which must fit the port window
usb_plug_w = 14.0;  // 11.0 measured on ours; room for adapters up to 14 mm wide
usb_plug_clr = 0.3; // around the plug moulding in its recess
usb_plug_r = 2.5;   // recess's corner radius
usb_w = 9.0;        // USB-C receptacle width
usb_clr = 0.3;      // around the receptacle in its slot
usb_skin = 0.8;     // wall left at the bottom of the recess; 0 opens it right through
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
icon_size = 4.4;    // LED icons (3.4 printed too small)
icon_stroke = 0.8;  // line width: two passes of a 0.4 mm nozzle
icon_gap = 1.2;     // pipe bore to icon

/* [PoE module (on the RJ45 side)] */
poe_w = 21;     // module width across the board: no wider than the PCB, from photos
poe_gap = 14;   // measured: board's RJ45-side surface to the near face of the module's PCB
poe_pins_w = 14;  // measured: PoE header's pins on the USB side, centred, in line with the second hole column
poe_pins_clr = 0.4;
poe_pins_h = 3.4; // measured: their height off the USB-side surface
poe_t = 1.6;    // MEASURE: module PCB thickness
poe_top = 20;   // module stack measured at 18.5 to 19 off the RJ45-side surface, plus 1 margin

/* [Pegs for the PoE module's antenna-end holes (on the back half)] */
peg_dx = 33;        // measured: from the socket-end holes; same pitch across the board
peg_post_d = 3.0;   // measured: the room there is around the holes
peg_d = 1.4;        // module's holes are smaller than M2, probably M1.6 clearance (1.8)
peg_gap = 0.3;      // post to the module, so it can't hold the case open

/* [Spacer (between the board and the PoE module, at the socket-end holes)] */
spacer_h = poe_gap;
spacer_d = 4.6;       // posts; limited by the case wall next to the PCB's edge
spacer_bore = 2.3;    // M2 clearance
spacer_open = 0.9;    // posts are cut off this far inside the hole centre, to clear the PoE header.
                      // The bore breaks out there, but the gap is too narrow to let the screw go
spacer_web_x = 1.4;   // hole centres to the near face of the cross-piece: MEASURE, clears the header
spacer_web_t = 1.2;   // cross-piece, in the 1.5 to 2 mm between the header and the magnetics
spacer_web_gap = 1.0; // cross-piece stops short at one end, to clear small parts and solder

/* [Case] */
wall = 3.2;         // split between the lip, the groove and the skin outside it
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
standoff_r = 1.5;   // corner radius of the socket-end standoffs
m2_pilot = 1.7;     // M2 threading itself into PETG
pilot_depth = 6.6;  // from the PCB's USB-side surface; runs into the face, leaving 1.4
nut_relief_d = 5.0; // back half's wall is cut back around the screws for M2 nuts and heads

/* [Joint] */
lip_h = 4.0;        // lip on the back half's rim
lip_t = 1.4;        // lip thickness
lip_fit = 0.1;      // lip to the front half, each side
key_fit = 0.1;      // lip's ends to the standoff blocks, which locate the halves lengthways
key_lead = 0.7;     // lead-in chamfer on those ends
bead = 0.7;         // bead depth; grip is this less lip_fit (0.4 with 0.15 fit was far too loose)
groove_lift = 0.07; // groove sits this much high, taking up the play so the halves pull together
bead_z = 2.0;       // bead's peak, above the split
bead_corner = 6;    // bead starts this far from the corners on the long sides
flex_clr = 0.5;     // room inside the lip for it to bow inwards
pry_w = 8;          // screwdriver notch in the far-end wall
pry_h = 1.2;

/* [BOOT/RESET buttons (on the USB side, overhanging the long edges)] */
btn_x = 61.7;       // measured: far edge to the buttons' centre
btn_w = 7;          // relief width
btn_h = 4;          // relief height off the PCB
btn_relief = 0.7;   // relief depth into the wall
btn_z = 1.4;        // MEASURE: actuator's centre above the USB-side surface
btn_out = 0.7;      // MEASURE: actuator's tip past the PCB's long edge. Measured as under 0.7, so this is
                    // the worst case for nub_gap; a smaller overhang just means more travel
btn_act = [1.6, 1.2]; // actuator's size along the board and off it, for the clash check

/* [Button flexures (front half)] */
btn_flex = true;    // a springy arm in each side wall that presses its button; false leaves the walls plain.
                    // The back half is the same either way.
flex_t = 1.0;       // arm thickness
flex_h = 5.6;       // arm height off the split
flex_gap = 0.8;     // slot above the arm: its first layer bridges this, so it's wide enough that a
                    // little sag doesn't fuse it to the wall
flex_slit = 0.6;    // slot at the arm's free end
flex_tie = 0.6;     // breakaway tie across the slot at the free end, so the arm's first layer bridges
                    // from the root to it instead of hanging. Cut it after printing; 0 leaves it out
nub_gap = 0.3;      // nub to the actuator at rest: must be clear, or the button is held down
nub_w = 2.4;        // along the board
nub_h = 1.6;        // off the board, at its tip
dimple_d = 3.0;     // finger or pen-tip dimple on the outside, over the nub
dimple_depth = 0.3;

/* [Wall flange] */
ears = true;        // screw ears; false gives a plain back, for tape or Velcro
flange_w = 12;      // how far it sticks out each side
flange_t = 4;
flange_hole = 4.5;  // for 4 mm countersunk screws
flange_cs = 8.6;    // countersink diameter
flange_hole_inset = 9; // from each end

/* [Label] */
face_labels = true; // debossed name and LED icons; false leaves the face plain, for quick test prints.
                    // part = "inlay" gives the same shapes as a separate body, for a second colour
label = "MuteMe";
label_size = 7;
label_depth = 0.6;
label_font = "Oxanium:style=SemiBold"; // must be installed; OpenSCAD silently substitutes otherwise
btn_label_size = 3.4;  // (2.6 printed too small) BOOT and RESET, on the face by each flexure (only with btn_flex)
btn_label_font = "Oxanium:style=Bold"; // bold, so the strokes survive a 0.4 mm nozzle at this size
btn_label_inset = 0.6; // from the cavity's edge, keeping clear of the face's chamfer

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

pins_x = pcb_x0 + hole_x0 + hole_dx;        // PoE header pins, in line with the second hole column
pins_y0 = pcb_cy - poe_pins_w / 2 - poe_pins_clr;
pins_w = poe_pins_w + 2 * poe_pins_clr;
// the lip stops at the second column's standoffs, leaving the wall from there to the connector end
// free for the button flexures
lip_gap_x0 = pins_x - standoff_d / 2 - key_fit;
key_x0 = pcb_x0 + hole_x0 + standoff_d / 2 + key_fit; // the lip's other end, at the far standoffs

// button flexures: each arm is rooted near the connector end and free at the standoff block, and
// bends along the layers
btn_cx = pcb_x0 + btn_x;
btn_cz = usb_face + btn_z;
btn_tip = pcb_y0 - btn_out;                     // y of the actuator's tip (y = 0 side)
flex_x0 = pins_x + standoff_d / 2 + flex_slit;  // arm's free end
flex_x1 = inner_l + wall - corner_r - 0.5;      // arm's root, short of the outer corner's curve
flex_top = flex_h + flex_gap;                   // top of the slot and the opening behind the arm
nub_y0 = -wall + flex_t;
nub_y1 = btn_tip - nub_gap;
nub_z0 = max(btn_cz - nub_h / 2, usb_face + 0.2); // stays above the PCB, so over-pressing can't catch it
nub_z1 = btn_cz + nub_h / 2;

holes = [for (dx = [0, hole_dx], dy = [0, hole_dy])
    [pcb_x0 + hole_x0 + dx, pcb_y0 + (pcb_w - hole_dy) / 2 + dy]];
leds = [["ACT",  [pcb_x0 + led_x, pcb_cy + led_pitch / 2]],
        ["LINK", [pcb_x0 + led_x, pcb_cy - led_pitch / 2]],
        ["STATUS", [pcb_x0 + ws_x, pcb_y0 + ws_y]]];  // WS2812, driven by the firmware

// port windows: RJ45 below the split, USB plug moulding above it
usb_cz = usb_face + usb_h / 2;
port_z0 = -(rj45_h + rj45_clr);
port_z1 = usb_cz + usb_plug_h / 2 + usb_plug_clr;
rj45_win_w = rj45_w + 2 * rj45_clr; // back half: the pocket
// and the window through the wall: as wide as the USB recess, so the two openings and their
// chamfers meet flush at the split
rj45_ap_w = usb_plug_w + 2 * usb_plug_clr;
rj45_ap_z0 = -rj45_h + rj45_frame;

assert(port_z1 < face_in, "USB plug moulding doesn't fit under the face: raise usb_side_h");
assert(poe_gap + poe_t < poe_top, "PoE module is deeper than the cavity: raise poe_top");
assert(lip_t + lip_fit + standoff_r < wall, "socket-end standoffs poke through the wall");
assert(rj45_w - rj45_ap_w >= 1.2, "RJ45 window too wide to hide the connector's edges: narrow the USB recess");
assert(rj45_proud < conn_clr + rj45_pocket, "RJ45 stands prouder than its pocket: deepen rj45_pocket");
assert(wall - lip_t - lip_fit - bead >= 0.8, "wall too thin outside the groove");

assert(usb_side_h + face_t - pilot_depth >= 1.2, "screw pilots too close to the front face");

assert(nub_gap > 0, "the nubs would hold the buttons down");
assert(nub_y1 - nub_y0 >= 0.4, "nub too short: the actuators come out past the arms");
assert(btn_cx - nub_w / 2 > flex_x0 + 1 && btn_cx + nub_w / 2 < flex_x1 - 1, "button isn't within its flexure arm");
assert(nub_z1 + nub_y1 - nub_y0 <= flex_h - 0.1, "nub's sloped top reaches the arm's top: raise flex_h");
assert(flex_top <= face_in - 0.8, "flexure opening too close to the front face: lower flex_h");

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

// the USB plug's moulding, which has to sink into the wall to reach the socket
module usb_shape(clr, x0, len) {
    w = usb_plug_w + 2 * clr;
    h = usb_plug_h + 2 * clr;
    translate([x0, port_cy - w / 2, usb_cz - h / 2]) rotate([90, 0, 90])
        linear_extrude(len) rrect2d([w, h], usb_plug_r);
}

// the USB-C receptacle
module usb_socket(clr, x0, len) {
    w = usb_w + 2 * clr;
    h = usb_h + 2 * clr;
    translate([x0, port_cy - w / 2, usb_cz - h / 2]) rotate([90, 0, 90])
        linear_extrude(len) rrect2d([w, h], h / 2);
}

// 45-degree chamfer round a port opening's outside edge. profile is the opening's (convex) outline
// in the end wall's plane, as (y, z).
module port_chamfer() {
    x = inner_l + wall;
    // The opening itself must be cut from the same outline with yz_extrude, so the chamfer meets
    // its walls at exactly the same vertices: built another way they differ by float noise, which
    // a slicer welds into sliver faces and reports as non-manifold.
    hull() {
        yz_extrude(x - port_chamfer, x - port_chamfer + eps) children();
        // (the outer outline sits beyond the end face, so the chamfer crosses it rather than
        // putting vertices on it)
        yz_extrude(x + 0.5, x + 1.5) offset(delta = port_chamfer + 0.5) children();
    }
}

module rj45_profile() { translate([port_cy - rj45_ap_w / 2, rj45_ap_z0]) square([rj45_ap_w, lip_h + 1 - rj45_ap_z0]); }

// the USB plug recess's outline, which runs straight on to the split
module usb_profile() {
    w = usb_plug_w + 2 * usb_plug_clr;
    h = usb_plug_h + 2 * usb_plug_clr;
    translate([port_cy - w / 2, usb_cz - h / 2]) rrect2d([w, h], usb_plug_r);
    translate([port_cy - w / 2, -1]) square([w, usb_cz + 1]);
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
        // gaps at the far corners, for the first column's standoffs
        both_sides() translate([-wall - 1, -wall - 1, 0])
            cube([wall + 1 + key_x0, wall + 1 + holes[0].y + standoff_d / 2 + 0.5, lip_h + 1]);
        // lead-ins on the ends that fit between the standoff blocks
        for (x = [key_x0, lip_gap_x0]) both_sides() translate([x, -wall - 1, lip_h])
            rotate([-90, 0, 0]) linear_extrude(wall + 1.5)
                polygon([[-key_lead, -eps], [key_lead, -eps], [0, key_lead]]);
        // none from the second column's standoffs on, where the button flexures are
        translate([lip_gap_x0, -wall - 1, 0]) cube([inner_l + 2 * wall - lip_gap_x0, inner_w + 2 * wall + 2, lip_h + 1]);
    }
}

// matching recess in the front half
module lip_recess() {
    intersection() {
        union() {
            translate([0, 0, -eps]) linear_extrude(lip_h + 0.2) offset(delta = lip_t + lip_fit) inner2d();
            translate([0, 0, groove_lift]) bead_solid(lip_t + lip_fit, bead);
        }
        translate([-wall - 1, -wall - 1, -1]) cube([inner_l + wall + 1.2, inner_w + 2 * wall + 2, lip_h + 2]);
    }
    translate([-wall - 1, (inner_w - pry_w) / 2, -eps]) cube([wall + 1 - lip_t - lip_fit, pry_w, pry_h]);
}

// ---- Back half (against the wall, RJ45 side) ----
// Posts up from the floor to the PoE module's antenna end, each joined to the side wall, with a
// tapered peg that goes into the module's hole.
module poe_pegs() {
    z0 = -back_depth + floor_t - eps;
    z1 = -(poe_gap + poe_t + peg_gap);
    y = pcb_y0 + (pcb_w - hole_dy) / 2;
    both_sides() translate([pins_x - peg_dx, y, 0]) {
        translate([0, 0, z0]) cylinder(d = peg_post_d, h = z1 - z0);
        translate([-peg_post_d / 2, -y - 0.5, z0]) cube([peg_post_d, y + 0.5, z1 - z0]);
        translate([0, 0, z1 - eps]) cylinder(d = peg_d, h = peg_gap + poe_t * 0.5);
        translate([0, 0, z1 + peg_gap + poe_t * 0.5 - 2 * eps]) cylinder(d1 = peg_d, d2 = peg_d - 0.5, h = poe_t * 0.5);
    }
}

module back() {
    back_shell();
    poe_pegs();
}

module back_shell() {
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
        // the connector stops at about the wall's inner face, in a shallow pocket, and the window
        // through the wall is smaller than its face
        translate([inner_l - 1, port_cy - rj45_win_w / 2, port_z0]) cube([1 + rj45_pocket, rj45_win_w, lip_h + 1 - port_z0]);
        yz_extrude(inner_l - 1, inner_l + wall + 1) rj45_profile();
        port_chamfer() rj45_profile();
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
                    for (h = holes) if (h.x < pins_x - eps)
                        translate([h.x, h.y, usb_face]) cylinder(d = standoff_d, h = usb_side_h + eps);
                    for (l = leds) translate([l[1].x, l[1].y, usb_face + led_h + pipe_gap])
                        cylinder(d = pipe_d + 2.0, h = face_in - usb_face - led_h - pipe_gap + eps);
                }
                translate([flex_clr, flex_clr, 0]) cube([inner_l, inner_w - 2 * flex_clr, face_in + 1]);
            }
            // the standoffs run into the walls, where the lip has gaps for them: the first column's
            // into the far corners, the second's into the long sides
            // (they fill the bead's groove too, so they're solid right out to the case's skin)
            intersection() {
                linear_extrude(face_in + 1) outer2d();
                both_sides() translate([-wall, -wall, usb_face]) {
                    cube([wall + holes[0].x + standoff_d / 2, wall + holes[0].y, usb_side_h + eps]);
                    cube([wall + holes[0].x, wall + holes[0].y + standoff_d / 2, usb_side_h + eps]);
                }
            }
            // (their inner faces are flat, to clear the PoE header's pins; their other rounded end is
            // buried in the wall)
            both_sides() translate([pins_x - standoff_d / 2, -lip_t - lip_fit - standoff_r, usb_face])
                linear_extrude(usb_side_h + eps)
                    rrect2d([standoff_d, lip_t + lip_fit + standoff_r + pins_y0], standoff_r);
        }
        // PoE header pins, which come close to the STATUS light pipe guide
        // (a hair wider than the gap between the standoff blocks, so it doesn't share their faces)
        translate([pins_x - 1.6, pins_y0 - 0.05, usb_face - 1]) cube([3.2, pins_w + 0.1, poe_pins_h + 1.6]);
        // relief for the BOOT/RESET buttons, which overhang the board's edges
        both_sides() translate([pcb_x0 + btn_x - btn_w / 2, -btn_relief, -eps])
            cube([btn_w, btn_relief + eps, usb_face + btn_h]);
        // M2 pilots for the board screws
        for (h = holes) translate([h.x, h.y, usb_face - 1]) cylinder(d = m2_pilot, h = pilot_depth + 1);
        // light pipe bores
        for (l = leds) translate([l[1].x, l[1].y, 0]) cylinder(d = pipe_d + pipe_fit, h = front_h + 1);
        // port window, USB part
        // a recess for the plug's moulding, with a slot for the socket through the skin at the bottom
        yz_extrude(inner_l + usb_skin, inner_l + wall + 1) usb_profile();
        usb_socket(usb_clr, inner_l - 1, wall + 2);
        // the recess (its outline) and the slot both run straight on to the split, so nothing
        // overhangs or bridges when printed face down
        translate([inner_l - 1, port_cy - usb_w / 2 - usb_clr, -1]) cube([wall + 2, usb_w + 2 * usb_clr, usb_cz + 1]);
        port_chamfer() usb_profile();
        if (face_labels) face_text();
        if (btn_flex) both_sides() flex_cut();
    }
    if (btn_flex) both_sides() flex_arm();
}

// ---- Button flexures (y = 0 side) ----
// The wall is cut away from the standoff block to near the connector end, below flex_top, and an
// arm put back in its outer skin. The arm is rooted at the connector end and has a nub on its
// inside that meets the button's actuator.
module yz_extrude(x0, x1) {
    translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0) children();
}

module flex_cut() {
    translate([flex_x0 - flex_slit - eps, -wall - 1, -1]) cube([flex_x1 - flex_x0 + flex_slit + eps, wall + 1 + eps, flex_top + 1]);
}

module flex_arm() {
    r = (dimple_d * dimple_d / 4 + dimple_depth * dimple_depth) / (2 * dimple_depth);
    difference() {
        union() {
            yz_extrude(flex_x0, flex_x1 + eps)
                translate([-wall, 0]) square([flex_t, flex_h]);
            // breakaway tie: a post across the slot from the wall to the arm's free end (set in from
            // the outside face, so it doesn't share it)
            if (flex_tie > 0) translate([flex_x0, -wall + 0.2, flex_h - eps]) cube([flex_tie, flex_t - 0.2, flex_gap + 2 * eps]);
            // nub, its top sloped at 45 degrees
            yz_extrude(btn_cx - nub_w / 2, btn_cx + nub_w / 2)
                polygon([[nub_y0 - eps, nub_z0], [nub_y1, nub_z0], [nub_y1, nub_z1],
                         [nub_y0 - eps, nub_z1 + nub_y1 - nub_y0 + eps]]);
            // the lip no longer runs here, so its recess is filled to make a solid root (kept inside
            // the outer skin, so it doesn't run along the corner's curve)
            intersection() {
                linear_extrude(lip_h + 0.2 + eps) offset(delta = -0.3) outer2d();
                translate([flex_x1, -wall - 1, 0]) cube([inner_l + 0.2 - flex_x1, wall + 1, lip_h + 0.2 + eps]);
            }
        }
        // dimple over the nub
        translate([btn_cx, -wall - r + dimple_depth, btn_cz]) sphere(r = r, $fn = 64);
    }
}

// the BOOT/RESET actuators, for the clash check
module buttons_solid() {
    both_sides() translate([btn_cx - btn_act.x / 2, btn_tip, btn_cz - btn_act.y / 2])
        cube([btn_act.x, pcb_y0 + 1 - btn_tip, btn_act.y]);
}

// ---- Face artwork: name and LED icons, seen from the front ----
module stroke(points) {
    for (i = [0 : len(points) - 2])
        hull() for (p = [points[i], points[i + 1]]) translate(p) circle(d = icon_stroke, $fn = 16);
}

// a warning: the W5500 drives the LINK LED active-low, so it lights when there is no link
module icon_link() {
    s = icon_size / 2;
    stroke([[0, s - icon_stroke / 2], [0, 0]]); // leaves 0.5 mm to the dot, enough to print apart
    translate([0, -s + icon_stroke * 0.6]) circle(d = icon_stroke * 1.2, $fn = 24);
}

// heartbeat, as on the Plum case
module icon_status() {
    s = icon_size / 2;
    stroke([[-s, 0], [-s * 0.4, 0], [-s * 0.15, s * 0.8], [s * 0.2, -s * 0.8], [s * 0.45, 0], [s, 0]]);
}

// traffic: an arrow up and an arrow down
module icon_act() {
    s = icon_size / 2;
    for (m = [0, 1]) mirror([m, 0]) mirror([0, m]) translate([-s * 0.42, 0]) {
        stroke([[0, -s], [0, s * 0.9]]);
        stroke([[-s * 0.42, s * 0.42], [0, s * 0.9], [s * 0.42, s * 0.42]]);
    }
}

module face_art2d() {
    if (label != "")
        translate([inner_l * 0.36, inner_w / 2])
            text(label, size = label_size, font = label_font, halign = "center", valign = "center");
    // each icon inboard of its pipe, towards the centreline, so the long edges are left to the
    // button labels
    d = (pipe_d + pipe_fit) / 2 + icon_gap + icon_size / 2;
    for (l = leds) {
        off = [0, l[1].y > pcb_cy ? -d : d];
        translate(l[1] + off) {
            if (l[0] == "ACT") icon_act();
            else if (l[0] == "LINK") icon_link();
            else icon_status();
        }
    }
    // the buttons, over their flexures (BOOT is on the ACT side)
    if (btn_flex) {
        translate([btn_cx, btn_label_inset])
            text("RESET", size = btn_label_size, font = btn_label_font, halign = "center", valign = "bottom");
        translate([btn_cx, inner_w - btn_label_inset])
            text("BOOT", size = btn_label_size, font = btn_label_font, halign = "center", valign = "top");
    }
}

module face_text() {
    translate([0, 0, front_h - label_depth]) linear_extrude(label_depth + 1) face_art2d();
}

module face_inlay() {
    // (the intersection makes OpenSCAD check it as a solid, like the other parts)
    intersection() {
        translate([0, 0, front_h - label_depth]) linear_extrude(label_depth) face_art2d();
        translate([-wall, -wall, 0]) cube([outer_l, outer_w, front_h]);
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

// ---- Spacer ----
// U-shaped: a post at each socket-end hole, joined by a cross-piece on the far-end side of the PoE
// header. Origin midway between the holes, cross-piece towards -X. It fits either way up.
module spacer() {
    difference() {
        union() {
            for (m = [0, 1]) mirror([0, m, 0]) linear_extrude(spacer_h) difference() {
                translate([0, hole_dy / 2]) circle(d = spacer_d);
                translate([-spacer_d, 0]) square([2 * spacer_d, hole_dy / 2 - spacer_open]);
            }
            translate([-spacer_web_x - spacer_web_t, -hole_dy / 2, 0])
                cube([spacer_web_t, hole_dy, spacer_h - spacer_web_gap]);
        }
        for (s = [-1, 1]) translate([0, s * hole_dy / 2, -1]) cylinder(d = spacer_bore, h = spacer_h + 2);
    }
}

module spacer_fitted() { translate([pins_x, pcb_cy, -spacer_h]) spacer(); }

// the PoE module's PCB with its antenna-end holes, for the clash check
module poe_pcb_solid() {
    difference() {
        translate([pins_x - peg_dx - 2, pcb_y0, -(poe_gap + poe_t)]) cube([peg_dx + 4, pcb_w, poe_t]);
        for (s = [-1, 1]) translate([pins_x - peg_dx, pcb_cy + s * hole_dy / 2, -poe_top]) cylinder(d = 1.8, h = poe_top);
    }
}

// the PoE header's pins and the USB plug's moulding, for the clash check
module pins_solid() {
    translate([pins_x - 1.3, pcb_cy - poe_pins_w / 2, usb_face]) cube([2.6, poe_pins_w, poe_pins_h]);
}
module plug_solid() {
    usb_shape(0, inner_l + usb_skin + 0.1, wall + 5);
    usb_socket(0, inner_l - 1, 2); // the socket, as if it overhung the PCB
}

// the RJ45 body, for the clash check
module rj45_solid() {
    translate([pcb_x0 + pcb_l - 21, port_cy - rj45_w / 2, -rj45_h]) cube([21 + rj45_proud, rj45_w, rj45_h]);
}

// ---- Board stand-in, for the assembly view only ----
module board_dummy() {
    color("darkgreen") translate([pcb_x0, pcb_y0, 0]) cube([pcb_l, pcb_w, pcb_t]);
    color("silver") rj45_solid();
    color("silver") translate([pcb_x0 + pcb_l - 7.5, port_cy - 4.5, usb_face]) cube([7.5, 9, usb_h]);
    for (l = leds) color("yellow") translate([l[1].x - 0.8, l[1].y - 0.5, usb_face]) cube([1.6, 1, led_h]);
    color("black") buttons_solid();
    color("white") spacer_fitted();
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
} else if (part == "inlay") {
    // Fills the deboss exactly: load it with the front half as one object, in a second colour.
    translate([0, 0, front_h]) rotate([180, 0, 0]) face_inlay();
} else if (part == "print") {
    translate([0, 0, back_depth]) back();
    translate([0, outer_w * 2 + flange_w * 2 + 10, front_h]) rotate([180, 0, 0]) front();
} else if (part == "spacer") {
    spacer();
} else if (part == "pull") {
    // Front half pulled 0.4 mm off: the bead must be in its way, so this must NOT be empty.
    intersection() { back(); translate([0, 0, 0.4]) front(); }
} else if (part == "slide") {
    // Front half slid 0.3 mm lengthways: the back must be in its way, so this must NOT be empty.
    intersection() { back(); translate([slide, 0, 0.02]) front(); }
} else if (part == "clash") {
    // Anything rendered here is an overlap in the assembled case: must be empty. Faces that
    // are meant to touch (the halves at the split, the board on its standoffs) are separated
    // by a hair so that only real overlaps show.
    intersection() { back(); translate([0, 0, 0.02]) front(); }
    intersection() { back(); translate([0, 0, 0.01]) pcb_solid(); }
    intersection() { back(); nuts_solid(); }
    intersection() { back(); poe_pcb_solid(); }
    intersection() { back(); translate([0, 0, -0.01]) spacer_fitted(); }
    intersection() { union() { back(); front(); } union() { pins_solid(); plug_solid(); } }
    intersection() { translate([0, 0, 0.02]) front(); translate([0, 0, 0.01]) pcb_solid(); }
    intersection() { translate([0, 0, 0.02]) front(); buttons_solid(); }
    intersection() { back(); translate([0, 0, -0.01]) rj45_solid(); }
} else {
    color("dimgrey") back();
    board_dummy();
    color("slategrey", 0.5) translate([0, 0, explode]) front();
}
