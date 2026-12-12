"""GNU linker experiment: greedily eliminate unneeded translation units.
Run from build directory after a successful build. It uses link.txt and
keeps all C API and native MITAB translation units fixed.
This is not a proof of globally minimality or MSVC equivalence.
"""
import shlex, subprocess, pathlib
args=shlex.split(pathlib.Path("CMakeFiles/mitab.dir/link.txt").read_text())
args[args.index("-o")+1]="probe.so"
objs=[a for a in args if a.endswith(".o")]
fixed={o for o in objs if "/mitab/" in o or "/src/" in o}
removed=set()
def link(omit):
    p=subprocess.run([a for a in args if a not in omit],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    return p.returncode==0
for chunk in (16,8,4,2,1):
    candidates=[o for o in objs if o not in fixed|removed]
    for i in range(0,len(candidates),chunk):
        group=set(candidates[i:i+chunk])
        if link(removed | group):
            removed |= group
            print(f"drop {len(group)}; remaining {len(objs)-len(removed)}",flush=True)
assert link(removed)
pathlib.Path("kept.txt").write_text("\n".join(o for o in objs if o not in removed)+"\n")
pathlib.Path("removed.txt").write_text("\n".join(o for o in objs if o in removed)+"\n")
