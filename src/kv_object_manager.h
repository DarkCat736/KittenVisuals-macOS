#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_metal.h>
#include <filament/Engine.h>
#include <filament/Renderer.h>
#include <filament/Scene.h>
#include <filament/View.h>
#include <filament/Camera.h>
#include <filament/Viewport.h>
#include <filament/SwapChain.h>
#include <filament/LightManager.h>
#include <filament/TransformManager.h>
#include <utils/EntityManager.h>
#include <filagui/ImGuiHelper.h>
#include <backends/imgui_impl_sdl2.h>
#include <imgui.h>
#include <iostream>

//handle destruction of elements on exit
#include <RAII.h>

using namespace filament;

class KV_BG_CLEAR_OPTIONS {
public:
    Renderer::ClearOptions clearOptions;
    Renderer& renderer;

    Renderer::ClearOptions& get();

    void setDefaultVals();
    void update();
    void init();

    KV_BG_CLEAR_OPTIONS(Renderer& rendererRef);
};

class KV_OBJECT_MANAGER {
public:
    Renderer& renderer = renderer;
    KV_BG_CLEAR_OPTIONS clearOptions;

    void init();

    KV_OBJECT_MANAGER(Renderer& rendererRef);
};