#include "ResourceMonitor.hpp"
#include "Dashboard.hpp"
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>

struct APP_SETTINGS {
    std::string AdminUsername, AdminPassword, Host;
    int Port{};
};
int main(int Count, char** pArgs) {
    try {
        if (Count > 2) throw std::runtime_error("Usage: App3 [settings.json]");
        std::ifstream Input(Count == 2 ? pArgs[1] : "settings.json");
        if (!Input) throw std::runtime_error("Create settings.json from settings.example.json and set credentials first.");
        const auto Json = nlohmann::json::parse(Input);
        APP_SETTINGS Settings{Json.at("AdminUsername").get<std::string>(), Json.at("AdminPassword").get<std::string>(), Json.at("Host").get<std::string>(), Json.at("Port").get<int>()};
        if (Settings.AdminUsername.empty() || Settings.AdminUsername.find(':') != std::string::npos || Settings.AdminPassword.size() < 12 || Settings.AdminPassword == "CHANGE-ME")
            throw std::runtime_error("Set a nonempty username (without colon) and password of at least 12 characters.");
        if (Settings.Port < 1 || Settings.Port > 65535 || Settings.Host.empty()) throw std::runtime_error("Invalid Host or Port (1..65535).");
        Sb::RESOURCE_MONITOR Monitor;
        auto Snapshot = Monitor.Sample();
        std::mutex SnapshotMutex;
        std::jthread Sampler([&](std::stop_token Stop) {
            while (!Stop.stop_requested()) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
                auto Value = Monitor.Sample();
                const std::lock_guard Lock(SnapshotMutex); Snapshot = Value;
            }
        });
        httplib::Server Server;
        Server.new_task_queue = [] { return new httplib::ThreadPool(4); };
        const auto ExpectedAuth = httplib::make_basic_authentication_header(Settings.AdminUsername, Settings.AdminPassword).second;
        const auto Authorize = [&](const httplib::Request& Request, httplib::Response& Response) {
            Response.set_header("Cache-Control", "no-store");
            Response.set_header("X-Content-Type-Options", "nosniff");
            Response.set_header("X-Frame-Options", "DENY");
            if (Request.get_header_value("Authorization") == ExpectedAuth) return true;
            Response.status = 401;
            Response.set_header("WWW-Authenticate", "Basic realm=\"SB Resources\"");
            Response.set_content("Authentication required", "text/plain"); return false;
        };
        Server.Get("/", [&](const auto& Request, auto& Response) {
            if (Authorize(Request, Response)) Response.set_content(DashboardHtml, "text/html; charset=utf-8");
        });
        Server.Get("/api/resources", [&](const auto& Request, auto& Response) {
            if (!Authorize(Request, Response)) return;
            const std::lock_guard Lock(SnapshotMutex);
            Response.set_content(nlohmann::json{
                {"CpuPercent", Snapshot.CpuPercent}, {"MemoryPercent", Snapshot.MemoryPercent()}, {"DiskPercent", Snapshot.DiskPercent()},
                {"CpuAvailable", Snapshot.CpuAvailable}, {"MemoryAvailable", Snapshot.MemoryAvailable}, {"DiskAvailable", Snapshot.DiskAvailable},
                {"MemoryUsedBytes", Snapshot.MemoryUsedBytes}, {"MemoryTotalBytes", Snapshot.MemoryTotalBytes},
                {"DiskUsedBytes", Snapshot.DiskUsedBytes}, {"DiskTotalBytes", Snapshot.DiskTotalBytes}
            }.dump(), "application/json");
        });
        std::cout << "Listening on http://" << Settings.Host << ':' << Settings.Port << "\n" << std::flush;
        if (!Server.listen(Settings.Host, Settings.Port)) throw std::runtime_error("Cannot bind HTTP listener.");
    } catch (const std::exception& Error) { std::cerr << Error.what() << '\n'; return 1; }
}
