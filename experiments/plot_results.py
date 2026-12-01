#!/usr/bin/env python3
"""Create performance graphs from results/results.csv."""

from pathlib import Path
import csv

import matplotlib.pyplot as plt


PROJECT_ROOT = Path(__file__).resolve().parents[1]
RESULTS_FILE = PROJECT_ROOT / "results" / "results.csv"
FIGURES_DIR = PROJECT_ROOT / "results" / "figures"


def read_results():
    with RESULTS_FILE.open(newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def main():
    rows = read_results()
    FIGURES_DIR.mkdir(parents=True, exist_ok=True)

    sizes = sorted({int(row["dictionary_size"]) for row in rows})
    elapsed = {"linear": {}, "trie": {}}

    for row in rows:
        implementation = row["implementation"]
        size = int(row["dictionary_size"])
        elapsed[implementation][size] = float(row["elapsed_seconds"])

    # Graph 1: elapsed time comparison.
    plt.figure(figsize=(8, 5))
    plt.plot(
        sizes,
        [elapsed["linear"][size] for size in sizes],
        marker="o",
        label="Linear search",
    )
    plt.plot(
        sizes,
        [elapsed["trie"][size] for size in sizes],
        marker="o",
        label="Trie search",
    )
    plt.xlabel("Dictionary size (words)")
    plt.ylabel("Elapsed time (seconds)")
    plt.title("Autocomplete Performance Comparison")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(FIGURES_DIR / "elapsed_time_comparison.png", dpi=200)
    plt.close()

    # Graph 2: speedup of the Trie compared with linear search.
    speedups = [
        elapsed["linear"][size] / elapsed["trie"][size]
        for size in sizes
    ]
    plt.figure(figsize=(8, 5))
    plt.bar([str(size) for size in sizes], speedups)
    plt.xlabel("Dictionary size (words)")
    plt.ylabel("Speedup (linear time / Trie time)")
    plt.title("Trie Speedup Compared with Linear Search")
    plt.grid(axis="y", alpha=0.3)
    plt.tight_layout()
    plt.savefig(FIGURES_DIR / "trie_speedup.png", dpi=200)
    plt.close()

    print(f"Created graphs in {FIGURES_DIR}")


if __name__ == "__main__":
    main()
