#!/usr/bin/env python3
"""Benchmark all three autocomplete programs."""

from pathlib import Path
import csv
import subprocess
import time
import re


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = PROJECT_ROOT / "data" / "experiment_dictionaries"
RESULTS_DIR = PROJECT_ROOT / "results"
RESULTS_FILE = RESULTS_DIR / "results.csv"

REPETITIONS = 100
TEST_PREFIX = "zzzz"
DATASET_SIZES = [1000, 5000, 10000, 50000, 333862]


# Runs a program using the given dictionary and search commands.
def benchmark(executable, dictionary):

    dictionary_path = dictionary.relative_to(PROJECT_ROOT).as_posix()

    commands = [f"load {dictionary_path}"]
    commands.extend([f"search {TEST_PREFIX}"] * REPETITIONS)
    commands.append("exit")

    program_input = "\n".join(commands) + "\n"

    start = time.perf_counter()

    completed = subprocess.run(
        [str(executable)],
        input=program_input,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        cwd=PROJECT_ROOT,
        check=False,
    )

    elapsed = time.perf_counter() - start

    if completed.returncode != 0:
        raise RuntimeError(
            f"{executable.name} failed on {dictionary.name}:\n"
            f"{completed.stderr}"
        )

    output = completed.stdout

    # Collects the measurements printed by the C programs.
    loaded_words = re.findall(
        r"Loaded (\d+) new word\(s\)", output
    )

    loading_times = re.findall(
        r"Loading time: ([0-9.]+) seconds", output
    )

    search_times = re.findall(
        r"Search time: ([0-9.]+) milliseconds", output
    )

    current_ram = re.findall(
        r"Current RAM usage: ([0-9.]+) MB", output
    )

    peak_ram = re.findall(
        r"Peak RAM usage: ([0-9.]+) MB", output
    )

    suggestions = re.findall(
        r"Total suggestions: (\d+)", output
    )

    # Makes sure the program completed all the requested tests.
    if (
        not loaded_words
        or not loading_times
        or not current_ram
        or not peak_ram
        or len(search_times) != REPETITIONS
        or len(suggestions) != REPETITIONS
    ):
        raise RuntimeError(
            f"Missing benchmark measurements from {executable.name}"
        )

    if int(loaded_words[0]) == 0:
        raise RuntimeError(
            f"No words loaded from {dictionary.name}"
        )

    # Calculates the average search time.
    total_search_time = 0

    for search_time in search_times:
        total_search_time += float(search_time)

    average_search_time = total_search_time / REPETITIONS

    return {
        "words_loaded": int(loaded_words[0]),
        "elapsed_seconds": elapsed,
        "loading_seconds": float(loading_times[0]),
        "average_search_ms": average_search_time,
        "current_ram_mb": float(current_ram[-1]),
        "peak_ram_mb": max(float(value) for value in peak_ram),
        "suggestions": int(suggestions[0]),
    }


def main():

    linear_executable = PROJECT_ROOT / "linear.exe"
    trie_executable = PROJECT_ROOT / "trie.exe"
    linked_executable = PROJECT_ROOT / "linked_trie.exe"

    # Stores the three programs that will be tested.
    programs = [
        ("linear", linear_executable),
        ("trie", trie_executable),
        ("linked_trie", linked_executable),
    ]

    # Checks that all three programs have been compiled.
    for name, executable in programs:
        if not executable.exists():
            raise FileNotFoundError(
                f"Missing {executable.name}. Compile it first."
            )

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)

    rows = []

    # Tests each program using the same dictionary sizes.
    for size in DATASET_SIZES:

        if size == 333862:
            dictionary = PROJECT_ROOT / "data" / "words_by_frequency"
        else:
            dictionary = DATA_DIR / f"dictionary_{size}.txt"

        if not dictionary.exists():
            raise FileNotFoundError(
                f"Missing dataset: {dictionary}"
            )

        expected_suggestions = None

        for name, executable in programs:

            print(f"Testing {name} with {size} words...")

            measurements = benchmark(executable, dictionary)

            if measurements["words_loaded"] != size:
                raise RuntimeError(
                    f"{name} loaded an unexpected number of words."
                )

            # Checks that all three programs return the same count.
            if expected_suggestions is None:
                expected_suggestions = measurements["suggestions"]

            elif measurements["suggestions"] != expected_suggestions:
                raise RuntimeError(
                    f"Suggestion count mismatch for {name}."
                )

            elapsed = measurements["elapsed_seconds"]

            rows.append(
                {
                    "implementation": name,
                    "dictionary_size": size,
                    "words_loaded": measurements["words_loaded"],
                    "prefix": TEST_PREFIX,
                    "queries": REPETITIONS,
                    "elapsed_seconds": f"{elapsed:.6f}",
                    "queries_per_second": f"{REPETITIONS / elapsed:.2f}",
                    "loading_seconds": f"{measurements['loading_seconds']:.6f}",
                    "average_search_ms": f"{measurements['average_search_ms']:.6f}",
                    "current_ram_mb": f"{measurements['current_ram_mb']:.2f}",
                    "peak_ram_mb": f"{measurements['peak_ram_mb']:.2f}",
                    "suggestions": measurements["suggestions"],
                }
            )

            print(f"Loading time: {measurements['loading_seconds']:.6f} seconds")
            print(f"Average search: {measurements['average_search_ms']:.6f} ms")
            print(f"Current RAM: {measurements['current_ram_mb']:.2f} MB")
            print(f"Peak RAM: {measurements['peak_ram_mb']:.2f} MB")
            print()

    # Saves the measurements to a CSV file.
    with RESULTS_FILE.open("w", newline="", encoding="utf-8") as file:

        writer = csv.DictWriter(
            file,
            fieldnames=rows[0].keys()
        )

        writer.writeheader()
        writer.writerows(rows)

    print(f"Results saved to {RESULTS_FILE}")


if __name__ == "__main__":
    main()