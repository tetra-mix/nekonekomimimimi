// 組み立て確認用（印刷しない）
include <params.scad>
use <MotorHolder_TPU.scad>
use <CableChane_SoftMount.scad>
$fn = 48;
color("#555") soft_mount_link();
color("#e8a33d") translate([link_center[0], link_center[1], link_bottom_z - holder_h]) motor_holder();
color("#9aa") translate([link_center[0], link_center[1], link_bottom_z - holder_h - motor_protrude])
  cylinder(d = motor_d, h = motor_t);
