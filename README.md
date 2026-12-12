
# MITAB Standalone

A standalone MapInfo TAB/MIF read/write library based on modern GDAL source code, providing the original MITAB C API and additional functions for dataset navigation, editing and spatial extents.

No external GDAL library is required.

## Features

- MapInfo TAB and MIF/MID reading and writing.
- Based on GDAL 3.13.3.
- 93 legacy MITAB C API functions and 9 additional functions.
- Low-overhead feature navigation without cloning.
- Editing and deleting existing TAB features.
- Fast dataset extent retrieval.
- Individual feature geometry extents.
- Coordinate system and projection support.
- UTF-8 C API strings and WindowsCyrillic encoding support.
- Static PROJ and SQLite dependencies in the Windows build.
- Visual Studio 2017 solution generation.
- Debug and Release configurations.
- Regression tests and performance benchmarks.

The original GDAL source files are used without modification.

## Architecture

The library compiles selected MITAB, OGR, CPL and GDAL Core source files directly into mitab.dll.

It does not build or link against the complete GDAL library.

Dependencies:

| Component | Version |
|-----------|---------|
| GDAL | 3.13.3 |
| PROJ | 9.4.1 |
| SQLite | 3.46.1 |
| C++ | C++17 |
| CMake | 3.20 or later |

GDAL and PROJ source revisions are pinned using Git submodules.

## Getting started

```powershell
git clone --recursive https://github.com/grig27/mitab-standalone.git
cd mitab-standalone
```

## Building on Windows

Requirements:

- Visual Studio 2017 with C++ Desktop Development
- CMake
- Git
- PowerShell

Build the Win32 Release library:

```powershell
.\build.ps1 -Arch Win32 -Config Release
```

Build the Debug library:

```powershell
.\build.ps1 -Arch Win32 -Config Debug
```

Generate and open the Visual Studio solution:

```powershell
.\build.ps1 -Arch Win32 -GenerateOnly -OpenIDE
```

The build script prepares the dependencies, generates the solution, builds the library and runs regression tests.

Output files are located in:

```text
dist/Win32/Release/
    mitab.dll
    mitab.lib
    proj.db
```

Debug symbols are included when available.

The x64 build configuration is also available, but requires additional validation.

## Extended C API

The original MITAB C API is retained.

### Feature navigation

- `mitab_c_read_feature_ref`
- `mitab_c_next_feature_ref`

These functions return borrowed, read-only feature references without cloning.

Do not modify or destroy borrowed features. References may become invalid after subsequent dataset operations.

Use `mitab_c_read_feature` when an independently owned feature is required.

### Editing existing TAB datasets

- `mitab_c_open_update`
- `mitab_c_update_feature`
- `mitab_c_delete_feature`
- `mitab_c_flush`

Update and delete operations use the native GDAL MITAB implementation.

Editing is subject to limitations of the underlying TAB driver and supported geometry types.

### Spatial bounds and extents

- `mitab_c_get_bounds` — storage coordinate range.
- `mitab_c_get_extent` — fast dataset envelope without a forced feature scan.
- `mitab_c_get_feature_extent` — geometry envelope of an individual feature.

These functions return 0 on success and -1 on failure.

## Tests

The project includes regression tests for:

- TAB and MIF/MID reading and writing.
- Updating and deleting TAB features.
- Cyrillic attributes and field names.
- WindowsCyrillic encoding, including Ё and ё.

```powershell
ctest --test-dir build-unified/Win32/solution -C Release --output-on-failure
```

All four registered tests passed in the tested Win32 Release configuration.

## Performance

The mitab_benchmark utility measures three feature navigation strategies:

1. Traditional feature reading with caller-owned objects.
2. Borrowed feature reading.
3. Sequential borrowed feature navigation.

Example:

```powershell
.\build-unified\Win32\solution\Release\mitab_benchmark.exe "D:\Data\example.tab"
```

Both navigation and complete feature reading are measured.

Performance depends on dataset structure, geometry complexity, compiler optimization and storage characteristics.

## Documentation

- [C API reference](docs/api.md)
- [Building](docs/building.md)
- [Delphi integration](docs/delphi.md)
- [Dataset navigation](docs/navigation.md)
- [Editing](docs/editing.md)
- [Bounds and extents](docs/bounds.md)
- [Performance](docs/performance.md)
- [Original MITAB documentation](docs/legacy/)
- [Legacy language bindings](bindings/legacy/)

## Compatibility and project status

MITAB Standalone is intended to provide a migration path for applications using the original MITAB C API.

Win32 builds have been tested using Visual Studio 2017.

Full binary and behavioral compatibility with every historical MITAB release is not yet guaranteed.

Existing applications should be validated before replacing their production MITAB library.

The project is under active development.

## Credits

This project is based on the original MITAB library and the MITAB implementation maintained by the GDAL project.

Original MITAB authors and contributors include Frank Warmerdam, Daniel Morissette and other contributors.

Upstream projects:

- [Original MITAB repository used for the C API](https://github.com/grig27/mitab)
- [GDAL](https://github.com/OSGeo/gdal)
- [PROJ](https://github.com/OSGeo/PROJ)
- [SQLite](https://sqlite.org/)

MITAB Standalone maintains the build integration, compatibility layer, extended C API and regression tests.

Original copyright notices and licenses are preserved.

See [AUTHORS.md](AUTHORS.md), [NOTICE.md](NOTICE.md), [LICENSE](LICENSE) and [LICENSES](LICENSES/).
