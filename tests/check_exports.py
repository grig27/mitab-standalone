"""Validate the 93 legacy plus 9 extension C exports; on Windows run in VS developer prompt."""
import pathlib, re, subprocess, sys
lib=pathlib.Path(sys.argv[1])
header=pathlib.Path(__file__).resolve().parents[1]/"src/mitab_capi.h"
src=re.sub(r"/\*.*?\*/|//[^\n]*","",header.read_text(),flags=re.S)
declarations=re.findall(r"\b(mitab_c_\w+)\s*\(([^)]*)\)\s*;",src)
assert len(declarations)==102
names={name for name,_ in declarations}
if lib.suffix.lower()==".dll":
    # PE exports from dumpbin; treat Win32 decorated names and Win64 plain.
    out=subprocess.check_output(["dumpbin","/nologo","/exports",str(lib)],text=True)
    machine=subprocess.check_output(["dumpbin","/nologo","/headers",str(lib)],text=True)
    if re.search(r"\b14C machine",machine,re.I):
        def stack_bytes(args):
            return sum(8 if re.match(r"\s*double\s+\w+",arg) else 4
                       for arg in args.split(",") if arg.strip())
        names={f"_{n}@{stack_bytes(a)}" for n,a in declarations}
    actual=set(re.findall(r"(?<![\w])_?mitab_c_\w+(?:@\d+)?",out))
else:
    out=subprocess.check_output(["nm","-D","--defined-only",str(lib)],text=True)
    actual={line.split()[-1] for line in out.splitlines() if line.strip()}
missing=names-actual
unexpected=actual-names
print(f"Expected {len(names)}, found {len(actual)}; missing {sorted(missing)}, unexpected {sorted(unexpected)}")
sys.exit(bool(missing or unexpected))
