#!/usr/bin/env python3
"""Benchmark the linear-search and Trie autocomplete programs."""

from pathlib import Path
import csv
import subprocess
import time


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = PROJECT_ROOT / "data" / "experiment_dictionaries"
RESULTS_DIR = PROJECT_ROOT / "results"
RESULTS_FILE = RESULTS_DIR / "results.csv"
REPETITIONS = 100
TEST_PREFIX = "zzzz"
DATASET_SIZES = [1000, 5000, 10000, 50000]


def benchmark(executable: Path, dictionary: Path) -> float:
    commands = [f"load {dictionary}"]
    commands.extend([f"search {TEST_PREFIX}"] * REPETITIONS)
    commands.append("exit")
    program_input = "\n".join(commands) + "\n"

    start = time.perf_counter()
    completed = subprocess.run(
        [str(executable)],
        input=program_input,
        text=True,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        check=False,
    )
    elapsed = time.perf_counter() - start

    if completed.returncode != 0:
        raise RuntimeError(
            f"{executable.name} failed on {dictionary.name}:\n"
            f"{completed.stderr}"
        )

    return elapsed


def main() -> None:
    linear_executable = PROJECT_ROOT / "linear_autocomplete"
    trie_executable = PROJECT_ROOT / "trie_autocomplete"

    for executable in (linear_executable, trie_executable):
        if not executable.exists():
            raise FileNotFoundError(
                f"Missing {executable.name}. Compile it before running this script."
            )

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    rows = []

    for size in DATASET_SIZES:
        dictionary = DATA_DIR / f"dictionary_{size}.txt"
        if not dictionary.exists():
            raise FileNotFoundError(f"Missing dataset: {dictionary}")

        for name, executable in (
            ("linear", linear_executable),
            ("trie", trie_executable),
        ):
            elapsed = benchmark(executable, dictionary)
            rows.append(
                {
                    "implementation": name,
                    "dictionary_size": size,
                    "prefix": TEST_PREFIX,
                    "queries": REPETITIONS,
                    "elapsed_seconds": f"{elapsed:.6f}",
                    "queries_per_second": f"{REPETITIONS / elapsed:.2f}",
                }
            )
            print(f"{name:6} {size:6} words: {elapsed:.6f} seconds")

    with RESULTS_FILE.open("w", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)

    print(f"Results saved to {RESULTS_FILE}")


if __name__ == "__main__":
    main()
