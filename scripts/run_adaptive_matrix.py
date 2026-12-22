#!/usr/bin/env python3
"""Build and run the bounded RAM workload matrix (3 modes x 4 workloads x 3 reps)."""
import csv, json, pathlib, subprocess, resource
root = pathlib.Path(__file__).resolve().parents[1]
binary = pathlib.Path('/tmp/adaptive_workload')
subprocess.run(['gcc','-std=c99','-DLFS_NO_DEBUG','-O2','-I.', 'tests/adaptive_workload.c','lfs.c',
                'lfs_util.c','adaptive/wear_profiler.c','adaptive/allocation_policy.c',
                'adaptive/latency_profiler.c','adaptive/resource_diagnostics.c',
                'adaptive/write_attribution.c','adaptive/pressure_controller.c',
                'bd/lfs_rambd.c','-o',str(binary)], cwd=root, check=True)
rows=[]
for workload in ('sequential','random','small','pressure','imbalance'):
  for mode in ('baseline','off','on'):
    for repeat in range(3):
      p=subprocess.run([str(binary),mode,workload],cwd=root,text=True,
                       capture_output=True,check=True)
      rss=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
      fields=p.stdout.strip().splitlines()[-1].split(',')
      rows.append({'workload':fields[0],'mode':fields[1],'repeat':repeat,
        'status':fields[2],'gc_status':fields[3],'logical_bytes':fields[4],
        'programmed_bytes':fields[5],'erased_bytes':fields[6],'p50':fields[7],
        'p95':fields[8],'p99':fields[9],'max_latency':fields[10],
        'allocation_failures':fields[11],'event_overwrites':fields[12],
        'wear_min':fields[13],'wear_max':fields[14],'wear_total':fields[15],
        'gc_runs':fields[16],'allocation_attempts':fields[17],
        'candidate_comparisons':fields[18],'strategy_selections':fields[19],
        'strategy_fallbacks':fields[20],'peak_rss_kb':rss})
out=root/'results'; out.mkdir(exist_ok=True)
with (out/'adaptive_matrix.csv').open('w',newline='') as f:
  w=csv.DictWriter(f,fieldnames=rows[0]); w.writeheader(); w.writerows(rows)
(out/'adaptive_matrix.json').write_text(json.dumps(rows,indent=2))
print(f'wrote {len(rows)} rows to {out}')
