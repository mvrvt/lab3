import csv
import math
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


ORDERS = ("ascending", "descending", "shuffled")
ORDER_LABELS = ("Возрастание", "Убывание", "Перемешаны")
ALGORITHMS = ("Prim", "Kruskal")


def read_benchmark(csv_path):
    times = {}
    summary = None
    with csv_path.open(encoding="utf-8", newline="") as file:
        for row in csv.DictReader(file):
            key = (row["algorithm"], row["edge_order"])
            if key[0] not in ALGORITHMS or key[1] not in ORDERS or key in times:
                raise ValueError(f"Unexpected benchmark row: {key}")
            elapsed = float(row["median_us"])
            if not math.isfinite(elapsed) or elapsed < 0:
                raise ValueError("Invalid benchmark time")
            times[key] = elapsed

            current = (int(row["vertices"]), int(row["edges"]), int(row["repetitions"]))
            if summary is None:
                summary = current
            elif summary != current:
                raise ValueError("The CSV must contain results from the same graph")

    if len(times) != len(ORDERS) * len(ALGORITHMS):
        raise ValueError("Expected results for both algorithms and all three edge orders")
    return times, summary


def plot_benchmark(csv_path, png_path):
    times, (vertices, edges, repetitions) = read_benchmark(csv_path)
    prim = [times["Prim", order] for order in ORDERS]
    kruskal = [times["Kruskal", order] for order in ORDERS]
    positions = range(len(ORDERS))
    width = 0.34

    fig, ax = plt.subplots(figsize=(10, 6), layout="constrained")
    prim_bars = ax.bar([i - width / 2 for i in positions], prim, width,
                       label="Прим", color="#2563EB")
    kruskal_bars = ax.bar([i + width / 2 for i in positions], kruskal, width,
                          label="Краскал", color="#0F766E")
    ax.bar_label(prim_bars, fmt="%.3f", padding=4)
    ax.bar_label(kruskal_bars, fmt="%.3f", padding=4)

    ax.set_xticks(list(positions), ORDER_LABELS)
    ax.set_xlabel("Порядок рёбер")
    ax.set_ylabel("Медиана времени, мкс")
    ax.set_ylim(0, max(0.001, max(prim + kruskal) * 1.30))
    ax.set_title(f"Прим и Краскал\nВершин: {vertices} · рёбер: {edges} · серий: {repetitions}")
    ax.set_axisbelow(True)
    ax.grid(axis="y", color="#DCE2EA")
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.legend(loc="upper right", ncol=2, frameon=False)

    try:
        fig.savefig(png_path, dpi=120)
    finally:
        plt.close(fig)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: plot-benchmark.py benchmark.csv benchmark.png")
    plot_benchmark(Path(sys.argv[1]), Path(sys.argv[2]))
