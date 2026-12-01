# DiskSched: Disk Scheduling Algorithms Visualizer

A C program that runs six disk scheduling algorithms on the same request queue, compares their head movement, and draws a chart of each head path with a short Python script.

Built for the Operating Systems (OS) course, Oct 2026 – Nov 2026.

## Algorithms

| Algorithm | Idea |
|---|---|
| FCFS | Serve requests in arrival order |
| SSTF | Always serve the closest pending request next |
| SCAN | Sweep to the disk end, then reverse |
| C-SCAN | Sweep to the disk end, jump to the other end, sweep again |
| LOOK | Like SCAN, but reverse at the last request |
| C-LOOK | Like C-SCAN, but jump from the last request to the first |

For each algorithm the program prints the visit order, total head movement and average seek per request, then names the best algorithm.

## Features

- Manual input or randomly generated requests (up to 100 requests)
- Choice of head direction (right or left)
- Input validation for disk size, head position, track numbers and direction
- Exports every head path to `movement_data.csv`
- `disksched.py` reads that file and saves `head_movement.png` with one chart per algorithm

## Conventions used

- Direction: `1` = right (towards higher tracks), `0` = left
- SCAN and C-SCAN always travel to the physical end of the disk
- LOOK and C-LOOK turn around at the last pending request
- The return jump in C-SCAN and C-LOOK is counted as head movement
- SSTF ties go to the earlier request

## Requirements

- A C compiler (`gcc`)
- Python 3 with `pandas` and `matplotlib` (`pip install pandas matplotlib`)

## Build and run

```bash
gcc disksched.c -o disksched
./disksched
```

Keep `disksched.c` and `disksched.py` in the same folder. The C program writes the CSV and then calls the Python script automatically to draw the charts. This is written for macOS and Linux, where the command is `python3`.

## Example run

Input: 200 tracks, head at 53, direction right, queue `98 183 37 122 14 124 65 67`

| Algorithm | Total movement | Average per request |
|---|---|---|
| FCFS | 640 | 80.00 |
| SSTF | 236 | 29.50 |
| SCAN | 331 | 41.38 |
| C-SCAN | 382 | 47.75 |
| LOOK | 299 | 37.38 |
| C-LOOK | 322 | 40.25 |

Best algorithm for this queue: **SSTF** with 236 tracks of movement.

<img width="1800" height="960" alt="head_movement" src="https://github.com/user-attachments/assets/703b295b-6c74-4189-b70e-5d274b28cc5b" />

## Author

Yash Kumar Rai, B.Tech Computer Science and Engineering, UPES.
