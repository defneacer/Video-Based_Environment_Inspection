"""Group per-frame video decisions into human-readable alert intervals."""

import argparse
import json
from pathlib import Path


ALERTS = {"STOP_AND_INSPECT", "SLOW_AND_INSPECT"}


def timestamp(seconds: float) -> str:
    total_ms = round(seconds * 1000)
    hours, remainder = divmod(total_ms, 3_600_000)
    minutes, remainder = divmod(remainder, 60_000)
    secs, millis = divmod(remainder, 1000)
    return f"{hours:02}:{minutes:02}:{secs:02}.{millis:03}"


def summarize(decisions: list[dict], fps: float) -> dict:
    events = []
    current = None
    for decision in decisions:
        frame_id = int(decision["frame_id"])
        recommendation = decision.get("recommendation", "MONITOR")
        if recommendation not in ALERTS:
            if current is not None:
                events.append(current)
                current = None
            continue

        if current is None or frame_id != current["end_frame"] + 1:
            if current is not None:
                events.append(current)
            start_time = (frame_id - 1) / fps
            current = {
                "start_frame": frame_id,
                "end_frame": frame_id,
                "start_seconds": round(start_time, 3),
                "end_seconds": round(frame_id / fps, 3),
                "start_time": timestamp(start_time),
                "end_time": timestamp(frame_id / fps),
                "recommendations": set(),
                "object_types": set(),
                "max_confidence": 0.0,
            }

        current["end_frame"] = frame_id
        current["end_seconds"] = round(frame_id / fps, 3)
        current["end_time"] = timestamp(frame_id / fps)
        current["recommendations"].add(recommendation)
        for candidate in decision.get("candidates", []):
            if candidate.get("type"):
                current["object_types"].add(candidate["type"])
            try:
                current["max_confidence"] = max(
                    current["max_confidence"], float(candidate.get("confidence", 0))
                )
            except (TypeError, ValueError):
                pass

    if current is not None:
        events.append(current)

    normalized = []
    for number, event in enumerate(events, start=1):
        start = event["start_frame"]
        end = event["end_frame"]
        normalized.append({
            "event_id": number,
            "start_frame": start,
            "end_frame": end,
            "duration_seconds": round((end - start + 1) / fps, 3),
            "start_seconds": event["start_seconds"],
            "end_seconds": event["end_seconds"],
            "start_time": event["start_time"],
            "end_time": event["end_time"],
            "recommendations": sorted(event["recommendations"]),
            "object_types": sorted(event["object_types"]),
            "max_confidence": round(event["max_confidence"], 4),
        })

    return {
        "source_video": decisions[0].get("source_video", "") if decisions else "",
        "fps": fps,
        "processed_frames": len(decisions),
        "alert_event_count": len(normalized),
        "events": normalized,
    }


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Turn frame-by-frame alerts into time ranges."
    )
    parser.add_argument("--decisions", type=Path, required=True,
                        help="The *_decisions.jsonl file to summarize.")
    parser.add_argument("--fps", type=float, required=True,
                        help="Video frame rate, such as 24 or 30.")
    parser.add_argument("--output", type=Path,
                        help="Where to save the summary (defaults to *_events.json).")
    args = parser.parse_args()
    if args.fps <= 0:
        raise ValueError("--fps must be greater than 0.")

    decisions = []
    with args.decisions.open(encoding="utf-8") as file:
        for line_number, line in enumerate(file, start=1):
            if not line.strip():
                continue
            try:
                decision = json.loads(line)
                if "frame_id" not in decision:
                    raise ValueError("frame_id is missing")
                decisions.append(decision)
            except (json.JSONDecodeError, ValueError) as error:
                raise ValueError(f"Line {line_number} is not a valid decision: {error}") from error

    result = summarize(decisions, args.fps)
    output = args.output or args.decisions.with_name(
        f"{args.decisions.stem.replace('_decisions', '')}_events.json"
    )
    output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n",
                      encoding="utf-8")
    print(f"Found {result['alert_event_count']} alert(s) in "
          f"{result['processed_frames']} frames. Saved the summary to {output}")
    for event in result["events"]:
        objects = ", ".join(event["object_types"]) or "unspecified object"
        print(f"- {event['start_time']} to {event['end_time']}: {objects} "
              f"for {event['duration_seconds']:.2f}s")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(f"Could not make the summary: {error}") from error
