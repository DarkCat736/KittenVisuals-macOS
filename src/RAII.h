
#pragma once

#include <memory>

#include <SDL2/SDL.h>
#include <SDL2/SDL_metal.h>

#include <filament/Engine.h>
#include <filament/Renderer.h>
#include <filament/SwapChain.h>
#include <filament/Scene.h>
#include <filament/View.h>
#include <filament/Camera.h>
#include <filament/LightManager.h>

#include <utils/EntityManager.h>

//sdl resource management

struct SDLWindowDeleter {
    void operator()(SDL_Window* window) const {
        if (window) {
            SDL_DestroyWindow(window);
        }
    }
};

using SDLWindowPtr = std::unique_ptr<SDL_Window, SDLWindowDeleter>;


struct SDLMetalViewDeleter {
    void operator()(void* view) const {
        if (view) {
            SDL_Metal_DestroyView(view);
        }
    }
};

using SDLMetalViewPtr = std::unique_ptr<void, SDLMetalViewDeleter>;

// filament engine management

struct EngineDeleter {
    void operator()(filament::Engine* engine) const {
        if (engine) {
            filament::Engine::destroy(&engine);
        }
    }
};

using EnginePtr = std::unique_ptr<filament::Engine, EngineDeleter>;


// generic filament resource management

template<typename T>
struct FilamentDeleter {
    filament::Engine* engine = nullptr;

    void operator()(T* resource) const {
        if (engine && resource) {
            engine->destroy(resource);
        }
    }
};

template<typename T>
using FilamentPtr = std::unique_ptr<T, FilamentDeleter<T>>;

// convenient aliases

using RendererPtr = FilamentPtr<filament::Renderer>;
using SwapChainPtr = FilamentPtr<filament::SwapChain>;
using ScenePtr = FilamentPtr<filament::Scene>;
using ViewPtr = FilamentPtr<filament::View>;

// filament entities

struct CameraEntityGuard {
    filament::Engine* engine = nullptr;
    utils::Entity entity{};

    ~CameraEntityGuard() {
        if (engine && entity) {
            engine->destroyCameraComponent(entity);
            utils::EntityManager::get().destroy(entity);
        }
    }
};

struct LightEntityGuard {
    filament::Engine* engine = nullptr;
    utils::Entity entity{};

    ~LightEntityGuard() {
        if (engine && entity) {
            engine->getLightManager().destroy(entity);
            utils::EntityManager::get().destroy(entity);
        }
    }
};

// sdl initialization management

struct SDLQuitGuard {
    ~SDLQuitGuard() {
        SDL_Quit();
    }
};
