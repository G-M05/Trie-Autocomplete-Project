#!/usr/bin/env python3
"""Create performance graphs from results/results.csv."""

from pathlib import Path
import csv

import matplotlib.pyplot as plt


PROJECT_ROOT = Path(__file__).resolve().parents[1]
RESULTS_FILE = PROJECT_ROOT / "results" / "results.csv"
FIGURES_DIR = PROJECT_ROOT / "results" / "figures"

IMPLEMENTATIONS = {
    "linear": "Linear Search",
    "trie": "Array Trie",
    "linked_trie": "Linked-List Trie",
}
# Keeps implementation colors consistent across graphs.
COLORS = {
    "linear": "tab:blue",
    "trie": "tab:orange",
    "linked_trie": "tab:green",
}


# Reads the averaged experiment results.
def read_results():

    with RESULTS_FILE.open(newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


# Creates a comparison graph for all three programs.
def create_graph(rows, sizes, measurement, ylabel, title, filename):

    plt.figure(figsize=(9, 5))

    for implementation, label in IMPLEMENTATIONS.items():

        values = {}

        for row in rows:

            if row["implementation"] == implementation:

                size = int(row["dictionary_size"])
                values[size] = float(row[measurement])

        plt.plot(
            sizes,
            [values[size] for size in sizes],
            marker="o",
            label=label,
            color=COLORS[implementation],
        )

    plt.xscale("log")

    # Uses a logarithmic scale when all measurements are positive.
    if all(float(row[measurement]) > 0 for row in rows):
        plt.yscale("log")

    plt.xticks(sizes, [f"{size:,}" for size in sizes])

    plt.xlabel("Dictionary size (words)")
    plt.ylabel(ylabel)
    plt.title(title)

    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()

    plt.savefig(FIGURES_DIR / filename, dpi=200)
    plt.close()


# Compares Trie search speeds with linear search.
def create_speedup_graph(rows, sizes):

    search_times = {
        "linear": {},
        "trie": {},
        "linked_trie": {},
    }

    for row in rows:

        implementation = row["implementation"]
        size = int(row["dictionary_size"])

        search_times[implementation][size] = float(
            row["average_search_ms"]
        )

    plt.figure(figsize=(9, 5))

    for implementation in ["trie", "linked_trie"]:

        speedups = []

        for size in sizes:

            linear_time = search_times["linear"][size]
            trie_time = search_times[implementation][size]

            if trie_time > 0:
                speedups.append(linear_time / trie_time)
            else:
                speedups.append(float("nan"))

        plt.plot(sizes,speedups,marker="o",label=IMPLEMENTATIONS[implementation],color=COLORS[implementation],)

    plt.xscale("log")
    plt.xticks(sizes, [f"{size:,}" for size in sizes])

    plt.xlabel("Dictionary size (words)")
    plt.ylabel("Speedup (times faster than linear)")
    plt.title("Trie Search Speedup Compared with Linear Search")

    plt.figtext(0.5,0.01,"Speedup calculated using mean search times from five trials.",ha="center",fontsize=9,)
    plt.axhline(1,linestyle="--",color=COLORS["linear"],label="Linear baseline",)
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout(rect=[0, 0.04, 1, 1])

    plt.savefig(FIGURES_DIR / "search_speedup.png", dpi=200)
    plt.close()


# Shows the dictionary memory saved by the linked-list upgrade.
def create_memory_reduction_graph(rows, sizes):

    memory = {
        "trie": {},
        "linked_trie": {},
    }

    for row in rows:

        implementation = row["implementation"]
        size = int(row["dictionary_size"])

        if implementation in memory:

            memory[implementation][size] = float(
                row["dictionary_ram_mb"]
            )

    # Excludes the smallest dataset because its RAM
    # difference is too small for a reliable percentage.
    graph_sizes = []

    for size in sizes:

        if size > 100:
            graph_sizes.append(size)

    reductions = []

    for size in graph_sizes:

        array_memory = memory["trie"][size]
        linked_memory = memory["linked_trie"][size]

        if array_memory > 0 and linked_memory >= 0:

            reduction = (array_memory - linked_memory) / array_memory * 100

        else:
            reduction = float("nan")

        reductions.append(reduction)

    plt.figure(figsize=(9, 5))

    bars = plt.bar([f"{size:,}" for size in graph_sizes],reductions,color=COLORS["linked_trie"],)

    plt.bar_label(bars, fmt="%.1f%%", padding=3)

    plt.xlabel("Dictionary size (words)")
    plt.ylabel("Dictionary RAM reduction (%)")
    plt.title("Linked-List Trie Memory Reduction")

    plt.axhline(0, linewidth=1)
    plt.grid(axis="y", alpha=0.3)
    plt.margins(y=0.15)

    plt.figtext(0.5,0.01,"100-word dataset omitted due to small RAM differences.",ha="center",fontsize=9,)

    plt.tight_layout(rect=[0, 0.04, 1, 1])

    plt.savefig(
        FIGURES_DIR / "memory_reduction.png",
        dpi=200
    )

    plt.close()


def main():

    rows = read_results()

    FIGURES_DIR.mkdir(parents=True, exist_ok=True)

    sizes = sorted({
        int(row["dictionary_size"]) for row in rows
    })

    # Graph 1: dictionary loading time.
    create_graph(
        rows,
        sizes,
        "loading_seconds",
        "Loading time (seconds)",
        "Dictionary Loading Time Comparison",
        "loading_time.png",
    )

    # Graph 2: average search time.
    create_graph(
        rows,
        sizes,
        "average_search_ms",
        "Average search time (ms)",
        "Autocomplete Search Time Comparison",
        "search_time.png",
    )

    # Graph 3: dictionary memory usage.
    create_graph(
        rows,
        sizes,
        "dictionary_ram_mb",
        "Additional RAM after loading (MB)",
        "Dictionary Memory Usage Comparison",
        "dictionary_ram.png",
    )

    # Graph 4: search speedup.
    create_speedup_graph(rows, sizes)

    # Graph 5: memory reduction.
    create_memory_reduction_graph(rows, sizes)

    print(f"Created graphs in {FIGURES_DIR}")


if __name__ == "__main__":
    main()