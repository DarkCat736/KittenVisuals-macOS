#pragma once

#include <filament/Engine.h>
#include <filament/Renderer.h>
#include <filament/Scene.h>
#include <filament/View.h>
#include <filament/Camera.h>
#include <filament/Viewport.h>
#include <filament/SwapChain.h>
#include <filament/LightManager.h>
#include <filament/TransformManager.h>
#include <imgui.h>

#include <kv_object_manager.h>

using namespace filament;

namespace UI {
    void FLOW(Engine* eng, View* view, KV_OBJECT_MANAGER& objectManager);

    namespace Style {
        ImGuiStyle& get();
        void updateAllRounding(float roundingAmount, bool saveToConfig = true);
        void init();
    }
}