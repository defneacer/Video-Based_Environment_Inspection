# Video-Based Environment Inspection

This project uses YOLO11 to detect objects in photos and videos. Python runs the
model, then sends its detections to a small C++ program that reviews them and
records a frame-by-frame recommendation. The project can also save a marked-up
video and a timeline of alerts.

## Project overview

This prototype combines YOLO11 object detection with a C++ decision layer to
inspect photos and video for objects around a potential robot route. Python
runs the model, while C++ filters detections, applies simple decision rules,
and smooths recommendations across nearby video frames. The combined pipeline
turns visual detections into consistent review alerts that can help assess a
robot's surroundings. Alerts identify objects for human review; they do not
confirm that a route is blocked. Reliable distance estimation and robot
control are outside the project's current scope.

## What you need

- Python 3.10 or newer
- A C++17 compiler available as `g++`
- The `nlohmann-json` C++ headers
- An internet connection on the first run, so YOLO can download its model

### Windows setup

Install Python and [MSYS2](https://www.msys2.org/). In the MSYS2 UCRT64
terminal, install the compiler and JSON headers:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-nlohmann-json
```

Then, from the project folder in PowerShell:

```powershell
py -3.10 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe run_analysis.py --video data/videos/your_video.mp4 --no-display
```

## Add your own media

Put JPG or PNG photos in `data/images/`, or put a video in `data/videos/`.
Replace `your_video.mp4` in the command above with the video's filename.

Activate the virtual environment before using the commands below:

```powershell
.\.venv\Scripts\Activate.ps1
```

To inspect one photo:

```powershell
python run_analysis.py --image data/images/your_photo.jpg
```

To use a connected camera:

```powershell
python run_analysis.py --camera 0
```

Press `q` in the preview window to stop. Add `--no-display` to process a video
without opening the preview.

## Output files

Results are saved under `data/results/`:

- `*_annotated.mp4`: video with object boxes and a short review message
- `*_decisions.jsonl`: C++ recommendation for each frame
- `*_events.json`: alert time ranges and detected object types

The C++ program smooths video recommendations over five frames and needs two
matching votes before raising an alert.

## How the code fits together

- `python/image_inspector.py` reads media and runs YOLO11.
- `cpp/robot_vision.cpp` reviews detections and returns a recommendation.
- `python/summarize_decisions.py` groups alerts into time ranges.
- `python/evaluate_decisions.py` compares recommendations with frames labeled by
  a person.

## Check the results

To measure performance, first label representative frames in a CSV using
`data/labels/template.csv`. Mark a frame `true` only if an object blocks or
narrows the route in the video. Then run:

```powershell
python python\evaluate_decisions.py `
  --decisions data\results\your_video_decisions.jsonl `
  --labels data\labels\your_video_labels.csv
```

The script reports precision, recall, specificity, and accuracy for the
labeled frames.

## Limitations

This is a video inspection prototype, not a robot controller. An alert means
the image-based rules found an object worth checking; it does not confirm that
the object blocks a path. A regular RGB camera cannot provide reliable distance
by itself. The C++ program does not control motors, and movement remains
disabled.
