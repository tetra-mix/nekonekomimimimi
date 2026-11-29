"""ねこねこみみみみ 振動クロストーク簡易シミュレーション（1次元 集中定数モデル）

片側の耳を想定:  [筐体]-L1-L2-[M1]-L3-[M2]-L4-[M3]
  L* = 空リンク, [M*] = モーター入りリンク（モーターは取付ばね k_m でリンクに保持）
  各リンクとモーターは頭皮（ばね＋ダンパ）に接触している。
モーター i を ERM の周波数で加振したとき、各モーター位置で頭皮に伝わる力を求め、
「隣のモーター位置に漏れる力 / 鳴らしたモーター位置の力」をクロストークとする。
"""
import numpy as np

# ---------------- パラメータ（根拠は README.md） ----------------
M_LINK = 1.5e-3      # リンク質量 [kg] (vr2.0 STL 体積 1.2cm3 x PLA 1.24g/cm3)
M_MOTOR = 1.0e-3     # 10mm コイン ERM [kg]
M_CASE = 18e-3       # 筐体+基板 [kg]
F_ERM = 200.0        # 3V コイン ERM 約 12000rpm -> 200Hz

K_PLA, ETA_PLA = 3e5, 0.03     # PLA リンク間結合（ピン関節）
K_TPU, ETA_TPU = 3e3, 0.15     # TPU 95A リンク（PLA の約 1/100 の剛性）
K_RIGID = 1e7                  # モーター固着（現状）
K_SKIN, C_SKIN = 500.0, 1.0    # 頭皮の接触ばね[N/m]・減衰[Ns/m]（指腹の文献値オーダ）
K_CASE, C_CASE = 3000.0, 1.0   # 筐体～カチューシャ～頭
LINK_CONTACT = 0.3             # 空リンク・リンク本体の頭皮接触の強さ（モーター面に対する比）

# 自由度: 0=筐体, 1..7=リンク(L1,L2,M1,L3,M2,L4,M3 の本体), 8..10=モーター1..3
LINKS = ["L1", "L2", "M1", "L3", "M2", "L4", "M3"]
MOTOR_LINK = {0: 3, 1: 5, 2: 7}   # モーター番号 -> リンク自由度


def build(k_mount, eta_mount, joint_kinds, motor_on_skin):
    """joint_kinds: 筐体-L1, L1-L2, ... の7箇所それぞれ 'PLA' か 'TPU'"""
    n = 11
    M = np.zeros(n)
    M[0] = M_CASE
    M[1:8] = M_LINK
    M[8:11] = M_MOTOR
    K = np.zeros((n, n), complex)
    C = np.zeros((n, n))

    def spring(a, b, k, eta=0.0, c=0.0):
        kk = k * (1 + 1j * eta)
        for (i, j, s) in ((a, a, 1), (b, b, 1), (a, b, -1), (b, a, -1)):
            if i is None or j is None:
                continue
            K[i, j] += s * kk
            C[i, j] += s * c

    def ground(a, k, c):
        K[a, a] += k
        C[a, a] += c

    for idx, kind in enumerate(joint_kinds):
        k, eta = (K_PLA, ETA_PLA) if kind == "PLA" else (K_TPU, ETA_TPU)
        spring(idx, idx + 1, k, eta)
    ground(0, K_CASE, C_CASE)
    for d in range(1, 8):
        ground(d, LINK_CONTACT * K_SKIN, LINK_CONTACT * C_SKIN)
    for m, d in MOTOR_LINK.items():
        spring(d, 8 + m, k_mount, eta_mount)
        if motor_on_skin:
            ground(8 + m, K_SKIN, C_SKIN)
    return M, K, C


def skin_force(model, f, drive):
    """モーター drive を単位力で加振 -> 各モーター位置で頭皮に入る力の振幅 (3要素)"""
    M, K, C = model
    w = 2 * np.pi * f
    A = K - w**2 * np.diag(M) + 1j * w * C
    F = np.zeros(len(M), complex)
    F[8 + drive] = 1.0
    x = np.linalg.solve(A, F)
    zs = K_SKIN + 1j * w * C_SKIN
    zl = LINK_CONTACT * zs
    out = []
    for m, d in MOTOR_LINK.items():
        # その位置の皮膚が受ける力 = モーター面 + リンク本体
        out.append(abs(zs * x[8 + m]) + abs(zl * x[d]))
    return np.array(out)


SCENARIOS = {
    "A 現状（PLA・モーター固着）": dict(k_mount=K_RIGID, eta_mount=0.0, joints=["PLA"] * 7),
    "B スポンジで浮かせる": dict(k_mount=150.0, eta_mount=0.3, joints=["PLA"] * 7),
    "C モーター間リンクをTPU": dict(k_mount=K_RIGID, eta_mount=0.0,
                              joints=["PLA", "PLA", "PLA", "TPU", "TPU", "TPU", "TPU"]),
    "D B + C": dict(k_mount=150.0, eta_mount=0.3,
                    joints=["PLA", "PLA", "PLA", "TPU", "TPU", "TPU", "TPU"]),
    "E チェーン全部TPU + スポンジ": dict(k_mount=150.0, eta_mount=0.3, joints=["TPU"] * 7),
}


def model_for(s):
    return build(s["k_mount"], s["eta_mount"], s["joints"], motor_on_skin=True)


def crosstalk_db(model, f, drive=1):
    F = skin_force(model, f, drive)
    others = [F[i] for i in range(3) if i != drive]
    return 20 * np.log10(max(others) / F[drive]), F


if __name__ == "__main__":
    base = skin_force(model_for(SCENARIOS["A 現状（PLA・モーター固着）"]), F_ERM, 1)[1]
    print(f"周波数 {F_ERM:.0f} Hz, 真ん中のモーター(M2)を鳴らした場合")
    for name, s in SCENARIOS.items():
        ct, F = crosstalk_db(model_for(s), F_ERM)
        print(f"{name:28s} 隣への漏れ {ct:6.1f} dB  (M1,M2,M3 = {F[0]/F[1]:.2f}, 1.00, {F[2]/F[1]:.2f})"
              f"  鳴らした所の強さ(現状比) {F[1]/base:.2f}")
