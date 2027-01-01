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

namespace KV_UI {
    void FLOW(Engine* eng, View* view, KV_OBJECT_MANAGER& objectManager);
    void init(SDL_Window& window);

    namespace Helpers {
        int systemWarning_NoYes_YesDefault(const char* title, const char* message);
        int systemWarning_YesNo_NoDefault(const char* title, const char* message);
        void systemError(const char* title, const char* message);
    }

    namespace Style {
        ImGuiStyle& get();
        void updateAllRounding(float roundingAmount, bool saveToConfig = true);
        void init();
    }

    namespace Misc {
        void aboutKVModal();
    }
}