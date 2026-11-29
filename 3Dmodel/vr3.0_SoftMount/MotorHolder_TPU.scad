// 振動モーター用 TPU ソフトマウント（TPU 95A で印刷）
// 造形向き: このまま（頭側 = Z0 をベッドに置く）。サポート不要。
// モーターは頭側から圧入し、リード線は切り欠きから上へ出してリンクの穴に通す。
include <params.scad>
$fn = 64;

echo(str("横方向ばね定数 ≒ ", round(k_total), " N/m（目標 500 以下）"));
echo(str("リンク下への出っ張り ", holder_h, " mm ＋ モーター ", motor_protrude, " mm"));
echo(str("カップ背面とリンクのすき間 ", gap_back, " mm"));
assert(gap_back >= 1.0, "カップ背面がリンクに近すぎます（pillar_len を伸ばす）");
assert(norm(pillar_off) - pillar_d / 2 > cup_od / 2 + 0.8, "柱がカップに近すぎます");

module motor_holder() {
  pillars = [for (sx = [-1, 1], sy = [-1, 1]) [sx * pillar_off[0], sy * pillar_off[1]]];

  difference() {
    union() {
      // カップ
      cylinder(d = cup_od, h = cup_h);
      // 腕と柱
      for (p = pillars) {
        hull() {
          cylinder(d = arm_w, h = arm_t);
          translate(p) cylinder(d = arm_w, h = arm_t);
        }
        translate(p) {
          cylinder(d = pillar_base_d, h = arm_t);
          cylinder(d = pillar_d, h = pillar_top_z + 0.01);
          translate([0, 0, pillar_top_z]) cylinder(d = pad_d, h = pad_t);
          translate([0, 0, pillar_top_z + pad_t]) {
            cylinder(d = pin_d, h = pin_len - 0.4);
            translate([0, 0, pin_len - 0.4]) cylinder(d1 = pin_d, d2 = pin_d - 0.4, h = 0.4);
          }
        }
      }
    }
    // モーターの収まる穴（頭側から）
    translate([0, 0, -1]) cylinder(d = cup_id, h = cup_h - lip_t + 1);
    // 背面リップの開口
    cylinder(d = cup_id - 2 * lip_w, h = cup_h + 1);
    // リード線の切り欠き（+X 側、柱と柱の間）
    translate([0, -wire_notch_w / 2, cup_h - lip_t - 1.2]) cube([cup_od, wire_notch_w, 5]);
  }
}

motor_holder();
