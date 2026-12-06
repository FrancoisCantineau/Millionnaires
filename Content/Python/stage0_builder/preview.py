"""Top views of the stage 0 layout, one PNG per deck (outside the editor: python -m stage0_builder.preview OUTDIR)."""
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

from . import layout  # noqa: E402

COL = {"wall": "#333333", "railing": "#2a8f2a", "glass": "#2a7fd8", "frame": "#d87f2a"}


def draw(L, deck, path):
    z0 = layout.DECK_Z[deck]
    fig, ax = plt.subplots(figsize=(22, 14), dpi=90)
    for r in L.built():
        if not (r.z0 <= z0 + 10 < r.z1):
            continue
        same = r.deck == deck or r in L.extras and abs(r.z0 - z0) < 1
        for poly in r.polys:
            xs = [p[0] / 100 for p in poly] + [poly[0][0] / 100]
            ys = [p[1] / 100 for p in poly] + [poly[0][1] / 100]
            ax.fill(xs, ys, color="#f2d9a0" if r in L.extras else ("#dde6f0" if same else "#eeeeee"), lw=0)
        if r not in L.extras:
            c = r.center()
            ax.text(c[0] / 100, c[1] / 100, r.id if same else "(%s)" % r.id, fontsize=7, ha="center", va="center",
                    color="k" if same else "#888888")
    for w in L.walls:
        if not (w["z0"] <= z0 + 120 < w["z1"]):
            continue
        ax.plot([w["a"][0] / 100, w["b"][0] / 100], [w["a"][1] / 100, w["b"][1] / 100], color=COL[w["kind"]], lw=1.6)
    for d in L.doors:
        if abs(d["z"] - z0) > 1:
            continue
        ax.plot(d["p"][0] / 100, d["p"][1] / 100, marker="s", color="red" if d["locked"] else "orange", ms=6)
    for s in L.stairs:
        if s["z0"] <= z0 + 1 < s["z1"] or abs(s["z0"] - z0) < 1:
            ax.plot([s["x"] / 100] * 2, [s["y0"] / 100, s["y1"] / 100], color="purple", lw=3)
    ax.set_aspect("equal")
    ax.invert_yaxis()   # north (-Y) up
    ax.grid(True, lw=0.3)
    ax.set_title("deck %s (z %.0f cm) - north (-Y) up" % (deck, z0))
    fig.tight_layout()
    fig.savefig(path)
    plt.close(fig)


def main(out):
    os.makedirs(out, exist_ok=True)
    L = layout.build_layout()
    for dk in layout.DECK_ORDER:
        draw(L, dk, os.path.join(out, "deck_%s.png" % dk))
    print(L.report())


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
