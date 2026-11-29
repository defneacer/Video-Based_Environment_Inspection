# Video decision labels

Create a CSV for each video with this header:

```csv
frame_id,obstacle_present
```

Add representative frame IDs from that video's `*_decisions.jsonl` file. Sample
frames across the full clip, including both alert and `MONITOR` periods. Set
`obstacle_present` to `true` only when an object blocks or narrows the intended
route; an object merely visible in the room is not necessarily an obstacle.
Label a spread of both clear and obstructed frames. The frame ID in the JSONL
file starts at 1 and follows the video frame order.

Then compare the C++ recommendations against the labels:

```powershell
.\.venv\Scripts\python.exe python\evaluate_decisions.py `
  --decisions data\results\17238045_3840_2160_24fps_decisions.jsonl `
  --labels data\labels\17238045_labels.csv
```

The report includes precision, recall, specificity, and accuracy. These
metrics are meaningful only for frames that have been labeled by a person.
