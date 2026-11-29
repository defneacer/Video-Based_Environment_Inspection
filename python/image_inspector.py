"""Run YOLO on photos or a live camera and pass detections to C++ when requested."""

import argparse
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

import cv2
from ultralytics import YOLO

from summarize_decisions import summarize


PROJECT_ROOT = Path(__file__).resolve().parents[1]
IMAGE_DIR = PROJECT_ROOT / "data" / "images"
VIDEO_DIR = PROJECT_ROOT / "data" / "videos"
RESULTS_DIR = PROJECT_ROOT / "data" / "results"
DEFAULT_MODEL = "yolo11n.pt"
DISPLAY_LABELS = {
    "STOP_AND_INSPECT": "Check ahead",
    "SLOW_AND_INSPECT": "Possible obstacle nearby",
    "MONITOR": "No alert",
}


def find_default_images() -> list[Path]:
    images = sorted(
        (path for path in IMAGE_DIR.iterdir()
         if path.is_file() and path.suffix.lower() in {".jpg", ".jpeg", ".png"}),
        key=lambda path: path.name.lower(),
    )
    if not images:
        raise FileNotFoundError(
            f"No photos found in {IMAGE_DIR}. Add one, or pass --image <path>."
        )
    return images


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Find objects in photos or video and save the results."
    )
    parser.add_argument(
        "--image", type=Path,
        help="Photo to inspect. If omitted, uses every photo in data/images.",
    )
    parser.add_argument(
        "--model", default=DEFAULT_MODEL,
        help=f"YOLO model file or name (default: {DEFAULT_MODEL}).",
    )
    parser.add_argument(
        "--confidence", type=float, default=0.35,
        help="Minimum confidence for a detection (default: 0.35).",
    )
    parser.add_argument(
        "--camera", type=int,
        help="Use a live camera instead of photo files.",
    )
    parser.add_argument(
        "--video", type=Path,
        help="Video file to inspect.",
    )
    parser.add_argument(
        "--no-display", action="store_true",
        help="Run without opening a preview window.",
    )
    parser.add_argument(
        "--cpp-engine", type=Path, help=argparse.SUPPRESS,
    )
    return parser.parse_args()


def get_detections(prediction, width: int) -> list[dict]:
    detections = []
    for box in prediction.boxes:
        x1, y1, x2, y2 = (int(value) for value in box.xyxy[0].tolist())
        center_x = (x1 + x2) / 2
        horizontal_position = (
            "LEFT" if center_x < width / 3 else
            "RIGHT" if center_x > width * 2 / 3 else "CENTER"
        )
        class_id = int(box.cls[0].item())
        detections.append({
            "type": prediction.names[class_id],
            "confidence": round(float(box.conf[0].item()), 4),
            "bounding_box": {"x1": x1, "y1": y1, "x2": x2, "y2": y2},
            "horizontal_position": horizontal_position,
        })
    return detections


def make_report(prediction, image, model_name: str, *, source_image: str = "",
                source_camera: int = -1, source_video: str = "",
                frame_id: int = 0) -> dict:
    height, width = image.shape[:2]
    return {
        "source_image": source_image,
        "source_camera": source_camera,
        "source_video": source_video,
        "frame_id": frame_id,
        "model": model_name,
        "captured_at": datetime.now(timezone.utc).isoformat(),
        "image_size": {"width": width, "height": height},
        "detections": get_detections(prediction, width),
    }


