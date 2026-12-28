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
#include <init.h>
#include <kv_ui.h>
#include <kv_object_manager.h>

using namespace filament;
using namespace filagui;

const int width = 1280;
const int height = 720;

int main(int argc, char** argv) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return -1;
    }

    SDLQuitGuard sdlGuard;

    SDLWindowPtr window(
        SDL_CreateWindow(
            "Kitten Visuals",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            width, height,
            SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE | SDL_WINDOW_METAL
        )
    );


    if (!window) {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        return -1;
    }

    EnginePtr engine(
        Engine::create(Engine::Backend::METAL)
    );

    if (!engine) {
        SDL_Log("Filament engine creation failed");
        return -1;
    }

    SDLMetalViewPtr metalView(
        SDL_Metal_CreateView(window.get())
    );

    if (!metalView) {
        SDL_Log("Metal view creation failed: %s", SDL_GetError());
        return -1;
    }


    void* nativeLayer = SDL_Metal_GetLayer(metalView.get());

    if (!nativeLayer) {
        SDL_Log("Native layer creation failed");
        return -1;
    }

    SwapChainPtr swapChain(
        engine->createSwapChain(nativeLayer),
        FilamentDeleter<SwapChain>{engine.get()}
    );

    if (!swapChain) {
        SDL_Log("Swap chain creation failed");
        return -1;
    }

    RendererPtr renderer(
        engine->createRenderer(),
        FilamentDeleter<Renderer>{engine.get()}
    );

    if (!renderer) {
        SDL_Log("Renderer creation failed");
        return -1;
    }

    // main view, main scene, camera
    ScenePtr mainScene(
        engine->createScene(),
        FilamentDeleter<Scene>{engine.get()}
    );

    if (!mainScene) {
        SDL_Log("Main scene creation failed");
        return -1;
    }

    ViewPtr mainView(
        engine->createView(),
        FilamentDeleter<View>{engine.get()}
    );

    if (!mainView) {
        SDL_Log("Main view creation failed");
        return -1;
    }

    KV_OBJECT_MANAGER KV_objectManager(*renderer.get());
    KV_objectManager.init();

    CameraEntityGuard cameraOwner{
        engine.get(),
        utils::EntityManager::get().create()
    };

    Camera* camera = engine->createCamera(cameraOwner.entity);

    if (!camera) {
        SDL_Log("Camera creation failed");
        return -1;
    }

    camera->lookAt(
    {0.0, 0.0, 5.0},  // camera position
    {0.0, 0.0, 0.0},  // look-at target
    {0.0, 1.0, 0.0}   // up direction
    );

    mainView->setScene(mainScene.get());
    mainView->setCamera(camera);

    // directional light
    LightEntityGuard sunOwner{
        engine.get(),
        utils::EntityManager::get().create()
    };

    //destroy lightCreated var after check
    {
        int lightCreated =
           LightManager::Builder(LightManager::Type::DIRECTIONAL)
               .color(Color::toLinear<ACCURATE>({1.0f, 0.98f, 0.95f}))
               .intensity(100000.0f)
               .direction({0.0f, -1.0f, -1.0f})
               .build(*engine.get(), sunOwner.entity);

        if (lightCreated != 0) {
            SDL_Log("ERROR: Directional light creation failed");
            return -1;
        }
    }

    mainScene->addEntity(sunOwner.entity);

    // ui overlay
    ViewPtr uiView(
        engine->createView(),
        FilamentDeleter<View>{engine.get()}
    );

    if (!uiView) {
        SDL_Log("UI view creation failed");
        return -1;
    }

    uiView->setPostProcessingEnabled(false); // don't allow tone mapping to mess with UI colors
    uiView->setBlendMode(View::BlendMode::TRANSLUCENT); // composite ui over 3d scene

    // start imgui with default font
    auto imguiHelper = std::make_unique<ImGuiHelper>(engine.get(), uiView.get(), "");

    if (!imguiHelper) {
        SDL_Log("ImGuiHelper creation failed");
        return -1;
    }

    UI::Style::init();

    ImGui_ImplSDL2_InitForMetal(window.get());

    // handle retina scaling and window resizing
    auto updateViewports = [&]() {
        int winW, winH, drawW, drawH;
        SDL_GetWindowSize(window.get(), &winW, &winH);
        SDL_Metal_GetDrawableSize(window.get(), &drawW, &drawH);

        std::cout << winW << " " << winH << " " << drawW << " " << drawH << std::endl;

        float scaleX = (winW > 0) ? (float)drawW / (float)winW : 1.0f;
        float scaleY = (winH > 0) ? (float)drawH / (float)winH : 1.0f;

        if (drawW > 0 && drawH > 0) {
            mainView->setViewport({
                0, 0,
                (uint32_t)drawW,
                (uint32_t)drawH
            });

            uiView->setViewport({
                0, 0,
                (uint32_t)drawW,
                (uint32_t)drawH
            });

            camera->setProjection(
                45.0,
                (double)drawW / (double)drawH,
                0.1,
                100.0,
                Camera::Fov::VERTICAL
            );
        }

        imguiHelper->setDisplaySize(winW, winH, scaleX, scaleY);
    };
    updateViewports();

    // main loop
    bool running = true;
    uint64_t lastTicks = SDL_GetPerformanceCounter();
    float lightIntensity = 100000.0f;

    while (running) {
        uint64_t now = SDL_GetPerformanceCounter();
        float deltaTime = (float)(now - lastTicks) / (float)SDL_GetPerformanceFrequency();
        lastTicks = now;

        // sdl2 events to imgui
        ImGuiIO& io = ImGui::GetIO();
        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == SDL_QUIT) {
                running = false;
            }

            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    updateViewports();
            }

            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                io.AddFocusEvent(false);
            } else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                io.AddFocusEvent(true);
            }
        }

        // imgui draw lists
        imguiHelper->render(deltaTime, [&](Engine* eng, View* view) {
            UI::FLOW(eng, view, KV_objectManager);
        });

        // render scene, ui overlay
        if (renderer->beginFrame(swapChain.get())) {
            renderer->render(mainView.get());
            renderer->render(uiView.get());
            renderer->endFrame();
        }
    }

    //CLEAN UP
    ImGui_ImplSDL2_Shutdown();
    return 0;
}
