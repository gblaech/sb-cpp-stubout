# Local verification — December 2, 2026

- Windows x64: all three applications and shared DLL built with MSVC 19.44; 3/3 CTest suites passed.
- Windows x86: all three applications and shared DLL built with MSVC 19.44; 3/3 CTest suites passed.
- Windows x64 App2: launched, remained running and created the SB System Resources native window. Interactive menu/visual appearance was not manually inspected.
- Ubuntu Linux x64: shared library, App1 and App3 built with GCC 15.2; 3/3 CTest suites passed. ldd confirmed local shared library resolution.
- Linux GUI: not locally compiled because OpenGL/X11 development headers are absent.
- Linux x86: configure attempted; host lacks 32-bit startup objects and libgcc. Install multilib and graphics prerequisites from README before building.
- CI workflow includes full GUI builds for all four presets; it has not been run remotely.

Local Linux cache uses SB_BUILD_GUI=OFF for headless verification. Explicitly pass -DSB_BUILD_GUI=ON after installing graphics development packages to enable App2 in that build directory.

WebIntegration requires Python 3; CMake adds this test when an interpreter is available. Tests cover missing/wrong authentication, authenticated dashboard/API, live metrics and invalid settings. No real credentials were stored. settings.json contains a placeholder that must be replaced before App3 starts.