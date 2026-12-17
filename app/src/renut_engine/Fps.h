#pragma once
#include <rex/cvar.h>

REXCVAR_DECLARE(bool, deadpool_fps_overlay_skip_empty);  // renut_engine/FPS.cpp (deadpool-nx)
#include <rex/ui/imgui_dialog.h>
#include <rex/ui/keybinds.h>
#include "imgui.h"
#include "renut_engine/overlays/app_imgui.h"  // renut-ultimate (port 66)
#include <chrono>
#include <memory>
#include <vector>
#include <string>

int Mua2FpsTarget();  // mua2-nx (2026-12-08): mua2_keys.cpp, the FPS counter's target

inline double cpuMS;
inline double gpuMS;
inline int flock;

class FPSCounter {
public:
    std::string name;
    void Tick();
    int AverageCount = 100;
    std::vector<float> frameTimes;
    float averageFps = 0.0f;
    float averageMs = 0.0f;
    std::chrono::steady_clock::time_point lastTick = std::chrono::steady_clock::now();
};

class FPSManager {
public:
    std::vector<std::unique_ptr<FPSCounter>> counters;
    bool showFPS = true;

    FPSCounter* GetCreateCounter(const std::string& name) {
        for (auto& counter : counters) {
            if (counter->name == name) return counter.get();
        }
        auto newCounter = std::make_unique<FPSCounter>();
        newCounter->name = name;
        FPSCounter* ptr = newCounter.get();
        counters.push_back(std::move(newCounter));
        return ptr;
    }
};

class FpsOverlayDialog : public rex::ui::ImGuiDialog {
public:
    explicit FpsOverlayDialog(rex::ui::ImGuiDrawer* drawer) : rex::ui::ImGuiDialog(drawer) {
        rex::ui::RegisterBind("bind_fps_overlay", "F1", "Toggle FPS overlay", [this] {
            if (fpsManager) fpsManager->showFPS = !fpsManager->showFPS;
            });
    }

    ~FpsOverlayDialog() {
        rex::ui::UnregisterBind("bind_fps_overlay");
    }

    FPSManager* fpsManager = nullptr;

    // blur-nx (2026-11-18, #27): only while the counter shows.
    // mua2-nx (2026-12-08, the game menu's "FPS counter" row): banjo_show_fps followed live (F1 still flips it).
    bool WantsFrame() const override {
        if (!fpsManager) return false;
        const bool key = rex::cvar::Query<bool>("banjo_show_fps");
        if (key != lastKey_) { lastKey_ = key; fpsManager->showFPS = key; }
        return fpsManager->showFPS;
    }
    mutable bool lastKey_ = false;

    void OnDraw(ImGuiIO& io) override {

        //Limit draw to every 10 frames
        if(flock > 120){ flock = 0;}
        else{ flock++; }

        if (!fpsManager || !fpsManager->showFPS) return;
        if (!AppImGuiReady()) return;  // renut-ultimate (port 66)

        // deadpool-nx (2026-11-19, v1.0.0): no window when there is nothing to show in it (no counter yet, no host or
        // generated rate): an empty dark box in the corner otherwise.
        float hostFps = static_cast<float>(rex::cvar::Query<double>("present_host_fps"));
        float generatedFps = static_cast<float>(rex::cvar::Query<double>("present_fsr3_generated_fps"));
        if (REXCVAR_GET(deadpool_fps_overlay_skip_empty) && fpsManager->counters.empty() && hostFps <= 0.5f &&
            generatedFps <= 0.5f)
            return;

        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration;

        ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.55f);
        ImGui::Begin("##FPSOverlay", nullptr, flags);

        for (auto& counter : fpsManager->counters) {
            float fps = counter->averageFps;
            // mua2-nx (2026-12-08, the user: "if tracking against a target, I believe the target of the original game
            // is 30FPS"): coloured against the target (Mua2FpsTarget: the cap, else the game's own 30 in play):
            // green at it, yellow down to 5/6 of it, red below; the target and the frame time shown.
            // 2026-12-13: with the cap Off no target is shown ("60 FPS" in the menus, not "60 / 30"); the colour is
            // then against the game's own 30.
            const int cap = Mua2FpsTarget();
            const float target = cap > 0 ? float(cap) : 30.0f;
            ImVec4 color;
            if (fps >= target - 0.5f) color = ImVec4(0.2f, 1.0f, 0.2f, 1.0f);
            else if (fps >= target * (5.0f / 6.0f)) color = ImVec4(1.0f, 0.9f, 0.0f, 1.0f);
            else color = ImVec4(1.0f, 0.15f, 0.15f, 1.0f);

            // Port 196 (S4ep1-nx's): "Shown" counts new images on the display; cpu and gpu only where a game hook
            // sets them.
            if (cap > 0) ImGui::TextColored(color, "%.0f / %.0f FPS", fps, target);
            else ImGui::TextColored(color, "%.0f FPS", fps);
            if (counter->averageMs > 0.0f) ImGui::TextColored(color, "%.1f ms", counter->averageMs);
            if (cpuMS > 0.0) ImGui::TextColored(color,"cpu: %.1fms", cpuMS);
            if (gpuMS > 0.0) ImGui::TextColored(color,"gpu: %.1fms", gpuMS);
        }

        if (hostFps > 0.5f) {
            ImGui::TextColored(ImVec4(0.65f, 0.4f, 1.0f, 1.0f), "%.0f FPS (host)", hostFps);
        }

        if (generatedFps > 0.5f) {
            ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.85f, 1.0f), "%.0f FPS (generated)",
                               generatedFps);
        }

        ImGui::End();
    }
};