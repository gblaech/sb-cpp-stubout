#pragma once
#include "SbExport.hpp"
#include <cstdint>
#include <filesystem>
#include <mutex>

namespace Sb {
struct RESOURCE_SNAPSHOT {
    double CpuPercent{};
    std::uint64_t MemoryUsedBytes{}, MemoryTotalBytes{};
    std::uint64_t DiskUsedBytes{}, DiskTotalBytes{};
    bool CpuAvailable{}, MemoryAvailable{}, DiskAvailable{};
    [[nodiscard]] double MemoryPercent() const noexcept {
        return MemoryTotalBytes ? 100.0 * static_cast<double>(MemoryUsedBytes) / static_cast<double>(MemoryTotalBytes) : 0.0;
    }
    [[nodiscard]] double DiskPercent() const noexcept {
        return DiskTotalBytes ? 100.0 * static_cast<double>(DiskUsedBytes) / static_cast<double>(DiskTotalBytes) : 0.0;
    }
};
// Thread-safe sampler. The first CPU sample establishes the baseline.
class RESOURCE_MONITOR final {
public:
    SBSHARED_EXPORT explicit RESOURCE_MONITOR(std::filesystem::path DiskPath = std::filesystem::current_path().root_path());
    [[nodiscard]] SBSHARED_EXPORT RESOURCE_SNAPSHOT Sample();
private:
    std::filesystem::path DiskPath;
    std::mutex Mutex;
    std::uint64_t PreviousIdle{}, PreviousTotal{};
    bool HasPrevious{};
};
static_assert(sizeof(std::uintptr_t) == sizeof(void*));
}
