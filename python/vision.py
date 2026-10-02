import cv2
import numpy as np
import matplotlib.pyplot as plt
import json 

image = np.zeros((500, 700, 3), dtype=np.uint8)

image[:] = (240, 240, 240) 

# Virtual objects
cv2.rectangle(image, (100, 100), (200, 200), (0, 0, 255), -1)   # RED
cv2.circle(image, (300, 100), 30, (255, 0, 0), -1)            # BLUE (test)
cv2.rectangle(image, (500, 300), (600, 400), (0, 255, 0), -1)   # GREEN

hsv = cv2.cvtColor(image, cv2.COLOR_BGR2HSV)

colors = {

    "RED": [
        (np.array([0, 100, 100]), np.array([10, 255, 255])),
        (np.array([170, 100, 100]), np.array([180, 255, 255]))
    ],

    "BLUE": [
        (np.array([100, 100, 100]), np.array([130, 255, 255]))
    ],

    "GREEN": [
        (np.array([40, 100, 100]), np.array([80, 255, 255]))
    ]
}

def detect_color(hsv_image, color_name, ranges):

    mask = np.zeros(hsv_image.shape[:2], dtype=np.uint8)

    for lower, upper in ranges:
        current_mask = cv2.inRange(
            hsv_image,
            lower,
            upper
        )

        mask = cv2.bitwise_or(mask, current_mask)

    contours, _ = cv2.findContours(
        mask,
        cv2.RETR_EXTERNAL,
        cv2.CHAIN_APPROX_SIMPLE
    )

    detected_objects = []

    for contour in contours:

        area = cv2.contourArea(contour)
        if area < 100:
            continue

        x, y, width, height = cv2.boundingRect(contour)

        center_x = x + width // 2
        center_y = y + height // 2

        detected_objects.append({
            "color": color_name,
            "center": (center_x, center_y),
            "area": area,
            "width": width,
            "height": height,
            "contour": contour
        })

    return detected_objects

def get_horizontal_position(center_x, image_width):

    left_limit = image_width / 3
    right_limit = image_width * 2 / 3

    if center_x < left_limit:
        return "LEFT"
    elif center_x > right_limit:
        return "RIGHT"
    else:
        return "CENTER"

def estimate_distance(area):
    if area > 8000:
        return "NEAR"
    elif area > 3000:
        return "MEDIUM"
    else:
        return "FAR"


all_detected_objects = []

for color_name, ranges in colors.items():

    detected_objects = detect_color(
        hsv,
        color_name,
        ranges
    )

    for detected_object in detected_objects:

        position = get_horizontal_position(
            detected_object["center"][0],
            image.shape[1]
        )

        distance = estimate_distance(detected_object["area"])

        detected_object["horizontal_position"] = position
        detected_object["distance"] = distance

        all_detected_objects.append(detected_object)

robot_data = []

for obj in all_detected_objects:

    robot_object = {
        "color" : obj["color"],
        "center_x" : obj["center"][0],
        "center_y" : obj["center"][1],  
        "area" : obj["area"],
        "width" : obj["width"],
        "height" : obj["height"],
        "horizontal_position" : obj["horizontal_position"],
        "distance" : obj["distance"]
    }
    robot_data.append(robot_object)

with open("detections.json", "w", encoding="utf-8") as file:
    json.dump(robot_data, file, indent=4)

print("data saved to json file")

result = image.copy()

for detected_object in all_detected_objects:

    x_center, y_center = detected_object["center"]

    width = detected_object["width"]
    height = detected_object["height"]

    x = x_center - width // 2
    y = y_center - height // 2

    # Draw a box around the object
    cv2.rectangle(
        result,
        (x, y),
        (x + width, y + height),
        (0, 0, 0),
        2
    )
    # Center
    cv2.circle(
        result,
        (x_center, y_center),
        5,
        (0, 0, 0),
        -1
    )

    # Color label
    cv2.putText(
        result,
        detected_object["color"],
        (x, y - 10),
        cv2.FONT_HERSHEY_SIMPLEX,
        0.7,
        (0, 0, 0),
        2
    )

result_rgb = cv2.cvtColor(
    result,
    cv2.COLOR_BGR2RGB
)
plt.figure(figsize=(10, 7))
plt.imshow(result_rgb)
plt.axis("off")
plt.show()