#include "ResourceMonitor.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

namespace Sb {
RESOURCE_MONITOR::RESOURCE_MONITOR(std::filesystem::path Path) : DiskPath(std::move(Path)) {}
RESOURCE_SNAPSHOT RESOURCE_MONITOR::Sample() {
    const std::lock_guard Lock(Mutex);
    RESOURCE_SNAPSHOT Result;
    std::uint64_t Idle{}, Total{};
    bool CpuRead{};
#ifdef _WIN32
    FILETIME IdleTime{}, KernelTime{}, UserTime{};
    const auto Ticks = [](const FILETIME& Time) {
        return (static_cast<std::uint64_t>(Time.dwHighDateTime) << 32U) | Time.dwLowDateTime;
    };
    if (GetSystemTimes(&IdleTime, &KernelTime, &UserTime)) {
        Idle = Ticks(IdleTime); Total = Ticks(KernelTime) + Ticks(UserTime); CpuRead = true;
    }
    MEMORYSTATUSEX Memory{};
    Memory.dwLength = sizeof(Memory);
    if (GlobalMemoryStatusEx(&Memory)) {
        Result.MemoryTotalBytes = Memory.ullTotalPhys;
        Result.MemoryUsedBytes = Memory.ullTotalPhys - Memory.ullAvailPhys;
        Result.MemoryAvailable = true;
    }
#else
    std::ifstream CpuFile("/proc/stat");
    std::string Line, Label;
    std::getline(CpuFile, Line);
    std::istringstream Cpu(Line);
    std::uint64_t User{}, Nice{}, System{}, Wait{}, Irq{}, SoftIrq{}, Steal{};
    if (Cpu >> Label >> User >> Nice >> System >> Idle >> Wait >> Irq >> SoftIrq >> Steal && Label == "cpu") {
        Idle += Wait; Total = User + Nice + System + Idle + Irq + SoftIrq + Steal; CpuRead = true;
    }
    std::ifstream MemoryFile("/proc/meminfo");
    std::uint64_t Available{};
    bool FoundTotal{}, FoundAvailable{};
    while (std::getline(MemoryFile, Line)) {
        std::istringstream Entry(Line);
        std::uint64_t Value{};
        if (!(Entry >> Label >> Value)) continue;
        if (Label == "MemTotal:") { Result.MemoryTotalBytes = Value * 1024ULL; FoundTotal = true; }
        if (Label == "MemAvailable:") { Available = Value * 1024ULL; FoundAvailable = true; }
    }
    if (FoundTotal && FoundAvailable && Available <= Result.MemoryTotalBytes) {
        Result.MemoryUsedBytes = Result.MemoryTotalBytes - Available; Result.MemoryAvailable = true;
    }
#endif
    if (CpuRead) {
        if (HasPrevious && Total > PreviousTotal && Idle >= PreviousIdle) {
            const auto Delta = Total - PreviousTotal;
            Result.CpuPercent = 100.0 * (1.0 - static_cast<double>(std::min(Idle - PreviousIdle, Delta)) / static_cast<double>(Delta));
            Result.CpuAvailable = true;
        }
        PreviousIdle = Idle; PreviousTotal = Total; HasPrevious = true;
    }
    std::error_code Error;
    const auto Space = std::filesystem::space(DiskPath, Error);
    if (!Error && Space.capacity > 0 && Space.free <= Space.capacity) {
        Result.DiskTotalBytes = Space.capacity; Result.DiskUsedBytes = Space.capacity - Space.free; Result.DiskAvailable = true;
    }
    return Result;
}
}
