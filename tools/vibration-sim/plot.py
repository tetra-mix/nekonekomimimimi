import numpy as np, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager as fm
import chain_sim as cs
fm.fontManager.addfont("/usr/share/fonts/opentype/ipafont-gothic/ipagp.ttf")
plt.rcParams.update({"font.family": "IPAPGothic", "axes.spines.top": False, "axes.spines.right": False,
                     "axes.edgecolor": "#999", "axes.labelcolor": "#191919", "xtick.color": "#666", "ytick.color": "#666"})
BLUE, ORANGE = "#257de0", "#f47230"

# 感度: 頭皮パラメータを 1/3〜3倍
def run(scale):
    k0, c0 = cs.K_SKIN, cs.C_SKIN
    cs.K_SKIN, cs.C_SKIN = k0 * scale, c0 * scale
    r = {n: cs.crosstalk_db(cs.model_for(s), cs.F_ERM)[0] for n, s in cs.SCENARIOS.items()}
    cs.K_SKIN, cs.C_SKIN = k0, c0
    return r
mid, lo, hi = run(1), run(1/3), run(3)
for n in mid: print(f"{n:28s} {mid[n]:6.1f} dB  (頭皮1/3倍 {lo[n]:6.1f}, 3倍 {hi[n]:6.1f})")

fig, ax = plt.subplots(figsize=(8, 3.8), dpi=150)
names = list(mid)[::-1]
v = [mid[n] for n in names]
lo_ = [min(lo[n], hi[n], mid[n]) for n in names]; hi_ = [max(lo[n], hi[n], mid[n]) for n in names]
ax.barh(names, v, color=BLUE, height=0.55)
ax.errorbar(v, names, xerr=[np.subtract(v, lo_), np.subtract(hi_, v)], fmt="none", ecolor="#666", capsize=3, lw=1)
for y, x in enumerate(v):
    if x < -8:
        ax.text(-1, y, f"{x:.0f} dB", va="center", ha="right", color="white", fontsize=9)
    elif x < 0:
        ax.text(lo_[y] - 1, y, f"{x:.0f} dB", va="center", ha="right", color="#191919", fontsize=9)
    else:
        ax.text(x + 1.5, y, f"{x:.0f} dB", va="center", ha="left", color="#191919", fontsize=9)
ax.axvline(0, color="#999", lw=1)
ax.axvline(-10, color="#999", lw=1, ls=":")
ax.set_xlabel("隣のモーター位置への漏れ（dB, 低いほど分離できている。点線 -10dB ≒ 漏れ1/3）")
ax.set_title("真ん中のモーターを 200Hz で鳴らしたときの漏れ（ひげ = 頭皮の硬さ 1/3〜3倍）", fontsize=10, loc="left")
ax.grid(axis="x", color="#eee"); ax.set_axisbelow(True)
fig.tight_layout(); fig.savefig("crosstalk_by_option.png")

# 取付ばねの硬さスイープ
ks = np.logspace(1, 7, 200)
fig, ax = plt.subplots(figsize=(8, 4), dpi=150)
for joints, col, lab in ((["PLA"] * 7, BLUE, "チェーン PLA（今のまま）"),
                         (["PLA"] * 3 + ["TPU"] * 4, ORANGE, "モーター間リンクを TPU")):
    y = [cs.crosstalk_db(cs.build(k, 0.3, joints, True), cs.F_ERM)[0] for k in ks]
    ax.semilogx(ks, y, color=col, lw=2, label=lab)
for k, t in ((150, "柔らかい\nウレタンスポンジ\n/TPUばね"), (2e3, "ポロン等の\n両面テープ"), (1e7, "固着\n（現状）")):
    ax.axvline(k, color="#bbb", lw=1, ls=":"); ax.text(k * 1.15, -55, t, fontsize=8, color="#666", va="bottom")
ax.set_xlabel("モーター取付部のばね定数 k_m [N/m]（左ほど柔らかい）")
ax.set_ylabel("隣への漏れ [dB]")
ax.set_title("モーターをどれくらい柔らかく保持すれば分離できるか（200Hz）", fontsize=10, loc="left")
ax.legend(frameon=False, loc="lower right"); ax.grid(color="#eee")
fig.tight_layout(); fig.savefig("crosstalk_vs_mount.png")
for k in (50, 150, 500, 2000, 1e4):
    print(k, round(cs.crosstalk_db(cs.build(k, 0.3, ["PLA"]*7, True), cs.F_ERM)[0], 1))
