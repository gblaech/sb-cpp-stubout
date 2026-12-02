# sb-cpp-stubout

C++20 Windows/Linux starter with three executables linking one shared DLL/.so, SbShared.

* App1: console menu, one snapshot or ten-sample watch; `--once` is scriptable.
* App2: Dear ImGui + GLFW/OpenGL desktop UI; Options > Show system resources utilization.
* App3: authenticated HTTP dashboard with the same CPU/memory/disk gauges and 60-second charts.

## Build

Requires CMake >=3.24, Git, C++20 compiler, and internet for pinned third-party releases (licenses remain in build/_deps). Windows: Visual Studio 2022 C++ desktop workload and Windows SDK. Linux: GCC 12+ or Clang 15+, Ninja, OpenGL and X11 development libraries.

Windows PowerShell, from this folder:
```
cmake --preset windows-x64
cmake --build --preset windows-x64
ctest --preset windows-x64
.\build\windows-x64\bin\Debug\App1.exe
.\build\windows-x64\bin\Debug\App2.exe
Copy-Item settings.example.json settings.json
# Edit settings.json and replace CHANGE-ME with at least 12 characters.
.\build\windows-x64\bin\Debug\App3.exe settings.json
```
Use `windows-x86` for Win32. Add `--config Release` to build/test commands for release builds.

Linux (Debian/Ubuntu x64 prerequisites):
```
sudo apt install build-essential cmake ninja-build git libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
cmake --preset linux-x64
cmake --build --preset linux-x64
ctest --preset linux-x64
./build/linux-x64/bin/App1
./build/linux-x64/bin/App2
cp settings.example.json settings.json
# Edit credentials first.
./build/linux-x64/bin/App3 settings.json
```
`linux-x86` uses GCC/Clang `-m32` for compile/link. Install multilib and matching 32-bit OpenGL/X11 development packages first (on Ubuntu enable i386 and use g++-multilib plus :i386 versions of the graphics packages). This is x86/x64, not ARM. The CMake configure validates actual pointer width. Use `-DSB_BUILD_GUI=OFF` for a headless App1/App3 build.

Open http://127.0.0.1:8080 and use the configured username/password. Port must be 1..65535. Optional positional argument selects a settings file; otherwise App3 reads settings.json from the working directory. The example password deliberately prevents startup. Do not commit real settings. Credentials are plaintext in the user-requested JSON: restrict file permissions. HTTP Basic authentication is appropriate for this localhost starter; use an HTTPS reverse proxy and access/rate limits before setting Host to a network interface. Close App3 with Ctrl+C. Windows DLL stays alongside the executables; on Linux the build uses $ORIGIN runtime lookup.

## Design and conventions

Classes/structs use ALL_CAPS, other project identifiers PascalCase, and borrowed C API pointer variables use pName. Third-party APIs retain their native spelling. No owning raw pointers, manual new/delete or pointer-to-integer narrowing. RAII, unique_ptr, jthread, mutex, size_t, uint64_t counters, and uintptr_t pointer-width check support both bitnesses. Shared C++ API requires consistent compiler/toolchain/runtime across library and executables; it is not a stable cross-compiler ABI.

CPU is aggregate system utilization between samples (first sample warms up); Windows uses GetSystemTimes/GlobalMemoryStatusEx and Linux reads /proc/stat and /proc/meminfo. Linux memory uses MemAvailable. Disk shows allocated capacity on the system/root volume, not I/O throughput. Unsupported or failed probes display unavailable. App3 samples once per second independently of browser requests; all clients see the same snapshot. GUI/browser history is local to each running UI and starts empty (desktop chart fills a 60-slot buffer).

CTest checks probe availability, bounded percentages, byte invariants, warmup, invalid disk paths, concurrent sampling and the console snapshot. CI builds/tests all four presets; desktop display interaction needs manual checking on a graphical host.

References: https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html | https://github.com/ocornut/imgui/tree/v1.91.8/examples/example_glfw_opengl3 | https://github.com/yhirose/cpp-httplib/tree/v0.18.3
