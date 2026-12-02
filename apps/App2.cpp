#include "ResourceMonitor.hpp"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>
#include <array>
#include <chrono>
#include <memory>

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    {
        const std::unique_ptr<GLFWwindow, decltype(&glfwDestroyWindow)> pWindow(
            glfwCreateWindow(1000, 700, "SB System Resources", nullptr, nullptr), glfwDestroyWindow);
        if (!pWindow) { glfwTerminate(); return 1; }
        glfwMakeContextCurrent(pWindow.get()); glfwSwapInterval(1);
        IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGui::StyleColorsDark();
        if (!ImGui_ImplGlfw_InitForOpenGL(pWindow.get(), true)) { ImGui::DestroyContext(); return 1; }
        if (!ImGui_ImplOpenGL3_Init("#version 130")) { ImGui_ImplGlfw_Shutdown(); ImGui::DestroyContext(); return 1; }
        Sb::RESOURCE_MONITOR Monitor;
        Sb::RESOURCE_SNAPSHOT Value = Monitor.Sample();
        std::array<float, 60> Cpu{}, Memory{}, Disk{};
        int Offset{};
        bool ShowResources = true;
        auto Last = std::chrono::steady_clock::now();
        while (!glfwWindowShouldClose(pWindow.get())) {
            glfwPollEvents();
            const auto Now = std::chrono::steady_clock::now();
            if (Now - Last >= std::chrono::seconds(1)) {
                Value = Monitor.Sample(); Last = Now;
                Cpu[static_cast<std::size_t>(Offset)] = static_cast<float>(Value.CpuPercent);
                Memory[static_cast<std::size_t>(Offset)] = static_cast<float>(Value.MemoryPercent());
                Disk[static_cast<std::size_t>(Offset)] = static_cast<float>(Value.DiskPercent());
                Offset = (Offset + 1) % 60;
            }
            ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame();
            if (ImGui::BeginMainMenuBar()) {
                if (ImGui::BeginMenu("Options")) {
                    ImGui::MenuItem("Show system resources utilization", nullptr, &ShowResources);
                    if (ImGui::MenuItem("Exit")) glfwSetWindowShouldClose(pWindow.get(), GLFW_TRUE);
                    ImGui::EndMenu();
                }
                ImGui::EndMainMenuBar();
            }
            if (ShowResources) {
                ImGui::SetNextWindowPos(ImVec2(20, 45), ImGuiCond_FirstUseEver);
                ImGui::SetNextWindowSize(ImVec2(950, 620), ImGuiCond_FirstUseEver);
                ImGui::Begin("System resources", &ShowResources);
                ImGui::TextUnformatted("CPU, physical memory and system volume | 1 second refresh | 60 second history");
                const auto Gauge = [&](const char* pLabel, double Percent, bool Available, const std::array<float,60>& History) {
                    ImGui::Text("%s: %.1f%% %s", pLabel, Percent, Available ? "" : "(unavailable / warming up)");
                    ImGui::ProgressBar(static_cast<float>(Percent / 100.0), ImVec2(-1, 18));
                    ImGui::PushID(pLabel);
                    ImGui::PlotLines("##History", History.data(), 60, Offset, nullptr, 0, 100, ImVec2(-1, 105));
                    ImGui::PopID();
                };
                Gauge("CPU", Value.CpuPercent, Value.CpuAvailable, Cpu);
                Gauge("Memory", Value.MemoryPercent(), Value.MemoryAvailable, Memory);
                Gauge("Disk", Value.DiskPercent(), Value.DiskAvailable, Disk);
                ImGui::End();
            }
            ImGui::Render();
            int Width{}, Height{}; glfwGetFramebufferSize(pWindow.get(), &Width, &Height);
            glViewport(0, 0, Width, Height); glClearColor(.07F,.09F,.13F,1.F); glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); glfwSwapBuffers(pWindow.get());
        }
        ImGui_ImplOpenGL3_Shutdown(); ImGui_ImplGlfw_Shutdown(); ImGui::DestroyContext();
    }
    glfwTerminate();
}
