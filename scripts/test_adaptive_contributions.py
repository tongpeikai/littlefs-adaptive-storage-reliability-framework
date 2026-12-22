#!/usr/bin/env python3
"""Independent contribution-level smoke/regression gates."""
import pathlib, subprocess, re
root=pathlib.Path(__file__).resolve().parents[1]
def build(src, bd, out):
    subprocess.run(['gcc','-std=c99','-DLFS_NO_DEBUG','-O2','-I.',src,'lfs.c','lfs_util.c',
        'adaptive/wear_profiler.c','adaptive/allocation_policy.c',
        'adaptive/latency_profiler.c','adaptive/resource_diagnostics.c',
        'adaptive/write_attribution.c','adaptive/pressure_controller.c',bd,'-o',out],cwd=root,check=True)
def run(cmd):
    out=subprocess.run(cmd,cwd=root,text=True,capture_output=True,check=True).stdout
    return out.strip().splitlines()[-1]
build('tests/adaptive_diag.c','bd/lfs_rambd.c','/tmp/adaptive_diag_gate')
diag=run(['/tmp/adaptive_diag_gate'])
build('tests/adaptive_workload.c','bd/lfs_rambd.c','/tmp/adaptive_workload_gate')
rows={}
for mode in ('baseline','off','on'):
    rows[mode]=run(['/tmp/adaptive_workload_gate',mode,'pressure']).strip().split(',')
imbalance=run(['/tmp/adaptive_workload_gate','on','imbalance']).strip().split(',')
build('tests/adaptive_powerloss.c','bd/lfs_emubd.c','/tmp/adaptive_powerloss_gate')
power=run(['/tmp/adaptive_powerloss_gate']).strip().split(',')
for name in ('adaptive_allocator', 'adaptive_pressure', 'adaptive_accounting',
             'adaptive_latency', 'adaptive_resources'):
    build('tests/%s.c' % name, 'bd/lfs_rambd.c', '/tmp/%s_gate' % name)
    subprocess.run(['/tmp/%s_gate' % name], cwd=root, check=True,
                   stdout=subprocess.DEVNULL)
m=re.search(r'logical=(\d+).*programmed=(\d+).*erased=(\d+).*p50=(\d+).*p95=(\d+).*p99=(\d+)',diag)
checks=[
 ('wear_profiler', int(m.group(3))>0),
 ('adaptive_allocator', imbalance[19].isdigit() and int(imbalance[19])>0),
 ('write_amplification', int(m.group(2))>=int(m.group(1))),
 ('space_pressure', int(rows['on'][16])>0 and int(rows['on'][11])==0),
 ('power_loss_recovery', int(power[2])>=24 and power[2]==power[3]
     and float(power[4])==1.0),
 ('latency_attribution', all(int(m.group(i))>0 for i in (4,5,6))),
 ('bounded_diagnostics', 'overwrites=' in diag),
]
for name,ok in checks: print('%s: %s' % (name, 'PASS' if ok else 'FAIL'))
if not all(ok for _,ok in checks): raise SystemExit(1)
