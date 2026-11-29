# Real camera perception with Python, YOLO, and C++

Install the Python dependencies once:

```powershell
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

For saved photos, place JPG/PNG files in `data/images/` and run the full
Python + C++ pipeline from the project root:

```powershell
.\.venv\Scripts\python.exe run_analysis.py
```

For one photo only:

```powershell
.\.venv\Scripts\python.exe run_analysis.py --image data\images\room.jpg
```

For a live camera connected to this computer, use its OpenCV camera index
(usually `0`). Press `q` in the preview window to stop:

```powershell
.\.venv\Scripts\python.exe run_analysis.py --camera 0
```

For an MP4, place it in `data/videos/` and pass its filename:

```powershell
.\.venv\Scripts\python.exe run_analysis.py --video data\videos\hallway.mp4
```

The annotated video is saved as `data/results/hallway_annotated.mp4`; C++
per-frame decisions are saved as `data/results/hallway_decisions.jsonl`. A
grouped alert timeline is also saved as `data/results/hallway_events.json`,
with start/end times, duration, detected object types, and maximum confidence.
Press `q` in the preview to stop early, or add `--no-display` to process without
opening a window.

To regenerate the timeline from an existing decision file, pass the source
video's FPS:

```powershell
.\.venv\Scripts\python.exe python\summarize_decisions.py `
  --decisions data\results\hallway_decisions.jsonl --fps 24
```

Python captures frames and runs YOLO. `cpp/robot_vision.cpp` consumes each
frame's detections and returns a recommendation such as `STOP_AND_INSPECT`.
For streaming input, C++ smooths recommendations over five frames and requires
two matching votes before activating an alert.
For a camera session, per-frame decisions are written to
`data/results/camera_decisions.jsonl`. Photo annotations and decision JSON
files are also written to `data/results/`.

This is a perception and decision prototype, not motor control. RGB camera
data does not give reliable distance or robot position by itself. The C++
engine therefore always sets `motion_permitted` to `false`. Connecting a
depth/range sensor and odometry, then validating on the intended robot, is
required before adding motion commands. A sensor adapter can add this optional
field to each detection report:

```json
"robot_state": {
  "pose": {"x_m": 0.0, "y_m": 0.0, "heading_rad": 0.0},
  "range_m": {"front": 0.8, "left": 0.5, "right": 0.9}
}
```

C++ validates and echoes this data as `sensor_data_received`; it does not issue
motor commands yet. See `data/labels/README.md` for evaluating decisions against
human-labeled video frames. The first run downloads the YOLO model and needs
internet access.
