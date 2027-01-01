#include <nlohmann/json.hpp>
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
#include <fstream>
#include <iostream>
#include <string>
#include <SDL2/SDL.h>

#include <kv_object_manager.h>
#include <kv_ui.h>

#include "kv_project.h"

using namespace filament;

using namespace std;

using json = nlohmann::json;

namespace KV_UI {
    static SDL_Window* window = nullptr;

    namespace Data {
        json current;

        static int load() {
            ifstream file("ui_config.json");
            if (!file.is_open()) {
                std::cerr << "Could not open ui_config.json for load\n";
                return -1;
            }

            current.clear();
            current = json::parse(file);

            std::cout << "UI config loaded from disk\n";

            return 0;
        }

        static int save() {
            ofstream file("ui_config.json");
            if (!file.is_open()) {
                std::cerr << "Could not open ui_config.json for save\n";
                return -1;
            }
            file << std::setw(4) << current << std::endl;

            return 0;
        }

        //DEFAULT UI SETTINGS
        static int setDefaults() {

            current.clear();

            current["roundingAmount"] = 4.0f;

            std::cout << "Reset UI config to defaults\n";

            return 0;
        }

        static void pushDataToUI() {
            //ROUNDING
            Style::updateAllRounding(Data::current["roundingAmount"].get<float>(), false);

            std::cout << "Pushed UI config data to UI\n";
        }
    }

    namespace HelpMarkers {
        static void custom(const char* desc) {
            ImGui::TextDisabled("(?)");
            if (ImGui::BeginItemTooltip()) {
                ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
                ImGui::TextUnformatted(desc);
                ImGui::PopTextWrapPos();
                ImGui::EndTooltip();
            }
        }

        static void colorInput() {
            ImGui::SameLine();
            custom("Left click the square for a color picker.\nRight click the square for input options.\nCmd+Click any of the inputs to type a value.");
        }
    }

    namespace TopMenus {
        static void uiStyleMenu() {
            //values
            float style_roundingAmount = Data::current["roundingAmount"].get<float>();

            if (ImGui::BeginMenu("Style")) {
                if (ImGui::SliderFloat("UI Rounding", &style_roundingAmount, 0.0f, 10.0f)) {
                    Style::updateAllRounding(style_roundingAmount, true);
                }

                if (ImGui::MenuItem("Reset UI Settings to Defaults")) {
                    Data::setDefaults();
                    Data::save();
                    Data::pushDataToUI();
                }

                ImGui::EndMenu();
            }
        }

        static void defaultState() {
            //values
            bool openAboutModal = false;

            if (ImGui::BeginMainMenuBar()) {
                if (ImGui::BeginMenu("File")) {
                    if (ImGui::MenuItem("New Project")) {
                        KV_PROJECT::createNew();
                    }

                    if (ImGui::MenuItem("Open Project...")) {
                        KV_PROJECT::openAndLoad();
                    }

                    ImGui::Separator();

                    if (ImGui::MenuItem("Save")) {
                        KV_PROJECT::save();
                    }

                    if (ImGui::MenuItem("Save As...")) {
                        KV_PROJECT::saveNewProject();
                    }

                    ImGui::Separator();

                    if (ImGui::MenuItem("About KittenVisuals...")) {
                        openAboutModal = true;
                    }

                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("Edit")) {

                    uiStyleMenu();

                    ImGui::EndMenu();
                }
                ImGui::EndMainMenuBar();
            }

            if (openAboutModal) {
                openAboutModal = false;
                ImGui::OpenPopup("About KittenVisuals");
            }
            Misc::aboutKVModal();
        }
    }

