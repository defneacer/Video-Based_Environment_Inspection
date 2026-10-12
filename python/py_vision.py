import json
import os
import time
from pathlib import Path

import cv2
import numpy as np


IMAGE_WIDTH = 700
IMAGE_HEIGHT = 500
FRAME_DELAY_SECONDS = 0.1
PERSON_WIDTH = 60
PERSON_HEIGHT = 160
OUTPUT_PATH = Path(__file__).resolve().parents[1] / "cpp" / "detections.json"
ROBOT_STATE_PATH = OUTPUT_PATH.with_name("robot_state.json")
MAP = [
    ".......",
    ".##....",
    "....#..",
    ".......",
    "..#....",
    ".....#B",
    ".......",
]
MAP_CELL_SIZE = 60


def get_horizontal_position(center_x):
    if center_x < IMAGE_WIDTH / 3:
        return "LEFT"
    if center_x > IMAGE_WIDTH * 2 / 3:
        return "RIGHT"
    return "CENTER"


def estimate_distance(area):
    if area > 8000:
        return "NEAR"
    if area > 3000:
        return "MEDIUM"
    return "FAR"


def write_detections(detections):
    temporary_path = OUTPUT_PATH.with_suffix(".tmp")
    with temporary_path.open("w", encoding="utf-8") as file:
        json.dump(detections, file, indent=4)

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
    try:
        with ROBOT_STATE_PATH.open("r", encoding="utf-8") as file:
            return json.load(file)
    except (FileNotFoundError, json.JSONDecodeError):
        return None


def draw_robot_map(state):
    map_height = len(MAP) * MAP_CELL_SIZE
    map_width = len(MAP[0]) * MAP_CELL_SIZE
    canvas = np.full((map_height, map_width, 3), (235, 235, 235), dtype=np.uint8)

    for row, map_line in enumerate(MAP):
        for column, cell in enumerate(map_line):
            left = column * MAP_CELL_SIZE
            top = row * MAP_CELL_SIZE
            color = (65, 65, 65) if cell == "#" else (235, 235, 235)
            cv2.rectangle(
                canvas,
                (left, top),
                (left + MAP_CELL_SIZE, top + MAP_CELL_SIZE),
                color,
                -1,
            )
            cv2.rectangle(
                canvas,
                (left, top),
                (left + MAP_CELL_SIZE, top + MAP_CELL_SIZE),
                (180, 180, 180),
                1,
            )

    if state is None:
        cv2.putText(
            canvas,
            "Waiting for C++ robot...",
            (20, 30),
            cv2.FONT_HERSHEY_SIMPLEX,
            0.7,
            (0, 0, 0),
            2,
        )
        return canvas

    column = int(state.get("x", 0))
    row = int(state.get("y", 0))
    center_x = column * MAP_CELL_SIZE + MAP_CELL_SIZE // 2
    center_y = row * MAP_CELL_SIZE + MAP_CELL_SIZE // 2
    cv2.circle(canvas, (center_x, center_y), 20, (255, 140, 0), -1)
    cv2.putText(
        canvas,
        str(state.get("direction", "?")),
        (center_x - 28, center_y + 5),
        cv2.FONT_HERSHEY_SIMPLEX,
        0.45,
        (255, 255, 255),
        1,
    )
    cv2.putText(
        canvas,
        f"Robot ({column},{row})  Battery: {state.get('battery', '?')}%",
        (10, map_height - 12),
        cv2.FONT_HERSHEY_SIMPLEX,
        0.55,
        (0, 0, 0),
        2,
    )
    return canvas


def main():
    OUTPUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    person_x = PERSON_WIDTH // 2
    direction = 1

    print(f"Writing live test detections to {OUTPUT_PATH}")
    print("Press Ctrl+C to stop.")

    try:
        while True:
            image = np.full(
                (IMAGE_HEIGHT, IMAGE_WIDTH, 3),
                (240, 240, 240),
                dtype=np.uint8,
            )

            person_y = (IMAGE_HEIGHT - PERSON_HEIGHT) // 2
            person_left = person_x - PERSON_WIDTH // 2
            person_top = person_y
            person_area = PERSON_WIDTH * PERSON_HEIGHT

            cv2.rectangle(
                image,
                (person_left, person_top),
                (person_left + PERSON_WIDTH, person_top + PERSON_HEIGHT),
                (0, 0, 255),
                -1,
            )

            detection = {
                "type": "PERSON",
                "color": "RED",
                "center_x": person_x,
                "center_y": person_y + PERSON_HEIGHT // 2,
                "area": person_area,
                "width": PERSON_WIDTH,
                "height": PERSON_HEIGHT,
                "horizontal_position": get_horizontal_position(person_x),
                "distance": estimate_distance(person_area),
            }

            static_detections = [
                {
                    "type": "BOX",
                    "color": "RED",
                    "center_x": 150,
                    "center_y": 150,
                    "area": 10000,
                    "width": 100,
                    "height": 100,
                    "horizontal_position": get_horizontal_position(150),
                    "distance": estimate_distance(10000),
                },
                {
                    "type": "BOTTLE",
                    "color": "BLUE",
                    "center_x": 300,
                    "center_y": 100,
                    "area": 2827,
                    "width": 60,
                    "height": 60,
                    "horizontal_position": get_horizontal_position(300),
                    "distance": estimate_distance(2827),
                },
                {
                    "type": "CHAIR",
                    "color": "GREEN",
                    "center_x": 550,
                    "center_y": 350,
                    "area": 10000,
                    "width": 100,
                    "height": 100,
                    "horizontal_position": get_horizontal_position(550),
                    "distance": estimate_distance(10000),
                },
            ]
            write_detections([detection, *static_detections])

            cv2.rectangle(image, (100, 100), (200, 200), (0, 0, 255), -1)
            cv2.circle(image, (300, 100), 30, (255, 0, 0), -1)
            cv2.rectangle(image, (500, 300), (600, 400), (0, 255, 0), -1)

            cv2.rectangle(
                image,
                (person_left, person_top),
                (person_left + PERSON_WIDTH, person_top + PERSON_HEIGHT),
                (0, 0, 0),
                2,
            )
            cv2.putText(
                image,
                "BOX",
                (100, 90),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.7,
                (0, 0, 0),
                2,
            )
            cv2.putText(
                image,
                "BOTTLE",
                (265, 65),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.7,
                (0, 0, 0),
                2,
            )
            cv2.putText(
                image,
                "CHAIR",
                (500, 290),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.7,
                (0, 0, 0),
                2,
            )
            cv2.putText(
                image,
                f"PERSON {detection['horizontal_position']}",
                (person_left, person_top - 10),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.7,
                (0, 0, 0),
                2,
            )

            person_x += direction * 8
            if person_x >= IMAGE_WIDTH - PERSON_WIDTH // 2:
                person_x = IMAGE_WIDTH - PERSON_WIDTH // 2
                direction = -1
            elif person_x <= PERSON_WIDTH // 2:
                person_x = PERSON_WIDTH // 2
                direction = 1

            cv2.imshow("Virtual Camera", image)
            cv2.imshow("Robot Movement", draw_robot_map(read_robot_state()))
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
            time.sleep(FRAME_DELAY_SECONDS)
    except KeyboardInterrupt:
        print("\nVirtual camera stopped.")
    finally:
        cv2.destroyAllWindows()


if __name__ == "__main__":
    main()