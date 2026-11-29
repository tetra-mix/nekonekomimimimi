// ===== ねこねこみみみみ vr3.0 ソフトマウント 共通パラメータ =====
// 単位: mm

// --- 振動モーター（10mm コイン ERM。1027 なら厚さ 2.7、1034 なら 3.4） ---
motor_d = 10.0;
motor_t = 2.7;
motor_protrude = 0.3;   // モーター面をカップより何 mm 頭側へ出すか（直接肌に当てる）

// --- カップ（モーターを保持する輪） ---
cup_fit  = -0.1;        // 内径 = motor_d + cup_fit（TPU なので少しきつめで圧入）
cup_wall = 1.0;
lip_w    = 0.8;         // 背面側の抜け止めリップの張り出し
lip_t    = 0.6;
wire_notch_w = 2.0;     // リード線を出す切り欠き

// --- 柱（ばね）。ここで硬さが決まる ---
pillar_d   = 0.8;       // 太くすると急激に硬くなる（d^4）
pillar_len = 4.0;       // 長くすると急激に柔らかくなる（1/L^3）
pillar_off = [4.3, 6.3]; // 中心から柱までの X/Y オフセット（4 本、ブリッジの四隅）
tpu_E_MPa  = 26;        // TPU 95A の引張弾性率の目安（銘柄で 12〜50）

// --- 底面の腕・柱の台座 ---
arm_t = 1.0;            // 腕の厚さ（造形の 1 層目側 = 頭側）
arm_w = 1.6;
pillar_base_d = 2.0;

// --- リンクへの取り付けピン ---
pad_d   = 2.2;
pad_t   = 0.6;
pin_d   = 1.2;         // 位置決め兼圧入ピン（パッドは接着も推奨）
pin_len = 1.4;
pin_hole_d     = 1.3;   // リンク側の穴（PLA）。ブリッジ（厚さ 2mm）内に収まる
pin_hole_depth = 1.7;

// --- リンク側 ---
link_center = [14.35, -7.5];  // vr2.0 リンク底板（ブリッジ: X 9.2〜19.5, Y -15〜0, Z -1〜1）の中心
link_bottom_z = -1.0;         // ブリッジ下面の Z
wire_slot = [4.0, 3.0];       // ブリッジに開けるリード線用の穴

// ===== 派生値 =====
cup_id = motor_d + cup_fit;
cup_od = cup_id + 2 * cup_wall;
cup_h  = motor_t - motor_protrude + lip_t;
pillar_top_z = arm_t + pillar_len;
holder_h = pillar_top_z + pad_t;          // ピン根元までの高さ（リンク下に出っ張る量）
gap_back = pillar_top_z - cup_h;          // カップ背面とリンクのすき間

pillar_I = PI * pow(pillar_d, 4) / 64;                     // mm^4
k_one    = 12 * tpu_E_MPa * 1e6 * pillar_I * 1e-12 / pow(pillar_len * 1e-3, 3);
k_total  = 4 * k_one;                                      // N/m（横方向、両端固定ガイド）
