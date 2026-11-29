<div align="center">

# Video-Based Environment Inspection

[![Python](https://img.shields.io/badge/Python-3776AB?style=for-the-badge&logo=python&logoColor=white)](https://www.python.org/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![YOLO11](https://img.shields.io/badge/YOLO11-6E43B7?style=for-the-badge)](https://www.ultralytics.com/)
[![OpenCV](https://img.shields.io/badge/OpenCV-5C3EE8?style=for-the-badge&logo=opencv&logoColor=white)](https://opencv.org/)

</div>

A computer vision project designed to improve the reliability of visual obstacle detection by combining YOLO11 with a C++ decision-making engine.

The system uses Python and YOLO11 to detect objects in images and video frames. However, object detection alone does not always provide enough context for reliable decisions. Low-confidence predictions, temporary false detections, and inconsistent results across frames can affect the outcome.

To address this, detection results are passed to a C++ decision engine, which evaluates object classes, confidence scores, and image positions. It also uses consecutive frame results to reduce the impact of temporary detection errors and produce more consistent recommendations.

The goal is to minimize the effect of AI detection errors through an additional decision layer, creating a more reliable foundation for visual perception in robotics applications.

## Example Results

| Single Object Detection | Multiple Object Detection |
|:---:|:---:|
| ![Single Object Detection](docs/assets/detection-single-object.jpg) | ![Multiple Object Detection](docs/assets/detection-multiple-objects.jpg) |

## Getting Started

Requires Python 3.10+, a C++17 compiler, and MSYS2 on Windows.

Install the C++ dependencies using the MSYS2 UCRT64 terminal:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-nlohmann-json
```

Set up the Python environment:

```powershell
py -3.10 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

Add your images to `data/images/` or videos to `data/videos/`.

**Analyze a video**

```powershell
.\.venv\Scripts\python.exe run_analysis.py --video data\videos\your_video.mp4
```

**Analyze an image**

```powershell
.\.venv\Scripts\python.exe run_analysis.py --image data\images\your_photo.jpg
```

**Use a live camera**

```powershell
.\.venv\Scripts\python.exe run_analysis.py --camera 0
```

Results are saved in `data/results/`:

- `*_annotated.mp4` — Annotated video with detection results.
- `*_decisions.jsonl` — Frame-level decisions from C++.
- `*_events.json` — Alert events and timestamps.

The current implementation focuses on visual perception and decision-making. Robot movement, motor control, and reliable distance estimation are outside its current scope.