    namespace Helpers {
        static void windowSizeConfigureLeft() {
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImVec2 workPos = viewport->WorkPos;
            ImVec2 workSize = viewport->WorkSize;

            ImGui::SetNextWindowPos(ImVec2(workPos.x, workPos.y), ImGuiCond_Always, ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSizeConstraints(ImVec2(200.0f, workSize.y), ImVec2(FLT_MAX, workSize.y));
        }

        static void windowSizeConfigureRight() {
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImVec2 workPos = viewport->WorkPos;
            ImVec2 workSize = viewport->WorkSize;

            ImGui::SetNextWindowPos(ImVec2(workSize.x, workPos.y), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
            ImGui::SetNextWindowSizeConstraints(ImVec2(200.0f, workSize.y), ImVec2(FLT_MAX, workSize.y));
        }

        int systemWarning_NoYes_YesDefault(const char* title, const char* message) {
            const SDL_MessageBoxButtonData buttons[] = {
                { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Yes" },
                { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "No" },
            };

            const SDL_MessageBoxData messageBoxData = {
                SDL_MESSAGEBOX_WARNING,
                window,
                title,
                message,
                SDL_arraysize(buttons),
                buttons,
                nullptr
            };

            int buttonID = -1;
            if (SDL_ShowMessageBox(&messageBoxData, &buttonID) < 0) {
                SDL_Log("Error displaying SDL warning box");
                return -1;
            }
            return buttonID;
        }

        int systemWarning_YesNo_NoDefault(const char* title, const char* message) {
            const SDL_MessageBoxButtonData buttons[] = {
                { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "No" },
                { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Yes" },
            };

            const SDL_MessageBoxData messageBoxData = {
                SDL_MESSAGEBOX_WARNING,
                window,
                title,
                message,
                SDL_arraysize(buttons),
                buttons,
                nullptr
            };

            int buttonID = -1;
            if (SDL_ShowMessageBox(&messageBoxData, &buttonID) < 0) {
                SDL_Log("Error displaying SDL warning box");
                return -1;
            }
            return buttonID;
        }

        void systemError(const char* title, const char* message) {
            if (SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message, window) < 0) {
                cout << "Error dialog failed.\n";
            }
        }
    }

    namespace Style {
        static ImGuiStyle* currentStyle = nullptr;

        ImGuiStyle& get() {
            //dereference currentStyle to make it editable
            return *currentStyle;
        }

         void updateAllRounding(float roundingAmount, bool saveToConfig) {
            //quick ref to style
            ImGuiStyle& editableStyle = get();

            //ROUNDING
            editableStyle.TabRounding = roundingAmount;
            editableStyle.WindowRounding = roundingAmount;
            editableStyle.ChildRounding = roundingAmount;
            editableStyle.DragDropTargetRounding = roundingAmount;
            editableStyle.FrameRounding = roundingAmount;
            editableStyle.GrabRounding = roundingAmount;
            editableStyle.PopupRounding = roundingAmount;
            editableStyle.ScrollbarRounding = roundingAmount;
            editableStyle.TreeLinesRounding = roundingAmount;

            //SAVE TO CONFIG
            if (saveToConfig) {
                Data::current["roundingAmount"] = roundingAmount;
                Data::save();
            }
        }

        void init() {
            //INITIALIZE reference to the imgui style to make it work with get()
            currentStyle = &ImGui::GetStyle();

            //quick ref to style for the init function
            ImGuiStyle& editableStyle = get();

            //LOAD CONFIG
            if (Data::load() != 0) {
                Data::setDefaults();
                Data::save();
            }

            Data::pushDataToUI();
        }
    }

    namespace Misc {
        static void splashScreen() {
            if (ImGui::GetFrameCount() == 1) {
                ImGui::OpenPopup("Welcome!");
            }

            ImVec2 center = ImGui::GetMainViewport()->GetCenter();
            ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

            if (ImGui::BeginPopupModal("Welcome!", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Welcome to Kitten Visuals!");
                ImGui::Text("This software is in early development, so expect many bugs and WIP features.");
                ImGui::Text("For documentation, questions, or bug reports, visit the GitHub at ");
                ImGui::SameLine(0.0f, 0.0f);
                ImGui::TextLinkOpenURL("github.com/DarkCat736/KittenVisuals-macOS", "https://github.com/DarkCat736/KittenVisuals-macOS");

                ImGui::Separator();

                if (ImGui::Button("Get Started", ImVec2(120, 0))) {
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }
        }

        void aboutKVModal() {
            ImVec2 center = ImGui::GetMainViewport()->GetCenter();
            ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

            if (ImGui::BeginPopupModal("About KittenVisuals", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("KittenVisuals is a theatrical lighting visualizer,\nbuilt to support as many fixtures as possible and to portray them realistically.");
                ImGui::Text("This software is in early development, so expect many bugs and WIP features.");
                ImGui::Text("For documentation, questions, or bug reports, visit the GitHub at ");
                ImGui::SameLine(0.0f, 0.0f);
                ImGui::TextLinkOpenURL("github.com/DarkCat736/KittenVisuals-macOS", "https://github.com/DarkCat736/KittenVisuals-macOS");

                ImGui::Separator();

                ImGui::Text("Project created by Kiran Hayden");
                ImGui::Text("Project licensed under the MIT License");
                ImGui::Text("KittenVisuals copyright (c) 2027 Kiran Hayden");

                ImGui::Separator();

                if (ImGui::Button("Close", ImVec2(120, 0))) {
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }
        }
    }

    //main ui flow
    void FLOW(Engine* eng, View* view, KV_OBJECT_MANAGER& objectManager) {
        //splash screen, only runs on first frame
        Misc::splashScreen();

        TopMenus::defaultState();

        //dock window to side and restrict resizing
        Helpers::windowSizeConfigureLeft();

        //INSPECTOR
        ImGui::Begin(((KV_PROJECT::isSaved ? "" : "* ") + KV_PROJECT::currentProject["name"].get<string>() + " - Inspector").c_str());

        ImGui::Text("Welcome to Kitten Visuals!");
        // if (ImGui::SliderFloat("Sun Intensity", &lightIntensity, 0.0f, 200000.0f)) {
        //     auto& lm = eng->getLightManager();
        //     lm.setIntensity(lm.getInstance(sunOwner.entity), lightIntensity);
        // }
        //

        ImGui::End();


        //dock window to side and restrict resizing
        Helpers::windowSizeConfigureRight();

        //LIBRARIES, HIERARCHY
        ImGui::Begin("Project");

        if (ImGui::BeginTabBar("Project Tab Bar")) {
            if (ImGui::BeginTabItem("Hierarchy")) {
                ImGui::Text("Hierarchy...");
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Files")) {
                ImGui::Text("Files...");
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Settings")) {

                ImGui::SeparatorText("Project Light Options");
                ImVec4 bgColor = ImVec4(
                    KV_PROJECT::currentProject["data"][objectManager.clearOptions.projectDataIndex]["r"].get<double>(),
                    KV_PROJECT::currentProject["data"][objectManager.clearOptions.projectDataIndex]["g"].get<double>(),
                    KV_PROJECT::currentProject["data"][objectManager.clearOptions.projectDataIndex]["b"].get<double>(),
                    1.0f
                );

                if (ImGui::ColorEdit3("BG Color", (float*)&bgColor, ImGuiColorEditFlags_None)) {
                    objectManager.clearOptions.get().clearColor = {bgColor.x, bgColor.y, bgColor.z, bgColor.w};
                    objectManager.clearOptions.update();
                }

                HelpMarkers::colorInput();

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }

    void init(SDL_Window& windowRef) {
        window = &windowRef;
    }
}
