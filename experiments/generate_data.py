#!/usr/bin/env python3
"""Generate dictionary files and search prefixes for the experiments."""

from pathlib import Path
import random


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = PROJECT_ROOT / "data" / "experiment_dictionaries"
SOURCE_FILE = DATA_DIR / "dictionary_333862.txt"

SIZES = [100, 1000, 10000, 100000]
PREFIX_COUNT = 1000


# Reads the words from the original dictionary.
def load_words():

    words = SOURCE_FILE.read_text(encoding="utf-8").splitlines()

    words = [word.strip().lower() for word in words if word.strip()]

    return words


# Generates the search prefixes used by all three programs.
def generate_prefixes(words):

    rng = random.Random(2026)
    prefixes = []

    # Generates 950 prefixes from actual dictionary words.
    for i in range(950):

        word = rng.choice(words)
        length = rng.randint(1, min(3, len(word)))

        prefixes.append(word[:length])

    # Generates 50 prefixes that do not match any words.
    while len(prefixes) < PREFIX_COUNT:

        prefix = "zz" + "".join(
            rng.choice("abcdefghijklmnopqrstuvwxyz")
            for i in range(4)
        )

        found = False

        for word in words:
            if word.startswith(prefix):
                found = True
                break

        if not found:
            prefixes.append(prefix)

    rng.shuffle(prefixes)

    output = DATA_DIR / "search_prefixes.txt"

    output.write_text(
        "\n".join(prefixes) + "\n",
        encoding="utf-8"
    )

    print(f"Created {output} with {len(prefixes)} prefixes")


def main():

    DATA_DIR.mkdir(parents=True, exist_ok=True)

    words = load_words()

    print(f"Loaded {len(words)} words from the original dictionary")

    if len(words) < max(SIZES):
        raise ValueError("The original dictionary does not contain enough words.")

    # Creates each dictionary using the first N words.
    for size in SIZES:

        output = DATA_DIR / f"dictionary_{size}.txt"

        output.write_text(
            "\n".join(words[:size]) + "\n",
            encoding="utf-8"
        )

        print(f"Created {output} with {size} words")

    generate_prefixes(words)


if __name__ == "__main__":
    main()