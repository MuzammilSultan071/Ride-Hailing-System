"""Summarize a completed run, using Python's standard library."""
import csv
import sys
from statistics import median
from collections import defaultdict

groups = defaultdict(list)
with open(sys.argv[1], newline="") as data:
    for row in csv.DictReader(data):
        assert int(row["duplicate_drivers"]) == int(row["invariant_errors"]) == 0
        groups[row["mix"], int(row["workers"]), row["policy"]].append(row)

assert len(groups) == 30
print("| Mix | Workers | Policy | Tasks/s | Mean µs | P95 µs | App lock µs | Peak MiB |")
print("|---|---:|---|---:|---:|---:|---:|---:|")
for (mix, workers, policy), rows in sorted(groups.items()):
    assert sorted(r["trial"] for r in rows) == ["1", "2", "3"]
    def mid(key):
        return median(float(r[key]) for r in rows)
    print(f"| {mix} | {workers} | {policy} | {mid('tasks_per_s'):,.0f} | "
          f"{mid('mean_us'):.1f} | {mid('p95_us'):.1f} | {mid('app_lock_us'):.2f} | "
          f"{mid('peak_kib')/1024:.1f} |")
