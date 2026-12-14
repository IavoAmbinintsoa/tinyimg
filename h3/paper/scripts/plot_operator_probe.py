#!/usr/bin/env python3
"""Regenerate analytic plots and deterministic profiles from TinyIMG's shared operators."""
import csv
import math
import os
from pathlib import Path
import subprocess
import tempfile

PAPER = Path(__file__).resolve().parents[1]
ROOT = PAPER.parents[1]
FIGURES = PAPER / "figures"
FIGURES.mkdir(parents=True, exist_ok=True)
os.environ.setdefault("MPLCONFIGDIR", str(Path(tempfile.gettempdir()) / "mpl-h3-paper"))

COLORS = {"sobel": "#0072B2", "tropical": "#D55E00"}

def set_paper_font(plt):
    plt.rcParams.update({
        "font.family": "serif",
        "font.serif": ["Liberation Serif", "DejaVu Serif"],
        "mathtext.fontset": "stix",
        "pdf.fonttype": 42,
        "ps.fonttype": 42,
    })


def build_probe():
    with tempfile.TemporaryDirectory(prefix="h3-paper-probe-") as temp:
        executable = Path(temp) / "operator_probe"
        command = [
            "c++", "-std=c++17", "-O2",
            f"-I{ROOT / 'h3/include'}", f"-I{ROOT}",
            str(PAPER / "scripts/operator_probe.cpp"),
            str(ROOT / "h3/src/CoreOperators.cpp"),
            str(ROOT / "h3/src/Filters.cpp"),
            "-o", str(executable),
        ]
        subprocess.run(command, check=True)
        result = subprocess.run([str(executable)], check=True, text=True,
                                 capture_output=True)
        return list(csv.DictReader(result.stdout.splitlines()))


def save_figure(fig, stem, plt):
    for suffix in ("pdf", "svg", "png"):
        fig.savefig(FIGURES / f"{stem}.{suffix}",
                    dpi=300 if suffix == "png" else None)
    plt.close(fig)


def plot_step(rows):
    import matplotlib.pyplot as plt
    set_paper_font(plt)

    fig, axes = plt.subplots(1, 3, figsize=(10.4, 3.4), sharey=True,
                             constrained_layout=True)
    for ax, sigma in zip(axes, (1.0, 2.0, 4.0)):
        selected = [r for r in rows if r["profile"] == "step"
                    and math.isclose(float(r["sigma"]), sigma)]
        x = [int(r["offset_pixels"]) for r in selected]
        ax.plot(x, [float(r["sobel_response"]) for r in selected],
                color=COLORS["sobel"], linewidth=2.0, label="Sobel TinyIMG 3×3")
        ax.plot(x, [float(r["tropical_response"]) for r in selected],
                color=COLORS["tropical"], linewidth=2.0, linestyle="--",
                label="Tropical TinyIMG flat3")
        ax.axvline(0, color="#555555", linewidth=0.8, linestyle=":")
        ax.set_title(rf"Flou $\sigma={sigma}$")
        ax.set_xlabel("Distance au saut (pixels)")
        ax.set_xlim(-18, 18)
        ax.grid(True, color="#dddddd", linewidth=0.6)
    axes[0].set_ylabel("Réponse brute (niveaux de gris)")
    axes[-1].legend(fontsize=7, frameon=True)
    fig.suptitle("Marche synthétique de 255 niveaux — opérateurs partagés", fontsize=10)
    save_figure(fig, "reponse_marche_synthetique", plt)


def plot_profiles(rows):
    import matplotlib.pyplot as plt
    set_paper_font(plt)

    fig, axes = plt.subplots(2, 3, figsize=(10.4, 5.7), sharex=True,
                             sharey="row", constrained_layout=True)
    for col, sigma in enumerate((1.0, 2.0, 4.0)):
        for row_idx, profile in enumerate(("step", "line")):
            ax = axes[row_idx, col]
            selected = [r for r in rows if r["profile"] == profile
                        and math.isclose(float(r["sigma"]), sigma)]
            x = [int(r["offset_pixels"]) for r in selected]
            ax.plot(x, [float(r["sobel_response"]) for r in selected],
                    color=COLORS["sobel"], linewidth=1.9,
                    label="Sobel" if row_idx == 0 and col == 0 else None)
            ax.plot(x, [float(r["tropical_response"]) for r in selected],
                    color=COLORS["tropical"], linewidth=1.9, linestyle="--",
                    label="Tropical plat" if row_idx == 0 and col == 0 else None)
            ax.axvline(0, color="#555555", linewidth=0.8, linestyle=":")
            ax.set_title(rf"$\sigma={sigma}$")
            ax.set_xlim(-12, 12)
            ax.grid(True, color="#dddddd", linewidth=0.55)
            if row_idx == 1:
                ax.set_xlabel("Distance à l'axe (pixels)")
    axes[0, 0].set_ylabel("Marche\nréponse brute")
    axes[1, 0].set_ylabel("Ligne 1 px\nréponse brute")
    axes[0, 0].legend(fontsize=8, frameon=True)
    fig.suptitle("Profils calculés par les fonctions partagées de TinyIMG", fontsize=10)
    save_figure(fig, "profils_marche_ligne", plt)


