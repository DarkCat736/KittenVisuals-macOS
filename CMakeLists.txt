cmake_minimum_required(VERSION 3.19)
project(KittenVisuals LANGUAGES C CXX OBJCXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(FILAMENT_DIR "${CMAKE_SOURCE_DIR}/include/filament")

find_package(SDL2 REQUIRED)

include(FetchContent)

FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

add_executable(KittenVisuals
        src/main.cpp
        src/init.cpp
        src/kv_object_manager.cpp

        include/filagui/src/ImGuiHelper.cpp
        include/filagui/src/ImGuiExtensions.cpp
        include/filagui/generated/resources/filagui_resources.c
        src/kv_ui.cpp

        include/imgui/imgui.cpp
        include/imgui/imgui_draw.cpp
        include/imgui/imgui_tables.cpp
        include/imgui/imgui_widgets.cpp
        include/imgui/backends/imgui_impl_sdl2.cpp
)

target_include_directories(KittenVisuals PRIVATE
        "${FILAMENT_DIR}/include"
        "${CMAKE_SOURCE_DIR}/include"
        "${CMAKE_SOURCE_DIR}/src"
        ${SDL2_INCLUDE_DIRS}
        "include/filagui/include"
        "include/imgui"
        "include/filagui/generated"
        "include/filagui/generated/resources"
)

target_link_directories(KittenVisuals PRIVATE
        "${FILAMENT_DIR}/lib/arm64" # Use x86_64 on Intel Mac / Windows
)

file(GLOB FILAMENT_LIBS CONFIGURE_DEPENDS "${FILAMENT_DIR}/lib/arm64/*.a")

if(NOT FILAMENT_LIBS)
    message(FATAL_ERROR "No .a files found in ${CMAKE_SOURCE_DIR}/filament/lib/arm64")
endif()

# Link Filament, filagui, bundled ImGui, and Apple system frameworks
target_link_libraries(KittenVisuals PRIVATE
        ${FILAMENT_LIBS}
        ${SDL2_LIBRARIES}
        nlohmann_json::nlohmann_json
        "-framework Metal"
        "-framework QuartzCore"
        "-framework Cocoa"
        "-framework CoreVideo"
)
