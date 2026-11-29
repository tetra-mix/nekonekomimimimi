// ねこねこみみみみ vr2.1 モーター用リンク（スポンジ入り）
// vr2.0 の CableChane_Original をベースに、外寸はそのままでモーターの溝を広げ、
// モーターの周りと上下に厚さ 1mm 程度のスポンジを入れられるようにしたもの。PLA で印刷。
//
//   through_floor = true  : 床に穴を開け、モーター面を直接肌に当てる（推奨）
//                           モーターは周りのスポンジと、上の梁との間のスポンジで保持
//   through_floor = false : 床を残し、モーターをスポンジの上に載せる（従来に近い）
// 単位: mm

through_floor = true;
base_stl = "../vr2.0_CableChane_Original.stl";  // ベースにする vr2.0 リンク

motor_d = 10.0;          // 10mm コイン ERM
motor_t = 2.7;           // 1027 なら 2.7、1034 なら 3.4
sponge  = 1.0;           // スポンジの厚さ（周り・上・下 共通）
motor_protrude = 0.3;    // through_floor=true のとき、モーター面を底面より何 mm 出すか
floor_t = 0.8;           // through_floor=false のときに残す床の厚さ

beam_w = 6.0;            // モーターを上から押さえる梁（through_floor=true）
beam_t = 1.5;

center   = [14.3, -7.5]; // vr2.0 のモーター溝の中心
bottom_z = -1.0;         // リンク底面
channel_y = [-12.5, -2.5]; // 内側の溝（幅 10mm）

pocket_d = motor_d + 2 * sponge;
motor_bottom_z = through_floor ? bottom_z - motor_protrude : bottom_z + floor_t + sponge;
motor_top_z    = motor_bottom_z + motor_t;
pocket_bottom  = through_floor ? bottom_z - 0.1 : bottom_z + floor_t;
pocket_top     = motor_top_z + sponge;     // through_floor=true ではここが梁の下面

echo(str("ポケット径 ", pocket_d, " mm, 側壁の残り ", 2.5 - sponge, " mm"));
echo(str("モーター上面 Z=", motor_top_z, ", スポンジ上面 Z=", pocket_top));

$fn = 96;

module sponge_link() {
  difference() {
    import(base_stl, convexity = 6);
    translate([center[0], center[1], pocket_bottom])
      cylinder(d = pocket_d, h = (through_floor ? pocket_top : pocket_top + 3) - pocket_bottom);
  }
  if (through_floor)
    translate([center[0] - beam_w / 2, channel_y[0] - 0.01, pocket_top])
      cube([beam_w, channel_y[1] - channel_y[0] + 0.02, beam_t]);
}

show = true;            // 他のファイルから include するとき false にする
if (show) sponge_link();
