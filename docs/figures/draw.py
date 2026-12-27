"""Draw the diagram of the README.

    python3 -B docs/figures/draw.py        writes docs/figures/*.svg, needs matplotlib
"""

from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle

OUT = Path(__file__).resolve().parent
WIDTH, HEIGHT = 846, 202  # pixels; GitHub shows a README 846 pixels wide

THEMES = {
    "light": dict(ink="#000000", fill="#ececec", paper="#ffffff", red="#a8383b"),
    "dark": dict(ink="#e6edf3", fill="#262c34", paper="#0d1117", red="#e08a8a"),
}


def system(theme):
    c = THEMES[theme]
    plt.rcParams.update({"font.family": "STIXGeneral", "font.size": 10, "text.color": c["ink"], "svg.fonttype": "path",
                         "svg.hashsalt": "ceratek-lathe-readme", "savefig.transparent": True})
    fig = plt.figure(figsize=(WIDTH / 100, HEIGHT / 100), dpi=100)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set(xlim=(0, WIDTH), ylim=(HEIGHT, 0))
    ax.axis("off")

    def box(x, y, w, text, h=44, edge="ink"):
        ax.add_patch(Rectangle((x, y - h / 2), w, h, fc=c["paper"], ec=c[edge], lw=.9 if edge == "ink" else 1.3, zorder=3))
        ax.text(x + w / 2, y, text, ha="center", va="center", zorder=4, linespacing=1.15)

    def label(x, y, text):
        ax.text(x, y, text, ha="center", va="center", fontsize=9.5, style="italic")

    def arrow(*points):
        """A line with right angles and a head at its end."""
        xs, ys = zip(*points)
        ax.plot(xs[:-1], ys[:-1], color=c["ink"], lw=.9, solid_joinstyle="miter", zorder=2)
        ax.annotate("", xy=points[-1], xytext=points[-2], zorder=5,
                    arrowprops=dict(arrowstyle="-|>", color=c["ink"], lw=.9, shrinkA=0, shrinkB=0, mutation_scale=8))

    ax.add_patch(Rectangle((170, 10), 330, 90, fc=c["fill"], ec="none", zorder=1))
    label(335, 113, "controller (ESP32)")
    box(1, 55, 104, "Touchscreen")
    box(186, 55, 112, "Screen module:\npages and job")
    box(388, 55, 96, "FluidNC:\nmotion control")
    box(572, 55, 92, "Three drivers\n(TMC2209)")
    box(722, 22, 123, "X: turns the tube", h=26)
    box(722, 55, 123, "Y: blade in and out", h=26)
    box(722, 88, 123, "Z: blade along tube", h=26)
    box(1, 170, 104, "12 V supply")
    box(186, 170, 112, "Red stop button", edge="red")
    box(380, 170, 112, "Three end stops")

    arrow((105, 46), (186, 46))
    label(145, 36, "taps")
    arrow((186, 64), (105, 64))
    label(145, 75, "pages")
    arrow((298, 46), (388, 46))
    label(343, 36, "G-code")
    arrow((388, 64), (298, 64))
    label(343, 75, "status")
    arrow((484, 55), (572, 55))
    label(536, 45, "steps")
    arrow((664, 55), (722, 55))
    arrow((693, 55), (693, 22), (722, 22))
    arrow((693, 55), (693, 88), (722, 88))
    arrow((105, 170), (186, 170))
    arrow((242, 148), (242, 100))
    label(222, 126, "power")
    arrow((436, 148), (436, 77))

    path = OUT / f"system-{theme}.svg"
    fig.savefig(path, metadata={"Date": None})
    lines = path.read_text(encoding="utf-8").splitlines()
    path.write_text("".join(line.rstrip() + "\n" for line in lines), encoding="utf-8", newline="\n")
    plt.close(fig)


if __name__ == "__main__":
    for theme in THEMES:
        system(theme)
