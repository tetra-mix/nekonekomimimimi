// ねこねこみみみみ vr2.1 モーター用リンク（スポンジ入り）
// vr2.0 の CableChane_Original をベースに、外寸はそのままでモーターの溝を広げ、
// モーターの周りと上に厚さ 1mm 程度のスポンジを入れられるようにしたもの。
//
//   floor_mode = "floating" : 床を「別部品の床板」にし、モーターと一緒にスポンジで浮かせる（推奨）
//                             床板はリンク底面と面一。床板とリンクは触れず、スポンジだけでつながる
//   floor_mode = "fixed"    : 床をリンクと一体のまま残し、モーターをスポンジの上に載せる
// part = "link" / "floor"   : 出力する部品（floor は floating のときだけ）
// 単位: mm

floor_mode = "floating";
part = "link";
base_stl = "../vr2.0_CableChane_Original.stl";  // ベースにする vr2.0 リンク

motor_d = 10.0;          // 10mm コイン ERM
motor_t = 2.7;           // 1027 なら 2.7、1034 なら 3.4
sponge  = 1.0;           // スポンジの厚さ
floor_t = 0.8;           // 床（床板）の厚さ
floor_d = motor_d + 0.4; // 浮かせる床板の直径（周りに約 0.8mm のスポンジが入る）

beam_w = 6.0;            // モーターを上から押さえる梁（floating のとき）
beam_t = 1.5;

center    = [14.3, -7.5];  // vr2.0 のモーター溝の中心
bottom_z  = -1.0;          // リンク底面（頭側）
channel_y = [-12.5, -2.5]; // 内側の溝（幅 10mm）

floating = floor_mode == "floating";
pocket_d = motor_d + 2 * sponge;
motor_bottom_z = bottom_z + floor_t + (floating ? 0 : sponge);
motor_top_z    = motor_bottom_z + motor_t;
pocket_bottom  = floating ? bottom_z - 0.1 : bottom_z + floor_t;
pocket_top     = motor_top_z + sponge;     // floating ではここが梁の下面

echo(str("ポケット径 ", pocket_d, " mm, 側壁の残り ", 2.5 - sponge, " mm"));
echo(str("モーター Z=", motor_bottom_z, "〜", motor_top_z, ", スポンジ上面 Z=", pocket_top));

$fn = 96;

module sponge_link() {
  difference() {
    import(base_stl, convexity = 6);
    translate([center[0], center[1], pocket_bottom])
      cylinder(d = pocket_d, h = (floating ? pocket_top : pocket_top + 3) - pocket_bottom);
  }
  if (floating)
    translate([center[0] - beam_w / 2, channel_y[0] - 0.01, pocket_top])
      cube([beam_w, channel_y[1] - channel_y[0] + 0.02, beam_t]);
}

// 浮かせる床板。頭側の面を下にして印刷。モーターは両面テープか接着剤で貼る
module floating_floor() {
  translate([center[0], center[1], bottom_z]) cylinder(d = floor_d, h = floor_t);
}

show = true;            // 他のファイルから include するとき false にする
if (show) {
  if (part == "floor") floating_floor();
  else sponge_link();
}
