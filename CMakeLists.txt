cmake_minimum_required(VERSION 3.19)
project(KittenVisuals LANGUAGES C CXX OBJCXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(FILAMENT_DIR "${CMAKE_SOURCE_DIR}/include/filament")

find_package(SDL2 REQUIRED)

include(FetchContent)

#fetch json library
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

add_executable(KittenVisuals
        src/main.cpp
        src/init.cpp
        src/kv_object_manager.cpp
        src/kv_primatives.cpp
        src/kv_ui.cpp
        src/kv_project.cpp

        include/filagui/src/ImGuiHelper.cpp
        include/filagui/src/ImGuiExtensions.cpp
        include/filagui/generated/resources/filagui_resources.c

        include/imgui/imgui.cpp
        include/imgui/imgui_draw.cpp
        include/imgui/imgui_tables.cpp
        include/imgui/imgui_widgets.cpp
        include/imgui/backends/imgui_impl_sdl2.cpp
)

#copy resources to build
add_custom_command(TARGET KittenVisuals POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:KittenVisuals>/resources"
)

add_custom_command(TARGET KittenVisuals POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/include/filament/bin/assets/tools"
        "$<TARGET_FILE_DIR:KittenVisuals>/resources/tools"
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
        "${FILAMENT_DIR}/lib/arm64"
)

file(GLOB FILAMENT_LIBS CONFIGURE_DEPENDS "${FILAMENT_DIR}/lib/arm64/*.a")

if(NOT FILAMENT_LIBS)
    message(FATAL_ERROR "No .a files found in ${CMAKE_SOURCE_DIR}/filament/lib/arm64")
endif()

add_subdirectory(include/nativefiledialog-extended-1.4.1)

target_link_libraries(KittenVisuals PRIVATE
        ${FILAMENT_LIBS}
        ${SDL2_LIBRARIES}
        nlohmann_json::nlohmann_json
        nfd
        "-framework Metal"
        "-framework QuartzCore"
        "-framework Cocoa"
        "-framework CoreVideo"
        "-framework AppKit"
        "-framework UniformTypeIdentifiers"
)
