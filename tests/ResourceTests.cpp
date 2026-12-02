#include "ResourceMonitor.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>
int main() {
    Sb::RESOURCE_MONITOR Monitor;
    const auto First = Monitor.Sample();
    if (First.CpuAvailable) return 1;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const auto Value = Monitor.Sample();
    if (!Value.CpuAvailable || !Value.MemoryAvailable || !Value.DiskAvailable) return 2;
    for (const auto Percent : {Value.CpuPercent, Value.MemoryPercent(), Value.DiskPercent()})
        if (!std::isfinite(Percent) || Percent < 0 || Percent > 100) return 3;
    if (Value.MemoryUsedBytes > Value.MemoryTotalBytes || Value.DiskUsedBytes > Value.DiskTotalBytes) return 4;
    Sb::RESOURCE_MONITOR Invalid("/nonexistent-sb-volume-482908");
    if (Invalid.Sample().DiskAvailable) return 5;
    Sb::RESOURCE_MONITOR Concurrent;
    std::jthread A([&] { for (int Index=0; Index<20; ++Index) (void)Concurrent.Sample(); });
    std::jthread B([&] { for (int Index=0; Index<20; ++Index) (void)Concurrent.Sample(); });
    std::cout << "Resource metric checks passed\n";
}
