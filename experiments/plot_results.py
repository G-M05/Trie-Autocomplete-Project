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


# Reads the averaged experiment results.
def read_results():

    with RESULTS_FILE.open(newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


# Creates a comparison graph for all three programs.
def create_graph(rows, sizes, measurement, ylabel, title, filename, log_y=False):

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
        )

    plt.xscale("log")

    # Uses a logarithmic y-axis when all measurements are positive.
    if log_y:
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

        plt.plot(
            sizes,
            speedups,
            marker="o",
            label=IMPLEMENTATIONS[implementation],
        )

    plt.xscale("log")
    plt.xticks(sizes, [f"{size:,}" for size in sizes])

    plt.xlabel("Dictionary size (words)")
    plt.ylabel("Speedup (times faster than linear)")
    plt.title("Trie Search Speedup Compared with Linear Search")

    plt.axhline(1, linestyle="--", label="Linear baseline")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()

    plt.savefig(FIGURES_DIR / "search_speedup.png", dpi=200)
    plt.close()


# Shows the memory reduction from the linked-list upgrade.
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
                row["peak_ram_mb"]
            )

    reductions = []

    for size in sizes:

        array_memory = memory["trie"][size]
        linked_memory = memory["linked_trie"][size]

        reduction = (
            (array_memory - linked_memory) / array_memory
        ) * 100

        reductions.append(reduction)

    plt.figure(figsize=(9, 5))

    bars = plt.bar(
        [f"{size:,}" for size in sizes],
        reductions
    )

    plt.bar_label(bars, fmt="%.1f%%", padding=3)

    plt.xlabel("Dictionary size (words)")
    plt.ylabel("Peak RAM reduction (%)")
    plt.title("Linked-List Trie Memory Reduction")

    plt.axhline(0, linewidth=1)
    plt.grid(axis="y", alpha=0.3)
    plt.margins(y=0.15)
    plt.tight_layout()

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
        log_y=True,
    )

    # Graph 2: average search time.
    create_graph(
        rows,
        sizes,
        "average_search_ms",
        "Average search time (ms)",
        "Autocomplete Search Time Comparison",
        "search_time.png",
        log_y=True,
    )

    # Graph 3: current RAM usage.
    create_graph(
        rows,
        sizes,
        "current_ram_mb",
        "Current RAM usage (MB)",
        "Current Memory Usage Comparison",
        "current_ram.png",
        log_y=True,
    )

    # Graph 4: peak RAM usage.
    create_graph(
        rows,
        sizes,
        "peak_ram_mb",
        "Peak RAM usage (MB)",
        "Peak Memory Usage Comparison",
        "peak_ram.png",
        log_y=True,
    )

    # Graph 5: total execution time.
    create_graph(
        rows,
        sizes,
        "elapsed_seconds",
        "Elapsed time (seconds)",
        "Total Execution Time Comparison",
        "elapsed_time_comparison.png",
    )

    # Graph 6: search speedup.
    create_speedup_graph(rows, sizes)

    # Graph 7: memory reduction.
    create_memory_reduction_graph(rows, sizes)

    # Graph 8: additional RAM used after loading the dictionary.
    create_graph(
        rows,
        sizes,
        "dictionary_ram_mb",
        "Additional RAM usage (MB)",
        "Estimated Dictionary Memory Usage",
        "dictionary_ram.png",
        log_y=True,
    )

    print(f"Created graphs in {FIGURES_DIR}")


if __name__ == "__main__":
    main()