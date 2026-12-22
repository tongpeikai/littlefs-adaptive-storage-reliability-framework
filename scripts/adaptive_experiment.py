#!/usr/bin/env python3
"""Small reproducible command harness; it records observations, never invents metrics."""
import argparse, csv, json, subprocess, time

ap = argparse.ArgumentParser()
ap.add_argument("--label", required=True)
ap.add_argument("--mode", choices=("baseline", "off", "on"), required=True)
ap.add_argument("--repeat", type=int, default=3)
ap.add_argument("--command", nargs="+", required=True)
ap.add_argument("--csv", default="adaptive-results.csv")
ap.add_argument("--json", default="adaptive-results.json")
args = ap.parse_args()
rows = []
for i in range(args.repeat):
    start = time.perf_counter()
    p = subprocess.run(args.command, capture_output=True, text=True)
    rows.append({"workload": args.label, "mode": args.mode, "repeat": i,
                 "returncode": p.returncode,
                 "wall_seconds": time.perf_counter() - start,
                 "stdout": p.stdout, "stderr": p.stderr})
with open(args.csv, "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=rows[0]); w.writeheader(); w.writerows(rows)
with open(args.json, "w") as f: json.dump(rows, f, indent=2)
if any(r["returncode"] for r in rows): raise SystemExit(1)
