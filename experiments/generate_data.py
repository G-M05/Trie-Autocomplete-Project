#!/usr/bin/env python3
"""Generate deterministic dictionary files for the autocomplete experiments."""

from pathlib import Path
import random
import string


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = PROJECT_ROOT / "data" / "experiment_dictionaries"
SIZES = [1000, 5000, 10000, 50000]


def make_word(rng: random.Random, length: int = 12) -> str:
    return "".join(rng.choice(string.ascii_lowercase) for _ in range(length))


def main() -> None:
    DATA_DIR.mkdir(parents=True, exist_ok=True)

    for size in SIZES:
        rng = random.Random(2026 + size)
        words = set()
        while len(words) < size:
            words.add(make_word(rng))

        output = DATA_DIR / f"dictionary_{size}.txt"
        output.write_text("\n".join(sorted(words)) + "\n", encoding="utf-8")
        print(f"Created {output} with {size} words")


if __name__ == "__main__":
    main()
