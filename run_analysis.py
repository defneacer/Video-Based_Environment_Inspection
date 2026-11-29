"""Run YOLO perception followed by the C++ robot decision engine."""

import shutil
import subprocess
import sys
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parent
SOURCE = PROJECT_ROOT / "cpp" / "robot_vision.cpp"
PROGRAM = PROJECT_ROOT / "cpp" / "robot_vision.exe"
INCLUDE_DIR = PROJECT_ROOT / "cpp" / "include"
INSPECTOR = PROJECT_ROOT / "python" / "image_inspector.py"
RESULTS_DIR = PROJECT_ROOT / "data" / "results"
MSYS2_COMPILER = Path("C:/msys64/ucrt64/bin/g++.exe")


def find_compiler() -> str:
    if MSYS2_COMPILER.is_file():
        return str(MSYS2_COMPILER)
    compiler = shutil.which("g++")
    if compiler:
        return compiler
    raise RuntimeError(
        "g++ was not found. Install MinGW/MSYS2 or add g++ to PATH."
    )


def build_if_needed() -> None:
    if PROGRAM.is_file() and PROGRAM.stat().st_mtime >= SOURCE.stat().st_mtime:
        return
    command = [
        find_compiler(), "-std=c++17", f"-I{INCLUDE_DIR}",
        str(SOURCE), "-o", str(PROGRAM),
    ]
    print("Building the C++ decision program...")
    subprocess.run(command, cwd=PROJECT_ROOT, check=True)


def main() -> int:
    build_if_needed()
    streaming_input = "--camera" in sys.argv[1:] or "--video" in sys.argv[1:]
    inspector_command = [sys.executable, str(INSPECTOR), *sys.argv[1:]]
    if streaming_input:
        inspector_command.extend(["--cpp-engine", str(PROGRAM)])
    subprocess.run(
        inspector_command,
        cwd=PROJECT_ROOT,
        check=True,
    )

    if streaming_input:
        return 0

    reports = sorted(RESULTS_DIR.glob("*_detections.json"))
    for report in reports:
        subprocess.run([str(PROGRAM), str(report)], cwd=PROJECT_ROOT, check=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"The analysis could not finish: {error}") from error
