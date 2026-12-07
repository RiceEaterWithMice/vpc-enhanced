# Valve Project Creator (VPC)

VPC generates project and makefiles for the Valve Source SDK.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler (Visual Studio 2022 17.8+, Visual Studio 2026 18.x, GCC 12+, or Clang 15+ recommended)
- A Source SDK checkout and its `vpc_scripts` directory at runtime when generating SDK projects

## Build with CMake

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The executable is written to `build/bin/vpc` (or `build/bin/vpc.exe` on Windows).

For a 64-bit Visual Studio 2022 build:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
```

To use the resulting executable with a Source SDK checkout, place it in that checkout's
`devtools/bin` directory and run it from a directory within the same checkout. VPC locates
the corresponding `vpc_scripts` tree at runtime. This repository includes the two Windows
generator definitions expected at `vpc_scripts/definitions/win32_2005.def` and
`vpc_scripts/definitions/win32_2010.def`; the remaining SDK scripts are not duplicated.

## Build options

- `VPC_WARNINGS_AS_ERRORS=ON` treats compiler warnings as errors.
- `VPC_ENABLE_WARNINGS=OFF` disables the project's warning flags (not recommended).

Windows builds use the native Windows tier0/platform and Visual Studio project generators.
Linux and macOS builds use the POSIX tier0/platform sources and the Makefile, CodeLite, and
Xcode generators supported by the source tree.

## Project and solution generation

VPC generates project and solution files without requiring the corresponding IDE to be
installed. Visual Studio solution entries use the standard Visual C++ project-system GUID
instead of discovering it from the local Windows registry. Xcode projects and Makefiles are
selected from the requested target platform in the same way. The IDE or build toolchain is
only needed later to open or build the generated files.

## Legacy build files

The Visual Studio solution and project files remain available for existing workflows.
CMake is the recommended cross-platform build entry point.


## Visual Studio generation targets

The Windows generator supports these project formats:

| Selector | Generated project | Solution format | MSVC toolset |
| --- | --- | --- | --- |
| `/2005` | Legacy `.vcproj` | 9.00 | — |
| `/2008` | Legacy `.vcproj` | 10.00 | — |
| `/2010` | MSBuild `.vcxproj` | 11.00 | `v100` |
| `/2012` | MSBuild `.vcxproj` | 12.00 | `v110` |
| `/2013` | MSBuild `.vcxproj` | 12.00 | `v120` |
| `/2015` | MSBuild `.vcxproj` | 12.00 | `v140` |
| `/2017` | MSBuild `.vcxproj` | 12.00 | `v141` |
| `/2019` | MSBuild `.vcxproj` | 12.00 | `v142` |
| `/2022` | MSBuild `.vcxproj` | 12.00 | `v143` |
| `/2026` (or `/2025`) | MSBuild `.vcxproj` | 12.00 | `v145` |

Visual Studio 2026 is the product released in November 2025. `/2025` is accepted as a
release-year alias for `/2026`; generated files identify the product as Visual Studio 2026.
Visual Studio 2022 remains the default target. Standard MSVC toolset values in project scripts are normalized to the selected Visual Studio target; custom toolset identifiers are preserved. To deliberately use an older installed toolset, pass an MSBuild override such as `/p:PlatformToolset=v140`.
