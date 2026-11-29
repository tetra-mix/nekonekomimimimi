// vr2.0 のケーブルチェーン（Original）に、ソフトマウント用のピン穴 4 つと
// リード線用の穴を開けたモーター用リンク（PLA で印刷、造形条件は従来どおり）
include <params.scad>
$fn = 48;

module soft_mount_link() {
  difference() {
    import("../vr2.0_CableChane_Original.stl", convexity = 6);
    for (sx = [-1, 1], sy = [-1, 1])
      translate([link_center[0] + sx * pillar_off[0], link_center[1] + sy * pillar_off[1], link_bottom_z - 0.01])
        cylinder(d = pin_hole_d, h = pin_hole_depth);
    translate([link_center[0], link_center[1], 0])
      cube([wire_slot[0], wire_slot[1], 10], center = true);
  }
}

soft_mount_link();