def render_annotated_frame(prediction, decision: dict):
    """Draw detections and a readable decision/reason banner on one frame."""
    frame = prediction.plot()
    height, width = frame.shape[:2]
    recommendation = decision.get("recommendation", "MONITOR")
    colors = {
        "STOP_AND_INSPECT": (0, 0, 190),
        "SLOW_AND_INSPECT": (0, 125, 210),
        "MONITOR": (45, 105, 45),
    }
    color = colors.get(recommendation, (70, 70, 70))
    scale = max(0.65, min(width / 1500, 1.5))
    thickness = max(2, round(scale * 2))
    banner_height = max(72, round(height * 0.045))
    cv2.rectangle(frame, (0, 0), (width, banner_height), color, -1)

    candidates = decision.get("candidates", [])
    if candidates:
        seen = set()
        details = []
        for candidate in candidates:
            label = candidate.get("type", "object")
            position = candidate.get("horizontal_position", "")
            key = (label, position)
            if key in seen:
                continue
            seen.add(key)
            details.append(f"{label} {position.lower()}")
        reason = ", ".join(details[:4])
        if len(details) > 4:
            reason += f", +{len(details) - 4} more"
        message = f"{DISPLAY_LABELS.get(recommendation, 'Please check')}: {reason}"
    else:
        message = DISPLAY_LABELS.get(recommendation, "No alert")

    cv2.putText(
        frame, message, (round(16 * scale), round(banner_height * 0.68)),
        cv2.FONT_HERSHEY_SIMPLEX, scale, (255, 255, 255), thickness,
        cv2.LINE_AA,
    )
    footer = "Image-based alert only - distance is not measured"
    cv2.putText(
        frame, footer, (round(14 * scale), height - round(14 * scale)),
        cv2.FONT_HERSHEY_SIMPLEX, scale * 0.62, (255, 255, 255),
        max(1, thickness - 1), cv2.LINE_AA,
    )
    return frame


