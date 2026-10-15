import json
import os
import time
from pathlib import Path
import cv2
import numpy as np

HORIZONTAL_RANGE = 700
FRAME_DELAY_SECONDS = 0.05
OUTPUT_PATH = Path(__file__).resolve().parents[1] / "cpp" / "detections.json"
ROBOT_STATE_PATH = OUTPUT_PATH.with_name("robot_state.json")
MAP_CELL_SIZE = 68
PERSON_MIN_X = 30
PERSON_MAX_X = HORIZONTAL_RANGE - PERSON_MIN_X

def get_horizontal_position(center_x):
    if center_x < HORIZONTAL_RANGE / 3:
        return "LEFT"
    if center_x > HORIZONTAL_RANGE * 2 / 3:
        return "RIGHT"
    return "CENTER"

def make_detection(kind, color, center_x, distance):
    return {
        "type": kind,
        "color": color,
        "center_x": center_x,
        "horizontal_position": get_horizontal_position(center_x),
        "distance": distance,
    }

def load_world_map():
    """Load the same map used by the C++ simulator."""
    map_path = OUTPUT_PATH.parent / "world_map.json"
    with map_path.open("r", encoding="utf-8") as file:
        world = json.load(file)
    if (not isinstance(world, list) or not world or
            any(not isinstance(row, str) for row in world) or
            len({len(row) for row in world}) != 1):
        raise ValueError(f"Invalid world map in {map_path}")
    return world


MAP = load_world_map()

def write_detections(detections):
    temporary_path = OUTPUT_PATH.with_suffix(".tmp")
    with temporary_path.open("w", encoding="utf-8") as file:
        json.dump(detections, file, separators=(",", ":"))

    last_error = None
    for _ in range(10):
        try:
            os.replace(temporary_path, OUTPUT_PATH)
            return
        except PermissionError as error:
            last_error = error
            time.sleep(0.02)

    raise PermissionError(
        f"Could not update {OUTPUT_PATH}; the file may be locked by C++."
    ) from last_error

def read_robot_state():
    # C++ writes beside an existing state file, or to its working directory
    # when no state file exists yet. Support both project-root launch modes.
    candidate_paths = (ROBOT_STATE_PATH, OUTPUT_PATH.parent.parent / "robot_state.json")
    for state_path in candidate_paths:
        try:
            with state_path.open("r", encoding="utf-8") as file:
                state = json.load(file)
        except (FileNotFoundError, json.JSONDecodeError, OSError):
            continue

        if not isinstance(state, dict):
            continue
        x = state.get("x")
        y = state.get("y")
        if (type(x) is not int or type(y) is not int or
                not (0 <= x < len(MAP[0]) and 0 <= y < len(MAP))):
            continue
        return state

    return None

