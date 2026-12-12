Overlay this archive on the existing project root; keep upstream and SQLite amalgamation.
Run .\build.ps1 -Arch Win32 -Config Release
Then run .\build-unified\Win32\solution\Release\mitab_benchmark.exe D:\data\table.tab
CSV: workload, mode (0=owned clone, 1=borrowed, 2=combined next), count, median ms, speedup vs mode 0.
Seven measured runs after warmup. No DLL comparison or cold-cache claim.
Borrowed features must never be destroyed or modified; invalid after any subsequent dataset operation. Stop on NULL; reset cursor to -1 to restart. Do not share a handle between threads.
Editing is experimental: use disposable copies of TAB and all sidecar files. Existing API unchanged; six new exports. Schema deletion/rename not implemented.
Test source syntax checked locally; actual GDAL build and runtime tests not performed because upstream checkout is absent and network unavailable. Verify update open mode and API against pinned GDAL before production use.
