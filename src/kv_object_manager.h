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
#include <vector>

//handle destruction of elements on exit
#include <RAII.h>

using namespace filament;

class KV_BG_CLEAR_OPTIONS {
public:
    Renderer::ClearOptions clearOptions;
    Renderer& renderer;

    Renderer::ClearOptions& get();

    void setDefaultVals();
    void update(bool save = true);
    void init();

    int projectDataIndex = -1;

    KV_BG_CLEAR_OPTIONS(Renderer& rendererRef);
};

class KV_CAMERA {
public:
    Engine& engine;
    CameraEntityGuard cameraOwner;
    Camera* camera;

    Camera& get();
    void setProjection(int aspectW, int aspectH);
    void updatePosAndLookAt(math::double3 const& pos, math::double3 const& lookAt);
    void init(Scene& scene, View& view);

    KV_CAMERA(Engine& engineRef);
};

class KV_LIGHT {
public:
    Engine& engine;
    LightEntityGuard lightOwner;

    void init(Scene& scene, LightManager::Type lightType = LightManager::Type::DIRECTIONAL, float intensity = 100000.0f, math::float3 color = {1.0f, 1.0f, 1.0f}, math::float3 direction = {0.0f, -1.0f, -1.0f});

    KV_LIGHT(Engine& engineRef);
};

class KV_OBJECT_MANAGER {
public:
    Renderer& renderer = renderer;
    Engine& engine = engine;
    Scene& mainScene = mainScene;
    View& mainView = mainView;
    KV_BG_CLEAR_OPTIONS clearOptions;
    KV_CAMERA mainCamera;
    std::vector<KV_LIGHT> lights;

    void init();
    void projectRequirements();
    LightManager::Instance getSunLightInstance();
    KV_LIGHT& getSunKVLight();

    KV_OBJECT_MANAGER(Renderer& rendererRef, Engine& engineRef, Scene& mainSceneRef, View& mainViewRef);
};