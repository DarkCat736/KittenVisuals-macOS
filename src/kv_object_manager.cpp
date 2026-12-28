#include "kv_object_manager.h"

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

using namespace std;
using namespace filament;

//CLEAR OPTIONS

Renderer::ClearOptions& KV_BG_CLEAR_OPTIONS::get() {
    return KV_BG_CLEAR_OPTIONS::clearOptions;
}

void KV_BG_CLEAR_OPTIONS::setDefaultVals() {
    clearOptions.clearColor = {0.0f, 0.0f, 0.0f, 1.0f};
    clearOptions.clear = true;
}

void KV_BG_CLEAR_OPTIONS::update() {
    renderer.setClearOptions(clearOptions);
}

void KV_BG_CLEAR_OPTIONS::init() {
    setDefaultVals();
    update();
}

KV_BG_CLEAR_OPTIONS::KV_BG_CLEAR_OPTIONS(Renderer& rendererRef) : renderer(rendererRef) {}

//OBJECT MANAGER

void KV_OBJECT_MANAGER::init() {
    clearOptions.init();
}

KV_OBJECT_MANAGER::KV_OBJECT_MANAGER(Renderer& rendererRef) : renderer(rendererRef), clearOptions(renderer) {}