def run_video_stream(args: argparse.Namespace, model, capture,
                     *, camera_index: int | None = None,
                     video_path: Path | None = None) -> int:
    if not args.cpp_engine:
        raise ValueError("For camera or video, start the analysis with run_analysis.py.")

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    is_camera = camera_index is not None
    label = f"camera_{camera_index}" if is_camera else video_path.stem
    decisions_path = RESULTS_DIR / f"{label}_decisions.jsonl"
    video_writer = None
    engine = None
    frame_id = 0
    source_fps = 0.0
    try:
        if video_path is not None:
            fps = capture.get(cv2.CAP_PROP_FPS)
            if not fps or fps <= 0:
                fps = 30.0
            source_fps = fps
            frame_width = int(capture.get(cv2.CAP_PROP_FRAME_WIDTH))
            frame_height = int(capture.get(cv2.CAP_PROP_FRAME_HEIGHT))
            video_output = RESULTS_DIR / f"{video_path.stem}_annotated.mp4"
            video_writer = cv2.VideoWriter(
                str(video_output), cv2.VideoWriter_fourcc(*"mp4v"), fps,
                (frame_width, frame_height),
            )
            if not video_writer.isOpened():
                raise OSError(f"Could not save the marked-up video: {video_output}")

        engine = subprocess.Popen(
            [str(args.cpp_engine.resolve()), "--stream"],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            bufsize=1,
        )
        with decisions_path.open("w", encoding="utf-8") as decisions_file:
            if is_camera:
                print(f"Camera {camera_index} is running. Press q to stop.")
            else:
                print(f"Processing video: {video_path}")
                print(f"Marked-up video will be saved to {video_output}")
            print(f"Frame-by-frame results will be saved to {decisions_path}")
            while True:
                ok, image = capture.read()
                if not ok:
                    if is_camera:
                        raise OSError(f"No video frame came from camera {camera_index}.")
                    break
                frame_id += 1
                prediction = model.predict(
                    source=image, conf=args.confidence, verbose=False
                )[0]
                report = make_report(
                    prediction, image, args.model,
                    source_camera=camera_index if is_camera else -1,
                    source_video=str(video_path) if video_path else "",
                    frame_id=frame_id,
                )

                engine.stdin.write(json.dumps(report, ensure_ascii=True) + "\n")
                engine.stdin.flush()
                response = engine.stdout.readline()
                if not response:
                    raise RuntimeError("The C++ decision program stopped unexpectedly.")
                decision = json.loads(response)
                if "error" in decision:
                    raise RuntimeError(f"The C++ program reported an error: {decision['error']}")
                decisions_file.write(json.dumps(decision, ensure_ascii=True) + "\n")
                decisions_file.flush()

                if frame_id == 1 or frame_id % 15 == 0:
                    print(
                        f"Frame {frame_id}: {DISPLAY_LABELS.get(decision['recommendation'], 'Please check').lower()} "
                        f"({decision['candidate_count']} possible object(s))."
                    )

                if not args.no_display:
                    preview = render_annotated_frame(prediction, decision)
                    cv2.imshow("YOLO + C++ robot perception", preview)
                    if cv2.waitKey(1) & 0xFF == ord("q"):
                        break
                elif video_writer is not None:
                    preview = render_annotated_frame(prediction, decision)
                if video_writer is not None:
                    video_writer.write(preview)
    finally:
        capture.release()
        if video_writer is not None:
            video_writer.release()
        cv2.destroyAllWindows()
        if engine is not None:
            if engine.stdin:
                engine.stdin.close()
            engine.wait(timeout=10)
    if video_path is not None:
        print(f"Finished: checked {frame_id} frame(s). Marked-up video: {video_output}")
        events_path = RESULTS_DIR / f"{video_path.stem}_events.json"
        with decisions_path.open(encoding="utf-8") as decisions_file:
            decisions = [json.loads(line) for line in decisions_file if line.strip()]
        summary = summarize(decisions, source_fps)
        events_path.write_text(
            json.dumps(summary, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
        print(f"Alert summary ({summary['alert_event_count']} alert(s)): {events_path}")
        for event in summary["events"]:
            objects = ", ".join(event["object_types"]) or "unspecified object"
            print(f"- {event['start_time']} to {event['end_time']}: {objects} "
                  f"({event['duration_seconds']:.2f}s)")
    return 0


def main() -> int:
    args = parse_args()
    if not 0 < args.confidence <= 1:
        raise ValueError("--confidence must be above 0 and no higher than 1.")

    input_modes = sum((args.image is not None, args.camera is not None, args.video is not None))
    if input_modes > 1:
        raise ValueError("Choose one input: --image, --camera, or --video.")

    if args.video is not None:
        video_path = args.video.expanduser().resolve()
        if not video_path.is_file():
            raise FileNotFoundError(f"Video not found: {video_path}")
        capture = cv2.VideoCapture(str(video_path))
        if not capture.isOpened():
            capture.release()
            raise OSError(f"Could not open the video: {video_path}")
        return run_video_stream(args, YOLO(args.model), capture, video_path=video_path)

    if args.camera is not None:
        capture = cv2.VideoCapture(args.camera)
        if not capture.isOpened():
            capture.release()
            raise OSError(f"Could not connect to camera {args.camera}.")
        return run_video_stream(args, YOLO(args.model), capture,
                                camera_index=args.camera)

    model = YOLO(args.model)

    image_paths = [args.image.expanduser().resolve()] if args.image else find_default_images()
    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    for image_path in image_paths:
        if not image_path.is_file():
            raise FileNotFoundError(f"Photo not found: {image_path}")
        image = cv2.imread(str(image_path))
        if image is None:
            raise ValueError(f"Could not open the photo: {image_path}")
        prediction = model.predict(
            source=image, conf=args.confidence, verbose=False
        )[0]
        report = make_report(prediction, image, args.model,
                             source_image=str(image_path))
        detections = report["detections"]
        annotated = prediction.plot()
        image_output = RESULTS_DIR / f"{image_path.stem}_detections.jpg"
        json_output = RESULTS_DIR / f"{image_path.stem}_detections.json"
        if not cv2.imwrite(str(image_output), annotated):
            raise OSError(f"Could not save the marked-up photo: {image_output}")

        json_output.write_text(
            json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8"
        )

        print(f"{image_path.name}: found {len(detections)} object(s)")
        for item in detections:
            print(
                f"- {item['type']} ({item['confidence']:.0%} confidence), "
                f"on the {item['horizontal_position'].lower()}"
            )
        print(f"  Marked-up photo: {image_output}")
        print(f"  Detection data:  {json_output}")
    print("A regular photo cannot tell us an object's exact distance.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (FileNotFoundError, ValueError, OSError, RuntimeError,
            subprocess.SubprocessError) as error:
        raise SystemExit(f"Could not finish: {error}") from error
