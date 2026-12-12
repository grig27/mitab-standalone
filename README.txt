Extract into mitab-standalone root. Commit pinned gitlinks before running.
PowerShell: .\build.ps1 -Arch Win32 -GenerateOnly -OpenIDE
Full build: .\build.ps1 -Arch Win32 -Config Debug
x64: .\build.ps1 -Arch x64 -Config Release
Solution: build-unified/<Arch>/solution/mitab_standalone.sln
A small Release SQLite CLI bootstrap is built before generation; the actual SQLite library and PROJ are built in the main solution in the selected configuration.
Windows/MSVC build has not been tested here. PROJ subdirectory integration and GDAL compilation may need adjustments.
