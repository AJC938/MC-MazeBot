// Parametric two-wheel MazeBot chassis, dimensions in millimetres.
// Open in OpenSCAD; render (F6) then export STL for printing.
$fn = 48;

plate_length = 125;
plate_width = 90;
plate_thickness = 3.2;
corner_radius = 8;
mount_hole_d = 3.2;
motor_hole_spacing = 24;
sensor_bar_width = 54;

module rounded_plate(l, w, h, r) {
    hull() {
        for (x=[-l/2+r,l/2-r], y=[-w/2+r,w/2-r])
            translate([x,y,0]) cylinder(h=h, r=r);
    }
}

module chassis() {
    difference() {
        union() {
            rounded_plate(plate_length, plate_width, plate_thickness, corner_radius);
            // Raised battery tray rails
            for (y=[-24,24]) translate([-8,y,plate_thickness])
                cube([54,3,8], center=true);
        }
        // Four controller mounting holes
        for (x=[-28,28], y=[-30,30]) translate([x,y,-1])
            cylinder(h=plate_thickness+3, d=mount_hole_d);
        // Motor mounting slots near the rear (x positive)
        for (y=[-1,1], s=[-1,1]) translate([43,y*29+s*motor_hole_spacing/2,-1])
            hull() {
                translate([0,-3,0]) cylinder(h=plate_thickness+3,d=mount_hole_d);
                translate([0,3,0]) cylinder(h=plate_thickness+3,d=mount_hole_d);
            }
        // Sensor bar mounting holes at the front (x negative)
        for (y=[-sensor_bar_width/2,sensor_bar_width/2]) translate([-51,y,-1])
            cylinder(h=plate_thickness+3,d=mount_hole_d);
        // Cable and strap openings
        translate([5,0,-1]) cube([30,12,plate_thickness+3],center=true);
        for (y=[-34,34]) translate([-4,y,-1]) cylinder(h=plate_thickness+3,d=5);
    }
}

chassis();
