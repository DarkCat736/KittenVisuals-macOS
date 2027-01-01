#include <nlohmann/json.hpp>

#include "kv_object_manager.h"
#include "kv_project.h"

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

void KV_BG_CLEAR_OPTIONS::update(bool save) {
    renderer.setClearOptions(clearOptions);

    if (save) {
        KV_PROJECT::currentProject.at("data").at(projectDataIndex)["r"] = clearOptions.clearColor.x;
        KV_PROJECT::currentProject.at("data").at(projectDataIndex)["g"] = clearOptions.clearColor.y;
        KV_PROJECT::currentProject.at("data").at(projectDataIndex)["b"] = clearOptions.clearColor.z;
        KV_PROJECT::isSaved = false;
    }
}

void KV_BG_CLEAR_OPTIONS::init() {
    setDefaultVals();
    update(false);
}

KV_BG_CLEAR_OPTIONS::KV_BG_CLEAR_OPTIONS(Renderer& rendererRef) : renderer(rendererRef) {}


//CAMERA


void KV_CAMERA::init(Scene& scene, View& view) {
    cameraOwner.engine = &engine;
    cameraOwner.entity = utils::EntityManager::get().create();

    camera = engine.createCamera(cameraOwner.entity);

    if (!camera) {
        SDL_Log("Camera creation failed");
    }

    updatePosAndLookAt(
        {0.0, 0.0, 5.0},  // camera position
        {0.0, 0.0, 0.0}  // look-at target
    );

    view.setScene(&scene);
    view.setCamera(camera);
}

void KV_CAMERA::updatePosAndLookAt(math::double3 const& pos, math::double3 const& lookAt) {
    camera->lookAt(pos, lookAt);
}

void KV_CAMERA::setProjection(int aspectW, int aspectH) {
    get().setProjection(
        45.0,
        (double)aspectW / (double)aspectH,
        0.1,
        100.0,
        Camera::Fov::VERTICAL
    );
}

Camera& KV_CAMERA::get() {
    return *camera;
}

KV_CAMERA::KV_CAMERA(Engine& engineRef) : engine(engineRef) {}


//LIGHT


KV_LIGHT::KV_LIGHT(Engine& engineRef) : engine(engineRef) {}

void KV_LIGHT::init(Scene& scene, LightManager::Type lightType, float intensity, math::float3 color, math::float3 direction) {
    lightOwner.engine = &engine;
    lightOwner.entity = utils::EntityManager::get().create();
    int lightCreated =
        LightManager::Builder(lightType)
            .color(Color::toLinear<ACCURATE>(color))
            .intensity(intensity)
            .direction(direction)
            .build(engine, lightOwner.entity);

        if (lightCreated != 0) {
            SDL_Log("ERROR: Directional light creation failed");
        }

    scene.addEntity(lightOwner.entity);
}


//OBJECT MANAGER


void KV_OBJECT_MANAGER::init() {
    //CLEAR OPTIONS
    clearOptions.init();
    //MAIN CAM
    mainCamera.init(mainScene, mainView);
    //SUN LIGHT
    lights.push_back(KV_LIGHT(engine));
    getSunKVLight().init(mainScene);
}

void KV_OBJECT_MANAGER::projectRequirements() {
    //CLEAR OPTIONS
    KV_PROJECT::currentProject["data"].push_back({
        {"type", KV_PROJECT::DataID::KV_CLEAR_OPTIONS},
        {"r", 0.0},
        {"g", 0.0},
        {"b", 0.0}
    });
    clearOptions.projectDataIndex = KV_PROJECT::currentProject["data"].size() - 1;
}

LightManager::Instance KV_OBJECT_MANAGER::getSunLightInstance() {
    auto& lm = engine.getLightManager();
    return lm.getInstance(lights[0].lightOwner.entity);
}

KV_LIGHT& KV_OBJECT_MANAGER::getSunKVLight() {
    return lights[0];
}

KV_OBJECT_MANAGER::KV_OBJECT_MANAGER(Renderer& rendererRef, Engine& engineRef, Scene& mainSceneRef, View& mainViewRef) : renderer(rendererRef), engine(engineRef), mainScene(mainSceneRef), mainView(mainViewRef), clearOptions(renderer), mainCamera(engine) {}