def draw_robot_map(state):
    margin, header, footer = 24, 76, 92
    map_width = len(MAP[0]) * MAP_CELL_SIZE
    map_height = len(MAP) * MAP_CELL_SIZE
    canvas = np.full(
        (header + map_height + footer, map_width + margin * 2, 3),
        (25, 31, 43), dtype=np.uint8,
    )

    cv2.putText(canvas, "LIVE POSITION", (margin, 59),
                cv2.FONT_HERSHEY_SIMPLEX, 0.43, (150, 166, 188), 1, cv2.LINE_AA)

    for row, map_line in enumerate(MAP):
        for column, cell in enumerate(map_line):
            left = margin + column * MAP_CELL_SIZE
            top = header + row * MAP_CELL_SIZE
            color = (65, 76, 94) if cell == "#" else (43, 53, 68)
            if cell == "B":
                color = (39, 112, 100)
            cv2.rectangle(canvas, (left + 2, top + 2),
                          (left + MAP_CELL_SIZE - 2, top + MAP_CELL_SIZE - 2),
                          color, -1, cv2.LINE_AA)
            if cell == "B":
                cv2.putText(canvas, "GOAL", (left + 8, top + 40),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.45, (190, 255, 226),
                            1, cv2.LINE_AA)
            elif cell == "#":
                cv2.line(canvas, (left + 18, top + 18),
                         (left + MAP_CELL_SIZE - 18, top + MAP_CELL_SIZE - 18),
                         (91, 102, 119), 2, cv2.LINE_AA)

    if state is None:
        cv2.putText(canvas, "Waiting for robot state...", (margin, header + map_height + 36),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.55, (180, 190, 205), 1, cv2.LINE_AA)
        return canvas

    column, row = state["x"], state["y"]
    center = (margin + column * MAP_CELL_SIZE + MAP_CELL_SIZE // 2,
              header + row * MAP_CELL_SIZE + MAP_CELL_SIZE // 2)
    direction = state.get("direction", "NORTH")
    offsets = {"NORTH": (0, -19), "EAST": (19, 0),
               "SOUTH": (0, 19), "WEST": (-19, 0)}
    cv2.circle(canvas, center, 23, (255, 176, 74), -1, cv2.LINE_AA)
    if direction in offsets:
        dx, dy = offsets[direction]
        cv2.arrowedLine(canvas, center, (center[0] + dx, center[1] + dy),
                        (255, 255, 255), 3, cv2.LINE_AA, tipLength=0.55)

    footer_y = header + map_height
    battery = state.get("battery", "?")
    cv2.putText(canvas, f"POS  {column}, {row}    {direction}",
                (margin, footer_y + 32), cv2.FONT_HERSHEY_SIMPLEX,
                0.52, (230, 237, 246), 1, cv2.LINE_AA)
    cv2.putText(canvas, f"BATTERY  {battery}%", (margin, footer_y + 68),
                cv2.FONT_HERSHEY_SIMPLEX, 0.48, (170, 184, 202), 1, cv2.LINE_AA)
    if isinstance(battery, int):
        bar_left, bar_top, bar_width = margin + 160, footer_y + 55, 210
        cv2.rectangle(canvas, (bar_left, bar_top), (bar_left + bar_width, bar_top + 12),
                      (61, 73, 91), -1)
        fill = int(bar_width * max(0, min(100, battery)) / 100)
        bar_color = (80, 190, 120) if battery > 20 else (70, 80, 235)
        if fill:
            cv2.rectangle(canvas, (bar_left, bar_top), (bar_left + fill, bar_top + 12),
                          bar_color, -1)
    return canvas


def main():
    OUTPUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    person_x = PERSON_MIN_X
    direction = 1
    simulation_started_at = time.monotonic()
    session_id = str(time.time_ns())
    frame_id = 0

    print(f"Writing simulated detections to {OUTPUT_PATH}")
    print("Press Ctrl+C to stop.")

    try:
        while True:
            phase_seconds = (time.monotonic() - simulation_started_at) % 12 
            person_visible = 5 <= phase_seconds < 8
            # Person is visible between 5 and 8 seconds of the cycle

            detections = [
                make_detection("BOX", "RED", 150, "NEAR"),
                make_detection("BOTTLE", "BLUE", 300, "FAR"),
                make_detection("CHAIR", "GREEN", 550, "NEAR"),
            ]
            if person_visible:
                detections.insert(
                    0, make_detection("PERSON", "ORANGE", person_x, "NEAR")
                )
            frame_id += 1
            write_detections({
                "session_id": session_id,
                "frame_id": frame_id,
                "captured_at_ms": time.time_ns() // 1_000_000,
                "detections": detections,
            })

            if person_visible:
                person_x += direction * 8
                if person_x >= PERSON_MAX_X:
                    person_x = PERSON_MAX_X
                    direction = -1
                elif person_x <= PERSON_MIN_X:
                    person_x = PERSON_MIN_X
                    direction = 1

            cv2.imshow("Robot Movement", draw_robot_map(read_robot_state()))
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
            time.sleep(FRAME_DELAY_SECONDS)
    except KeyboardInterrupt:
        print("\nRobot simulation stopped.")
    finally:
        cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