def verify_sharp_bound():
    kx = ((-1, 0, 1), (-2, 0, 2), (-1, 0, 1))
    ky = ((-1, -2, -1), (0, 0, 0), (1, 2, 1))
    best_sq = -1
    witness = None
    for mask in range(1 << 9):
        patch = [[(mask >> (3 * y + x)) & 1 for x in range(3)] for y in range(3)]
        dx = sum(kx[y][x] * patch[y][x] for y in range(3) for x in range(3))
        dy = sum(ky[y][x] * patch[y][x] for y in range(3) for x in range(3))
        sq = dx * dx + dy * dy
        if sq > best_sq:
            best_sq, witness = sq, (patch, dx, dy)
    if best_sq != 20:
        raise RuntimeError(f"Unexpected maximum squared Sobel response: {best_sq}")
    return witness


def plot_affine_comparison():
    import numpy as np
    import matplotlib.pyplot as plt
    set_paper_font(plt)

    theta = np.linspace(0.0, np.pi / 2.0, 721)
    degrees = np.degrees(theta)
    sobel = np.ones_like(theta)
    tropical = 2.0 * (np.abs(np.cos(theta)) + np.abs(np.sin(theta)))

    fig, ax = plt.subplots(figsize=(5.0, 3.6), constrained_layout=True)
    marks = [0, 360, 720]
    ax.plot(degrees, sobel, color=COLORS["sobel"], linewidth=2.2,
            linestyle="-", marker="o", markevery=marks, markersize=4,
            label=r"Sobel normalisé $g_S/\|v\|_2$")
    ax.plot(degrees, tropical, color=COLORS["tropical"], linewidth=2.2,
            linestyle="--", marker="s", markevery=marks, markersize=4,
            label=r"Tropical plat $g_T/\|v\|_2$")
    ax.axhline(2.0, color="#777777", linewidth=0.8, linestyle=":")
    ax.axhline(2.0 * np.sqrt(2.0), color="#777777", linewidth=0.8, linestyle=":")
    ax.annotate(r"$2\sqrt{2}$", xy=(45, 2 * np.sqrt(2)), xytext=(53, 2.65),
                arrowprops={"arrowstyle": "->", "color": "#555555"})
    ax.set_xlim(0, 90)
    ax.set_ylim(0.7, 3.05)
    ax.set_xticks([0, 15, 30, 45, 60, 75, 90])
    ax.set_xlabel("Orientation du gradient (degrés)")
    ax.set_ylabel(r"Réponse pour $\|v\|_2=1$")
    ax.set_title(r"Rapport affine $\rho(\theta)=g_T/g_S$")
    ax.grid(True, color="#dddddd", linewidth=0.6)
    ax.legend(fontsize=7.5, frameon=True)
    save_figure(fig, "comparaison_orientation_affine", plt)


def expected_range_nine():
    import numpy as np
    from math import erf, sqrt

    grid = np.linspace(-8.5, 8.5, 170001)
    cdf = np.fromiter(
        (0.5 * (1.0 + erf(float(x) / sqrt(2.0))) for x in grid),
        dtype=float, count=grid.size)
    integrand = 1.0 - cdf**9 - (1.0 - cdf)**9
    return float(np.sum(0.5 * (integrand[:-1] + integrand[1:]) * np.diff(grid)))


def plot_noise_expectation():
    import matplotlib.pyplot as plt
    set_paper_font(plt)

    sobel_mean = math.sqrt(3.0 * math.pi / 32.0)
    tropical_mean = expected_range_nine()
    fig, ax = plt.subplots(figsize=(5.0, 3.6), constrained_layout=True)
    bars = ax.bar(
        ["Sobel", "Tropical\nplat"],
        [sobel_mean, tropical_mean],
        color=[COLORS["sobel"], COLORS["tropical"]],
        edgecolor="#222222", linewidth=0.8, width=0.58)
    bars[0].set_hatch("///")
    bars[1].set_hatch("...")
    for bar, value in zip(bars, (sobel_mean, tropical_mean)):
        ax.text(bar.get_x() + bar.get_width() / 2, value + 0.06,
                f"{value:.3f}", ha="center", va="bottom", fontsize=9)
    ax.set_ylabel(r"Espérance de réponse $\mathbb{E}[G]/s$")
    ax.set_title("Voisinage de bruit blanc gaussien, sans lissage")
    ax.set_ylim(0, tropical_mean * 1.2)
    ax.grid(axis="y", color="#dddddd", linewidth=0.6)
    ax.set_axisbelow(True)
    save_figure(fig, "bruit_blanc_analytique", plt)


if __name__ == "__main__":
    probe_rows = build_probe()
    verify_sharp_bound()
    plot_step(probe_rows)
    plot_profiles(probe_rows)
    plot_affine_comparison()
    plot_noise_expectation()
