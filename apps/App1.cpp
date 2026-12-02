#include "ResourceMonitor.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>

int main(int Count, char** pArgs) {
    Sb::RESOURCE_MONITOR Monitor;
    (void)Monitor.Sample();
    const auto Show = [&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        const auto Value = Monitor.Sample();
        const auto Print = [](const char* pLabel, double Percent, bool Available) {
            std::cout << pLabel << ": ";
            if (Available) std::cout << std::fixed << std::setprecision(1) << Percent << "%\n";
            else std::cout << "Unavailable\n";
        };
        Print("CPU", Value.CpuPercent, Value.CpuAvailable);
        Print("Memory", Value.MemoryPercent(), Value.MemoryAvailable);
        Print("Disk (system volume)", Value.DiskPercent(), Value.DiskAvailable);
    };
    if (Count == 2 && std::string(pArgs[1]) == "--once") { Show(); return 0; }
    if (Count != 1) { std::cerr << "Usage: App1 [--once]\n"; return 1; }
    std::string Choice;
    while (std::cout << "\n1) Show system resources\n2) Watch (10 samples)\n0) Exit\n> " && std::getline(std::cin, Choice)) {
        if (Choice == "0") break;
        if (Choice == "1") Show();
        else if (Choice == "2") for (int Index = 0; Index < 10; ++Index) { Show(); std::this_thread::sleep_for(std::chrono::milliseconds(750)); }
    }
}
