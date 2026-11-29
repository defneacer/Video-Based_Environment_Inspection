"""Compare C++ per-frame decisions against human-labeled video frames."""

import argparse
import csv
import json
from pathlib import Path


def parse_bool(value: str) -> bool:
    normalized = value.strip().lower()
    if normalized in {"1", "true", "yes", "y"}:
        return True
    if normalized in {"0", "false", "no", "n"}:
        return False
    raise ValueError(f"Use true or false in the labels CSV, not {value!r}.")


def ratio(numerator: int, denominator: int) -> float | None:
    return round(numerator / denominator, 4) if denominator else None


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Compare the results with frames labeled by a person."
    )
    parser.add_argument("--decisions", type=Path, required=True,
                        help="The *_decisions.jsonl file from the video run.")
    parser.add_argument("--labels", type=Path, required=True,
                        help="CSV with frame_id and obstacle_present columns.")
    parser.add_argument("--output", type=Path,
                        help="Optional file for saving the scores.")
    args = parser.parse_args()

    decisions = {}
    with args.decisions.open(encoding="utf-8") as file:
        for line_number, line in enumerate(file, start=1):
            if not line.strip():
                continue
            decision = json.loads(line)
            decisions[int(decision["frame_id"])] = decision

    true_positive = false_positive = false_negative = true_negative = 0
    labeled_frames = 0
    with args.labels.open(newline="", encoding="utf-8-sig") as file:
        reader = csv.DictReader(file)
        if not {"frame_id", "obstacle_present"}.issubset(reader.fieldnames or []):
            raise ValueError("The CSV needs frame_id and obstacle_present columns.")
        for label in reader:
            frame_id = int(label["frame_id"])
            if frame_id not in decisions:
                raise ValueError(f"There is no decision for frame {frame_id}.")
            expected = parse_bool(label["obstacle_present"])
            actual = decisions[frame_id]["recommendation"] != "MONITOR"
            labeled_frames += 1
            if actual and expected:
                true_positive += 1
            elif actual and not expected:
                false_positive += 1
            elif expected:
                false_negative += 1
            else:
                true_negative += 1

    if labeled_frames == 0:
        raise ValueError("The labels CSV has no labeled frames yet.")

    metrics = {
        "labeled_frames": labeled_frames,
        "true_positive": true_positive,
        "false_positive": false_positive,
        "false_negative": false_negative,
        "true_negative": true_negative,
        "precision": ratio(true_positive, true_positive + false_positive),
        "recall": ratio(true_positive, true_positive + false_negative),
        "specificity": ratio(true_negative, true_negative + false_positive),
        "accuracy": ratio(true_positive + true_negative, labeled_frames),
    }
    print(json.dumps(metrics, indent=2))
    if args.output:
        args.output.write_text(json.dumps(metrics, indent=2) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, json.JSONDecodeError) as error:
        raise SystemExit(f"Could not compare the labels: {error}") from error
