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
TRIALS_FILE = RESULTS_DIR / "trial_results.csv"
PREFIX_FILE = DATA_DIR / "search_prefixes.txt"

DATASET_SIZES = [100, 1000, 10000, 100000, 333862]
REPETITIONS = 1000
TRIALS = 3


# Reads the search prefixes from the generated file.
def load_prefixes():

    prefixes = PREFIX_FILE.read_text(
        encoding="utf-8"
    ).splitlines()

    if len(prefixes) != REPETITIONS:
        raise ValueError("Expected 1000 search prefixes.")

    return prefixes


# Runs one program using the given dictionary and prefixes.
def benchmark(executable, dictionary, prefixes):

    dictionary_path = dictionary.relative_to(
        PROJECT_ROOT
    ).as_posix()

    commands = [f"load {dictionary_path}"]

    for prefix in prefixes:
        commands.append(f"search {prefix}")

    commands.append("memory")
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

    # Checks that all measurements were collected.
    if (
        not loaded_words
        or not loading_times
        or len(current_ram) < 2
        or not peak_ram
        or len(search_times) != REPETITIONS
        or len(suggestions) != REPETITIONS
    ):
        raise RuntimeError(
            f"Missing benchmark measurements from "
            f"{executable.name}"
        )

    # Calculates the average search time for this trial.
    total_search_time = 0

    for search_time in search_times:
        total_search_time += float(search_time)

    average_search_time = total_search_time / REPETITIONS

    suggestion_counts = []

    for count in suggestions:
        suggestion_counts.append(int(count))

    # Calculates the additional RAM used after loading.
    startup_ram = float(current_ram[0])
    after_load_ram = float(current_ram[1])
    dictionary_ram = after_load_ram - startup_ram

    return {
        "words_loaded": int(loaded_words[0]),
        "elapsed_seconds": elapsed,
        "loading_seconds": float(loading_times[0]),
        "average_search_ms": average_search_time,
        "startup_ram_mb": startup_ram,
        "after_load_ram_mb": after_load_ram,
        "dictionary_ram_mb": dictionary_ram,
        "current_ram_mb": float(current_ram[-1]),
        "peak_ram_mb": max(float(value) for value in peak_ram),
        "total_suggestions": sum(suggestion_counts),
        "suggestion_counts": suggestion_counts,
    }


# Calculates the average of a measurement across the trials.
def calculate_average(trial_rows, measurement):

    total = 0

    for row in trial_rows:
        total += row[measurement]

    return total / len(trial_rows)


# Saves the results to a CSV file.
def save_results(filename, rows):

    with filename.open(
        "w", newline="", encoding="utf-8"
    ) as file:

        writer = csv.DictWriter(
            file,
            fieldnames=rows[0].keys()
        )

        writer.writeheader()
        writer.writerows(rows)


def main():

    linear_executable = PROJECT_ROOT / "linear.exe"
    trie_executable = PROJECT_ROOT / "trie.exe"
    linked_executable = PROJECT_ROOT / "linked_trie.exe"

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

    prefixes = load_prefixes()

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)

    all_trials = []
    average_rows = []

    # Tests all three programs with each dictionary size.
    for size in DATASET_SIZES:

        dictionary = DATA_DIR / f"dictionary_{size}.txt"

        if not dictionary.exists():
            raise FileNotFoundError(
                f"Missing dataset: {dictionary}"
            )

        expected_suggestions = None

        for name, executable in programs:

            trial_rows = []

            # Runs each experiment three times.
            for trial in range(1, TRIALS + 1):

                print(
                    f"Testing {name} with {size} words "
                    f"- Trial {trial}/{TRIALS}"
                )

                measurements = benchmark(
                    executable,
                    dictionary,
                    prefixes
                )

                if measurements["words_loaded"] != size:
                    raise RuntimeError(
                        f"{name} loaded an unexpected "
                        f"number of words."
                    )

                # Checks the suggestion count for every prefix.
                if expected_suggestions is None:

                    expected_suggestions = (
                        measurements["suggestion_counts"]
                    )

                elif (
                    measurements["suggestion_counts"]
                    != expected_suggestions
                ):
                    raise RuntimeError(
                        f"Suggestion count mismatch for {name} "
                        f"with {size} words."
                    )

                row = {
                    "implementation": name,
                    "dictionary_size": size,
                    "trial": trial,
                    "words_loaded": measurements["words_loaded"],
                    "queries": REPETITIONS,
                    "elapsed_seconds": measurements["elapsed_seconds"],
                    "loading_seconds": measurements["loading_seconds"],
                    "average_search_ms": measurements["average_search_ms"],
                    "startup_ram_mb": measurements["startup_ram_mb"],
                    "after_load_ram_mb": measurements["after_load_ram_mb"],
                    "dictionary_ram_mb": measurements["dictionary_ram_mb"],
                    "current_ram_mb": measurements["current_ram_mb"],
                    "peak_ram_mb": measurements["peak_ram_mb"],
                    "total_suggestions": measurements["total_suggestions"],
                }

                trial_rows.append(row)
                all_trials.append(row)

                print(
                    f"Loading time: "
                    f"{row['loading_seconds']:.6f} seconds"
                )

                print(
                    f"Average search: "
                    f"{row['average_search_ms']:.6f} ms"
                )

                print(
                    f"Startup RAM: "
                    f"{row['startup_ram_mb']:.2f} MB"
                )

                print(
                    f"After-load RAM: "
                    f"{row['after_load_ram_mb']:.2f} MB"
                )

                print(
                    f"Dictionary RAM: "
                    f"{row['dictionary_ram_mb']:.2f} MB"
                )

                print(
                    f"Current RAM: "
                    f"{row['current_ram_mb']:.2f} MB"
                )

                print(
                    f"Peak RAM: "
                    f"{row['peak_ram_mb']:.2f} MB"
                )

                print()


            # Averages the measurements from the three trials.
            average_rows.append(
                {
                    "implementation": name,
                    "dictionary_size": size,
                    "trials": TRIALS,
                    "words_loaded": size,
                    "queries": REPETITIONS,

                    "elapsed_seconds": round(
                        calculate_average(
                            trial_rows, "elapsed_seconds"
                        ), 6
                    ),

                    "loading_seconds": round(
                        calculate_average(
                            trial_rows, "loading_seconds"
                        ), 6
                    ),

                    "average_search_ms": round(
                        calculate_average(
                            trial_rows, "average_search_ms"
                        ), 6
                    ),

                    "current_ram_mb": round(
                        calculate_average(
                            trial_rows, "current_ram_mb"
                        ), 2
                    ),

                    "startup_ram_mb": round(
                         calculate_average(
                             trial_rows, "startup_ram_mb"
                         ), 2
                    ),

                    "after_load_ram_mb": round(
                        calculate_average(
                            trial_rows, "after_load_ram_mb"
                        ), 2
                    ),

                    "dictionary_ram_mb": round(
                        calculate_average(
                            trial_rows, "dictionary_ram_mb"
                        ), 2
                    ),

                    "peak_ram_mb": round(
                        calculate_average(
                            trial_rows, "peak_ram_mb"
                        ), 2
                    ),

                    "total_suggestions": (
                        trial_rows[0]["total_suggestions"]
                    ),
                }
            )

    # Saves the individual trials and averaged results.
    save_results(TRIALS_FILE, all_trials)
    save_results(RESULTS_FILE, average_rows)

    print(f"Individual trials saved to {TRIALS_FILE}")
    print(f"Averaged results saved to {RESULTS_FILE}")
    

if __name__ == "__main__":
    main()