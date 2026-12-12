v3: 102 C API declarations. Overlay archive on existing project.
All three new calls return 0 on success, -1 on failure; outputs unchanged on failure.
Bounds uses GetBounds(FALSE); extent uses OLCFastGetExtent and GetExtent(FALSE), no forced scan.
Header extent may be conservative after edits; not an exact scan. MIF may return failure.
Feature extent uses geometry envelope, not text rendering bounds.
Build and run smoke test in Release. Full DLL build not verified here.
