#!/usr/bin/env python3
"""Run the bounded matrix and merge the deterministic power-loss result."""
import csv, json, pathlib, subprocess
root = pathlib.Path(__file__).resolve().parents[1]
subprocess.run(['python3','scripts/run_adaptive_matrix.py'],cwd=root,check=True)
binpath=pathlib.Path('/tmp/adaptive_powerloss')
subprocess.run(['gcc','-std=c99','-O2','-I.','tests/adaptive_powerloss.c','lfs.c',
                'lfs_util.c','adaptive/wear_profiler.c','adaptive/allocation_policy.c',
                'adaptive/latency_profiler.c','adaptive/resource_diagnostics.c',
                'adaptive/write_attribution.c','adaptive/pressure_controller.c',
                'bd/lfs_emubd.c','-o',str(binpath)],cwd=root,check=True)
out=subprocess.run([str(binpath)],cwd=root,text=True,capture_output=True,check=True)
parts=out.stdout.strip().splitlines()[-1].split(',')
rows=json.loads((root/'results/adaptive_matrix.json').read_text())
rows.append({'workload':'powerloss','mode':parts[1],'repeat':0,
             'status':'0','recovery_scenarios':parts[2],
             'recovered_commits':parts[3],'recovery_rate':parts[4]})
(root/'results/adaptive_experiments.json').write_text(json.dumps(rows,indent=2))
with (root/'results/adaptive_experiments.csv').open('w',newline='') as f:
    fields=sorted({k for row in rows for k in row})
    w=csv.DictWriter(f,fieldnames=fields); w.writeheader(); w.writerows(rows)
summary={}
for row in rows:
    key=(row['workload'],row['mode'])
    summary.setdefault('%s/%s'%key, {'runs':0})['runs'] += 1
    if row['workload']=='powerloss':
        summary.setdefault('powerloss/adaptive_on', {'runs':0}).update({'scenarios':int(row['recovery_scenarios']),
            'recovered':int(row['recovered_commits']),'recovery_rate':float(row['recovery_rate'])})
for workload in ('sequential','random','small','pressure','imbalance'):
    base=[r for r in rows if r['workload']==workload and r['mode']=='baseline']
    off=[r for r in rows if r['workload']==workload and r['mode']=='off']
    keys=('status','logical_bytes','programmed_bytes','erased_bytes','p50','p95','p99',
          'allocation_failures','wear_total','gc_runs')
    summary[workload+'/baseline_off_equal'] = all(
        all(a.get(k)==b.get(k) for k in keys) for a,b in zip(base,off))
if not all(v for k,v in summary.items() if k.endswith('baseline_off_equal')):
    raise SystemExit('baseline/adaptive-off behavior mismatch')
(root/'results/adaptive_summary.json').write_text(json.dumps(summary,indent=2))
print(f'wrote {len(rows)} combined rows')
