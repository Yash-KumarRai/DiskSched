"""
disksched.py

Reads movement_data.csv (created by disksched.c) and draws one
head-movement chart per algorithm.

"""

import pandas as pd
import matplotlib.pyplot as plt

# ---------- Load the data ----------
# Columns: Algorithm, Step, Track  (Step 0 = starting head position)
data = pd.read_csv("movement_data.csv")

# ---------- Create a 2 x 3 grid of charts ----------
fig, axes = plt.subplots(2, 3, figsize=(15, 8))
axes = axes.flatten()

# ---------- Draw one chart per algorithm ----------
for i, name in enumerate(data["Algorithm"].unique()):
    d = data[data["Algorithm"] == name].sort_values("Step")

    tracks = d["Track"].tolist()
    steps = d["Step"].tolist()

    # Total head movement = sum of distances between consecutive tracks
    total = sum(abs(tracks[j] - tracks[j - 1])
                for j in range(1, len(tracks)))

    axes[i].plot(tracks, steps, marker="o")
    axes[i].invert_yaxis()              # step 0 at the top, time flows down
    axes[i].set_title(f"{name} (Total = {total})")
    axes[i].set_xlabel("Track")
    axes[i].set_ylabel("Step")
    axes[i].grid(True)

# ---------- Finish and show ----------
plt.suptitle("Disk Scheduling - Head Movement Comparison", fontsize=15)
plt.tight_layout()
plt.savefig("head_movement.png", dpi=120)   # also keep a picture for the report
plt.show()