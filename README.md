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

## Setup

### 1. Prerequisites

- Windows 10 / 11
- Python 3.10+
- Git
- MSYS2 with UCRT64 environment
- GCC compiler with C++17 support

### 2. Clone the Repository

```powershell
git clone https://github.com/defneacer/Video-Based_Environment_Inspection.git
cd Video-Based_Environment_Inspection
```

### 3. Set Up the C++ Environment

Install [MSYS2](https://www.msys2.org/), open the **UCRT64 terminal**, and install the required packages:

```bash
pacman -Syu
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-nlohmann-json
```

The project expects GCC at:

```text
C:\msys64\ucrt64\bin\g++.exe
```

### 4. Set Up Python

Create a virtual environment and install dependencies:

```powershell
py -3.10 -m venv .venv

.\.venv\Scripts\python.exe -m pip install --upgrade pip
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

### 5. Prepare Input Files

Place your images and videos in the corresponding directories:

```text
data/
├── images/
└── videos/
```

Supported image formats: `.jpg`, `.jpeg`, `.png`.

The YOLO11n model weights are downloaded automatically on the first run.

### 6. Run the Project

**Image Inspection**

```powershell
.\.venv\Scripts\python.exe run_analysis.py --image data\images\your_photo.jpg
```

**Video Inspection**

```powershell
.\.venv\Scripts\python.exe run_analysis.py --video data\videos\your_video.mp4
```

**Live Camera Inspection**

```powershell
.\.venv\Scripts\python.exe run_analysis.py --camera 0
```

Press `q` to stop the camera inspection.

You can also adjust the detection confidence threshold:

```powershell
.\.venv\Scripts\python.exe run_analysis.py --video data\videos\your_video.mp4 --confidence 0.50
```

### 7. View the Results

All results are saved in `data/results/`.

| Output | Description |
|---|---|
| `*_detections.jpg` | Annotated image |
| `*_detections.json` | Object detection data |
| `*_decision.json` | C++ decision output |
| `*_annotated.mp4` | Annotated video |
| `*_decisions.jsonl` | Frame-by-frame decisions |
| `*_events.json` | Detected alert events |

Camera analysis also generates a frame-by-frame decision log.

**Note:** The project currently focuses on visual perception and decision-making. Robot movement and physical distance measurement are not implemented.
