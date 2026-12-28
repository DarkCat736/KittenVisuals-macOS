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
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <string>

#include <kv_object_manager.h>
#include <kv_ui.h>

using namespace filament;

using namespace std;

using json = nlohmann::json;

namespace UI {
    namespace Data {
        static int load() {
            std::ifstream file("ui_config.json");
            if (!file.is_open()) {
                std::cerr << "Could not open ui_config.json\n";
                return -1;
            }

            // Parse the file stream directly into a json object
            json config = json::parse();

            // Extract values using .get<Type>()
            std::string app_name = config["app_name"].get<std::string>();
            int width = config["window"]["width"].get<int>();
            bool fullscreen = config["fullscreen"].get<bool>();

            std::cout << app_name << " (" << width << "px)\n";
            return 0;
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
        static void inspector_defaultState() {
            //values
            static float style_roundingAmount = 4.0f;

            if (ImGui::BeginMainMenuBar()) {
                if (ImGui::BeginMenu("Edit")) {
                    if (ImGui::BeginMenu("Style")) {
                        if (ImGui::SliderFloat("UI Rounding", &style_roundingAmount, 0.0f, 10.0f)) {
                            Style::updateAllRounding(style_roundingAmount);
                        }
                        ImGui::EndMenu();
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMainMenuBar();
            }
        }
    }

    namespace Helpers {
        static void windowSizeConfigure() {
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImVec2 workPos = viewport->WorkPos;
            ImVec2 workSize = viewport->WorkSize;

            ImGui::SetNextWindowPos(ImVec2(workPos.x, workPos.y), ImGuiCond_Always, ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSizeConstraints(ImVec2(200.0f, workSize.y), ImVec2(FLT_MAX, workSize.y));
        }
    }

    namespace Style {
        static ImGuiStyle* currentStyle = nullptr;

        ImGuiStyle& get() {
            //dereference currentStyle to make it editable
            return *currentStyle;
        }

        void updateAllRounding(float roundingAmount) {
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
        }

        void init() {
            //INITIALIZE reference to the imgui style to make it work with get()
            currentStyle = &ImGui::GetStyle();

            //quick ref to style for the init function
            ImGuiStyle& editableStyle = get();


            //ROUNDING
            updateAllRounding(4.0f);
        }
    }

    //main ui flow
    void FLOW(Engine* eng, View* view, KV_OBJECT_MANAGER& objectManager) {
        //dock window to side and restrict resizing
        Helpers::windowSizeConfigure();

        ImGui::Begin("Scene Inspector");

        TopMenus::inspector_defaultState();

        ImGui::Text("Kitten Visuals - Welcome!");
        // if (ImGui::SliderFloat("Sun Intensity", &lightIntensity, 0.0f, 200000.0f)) {
        //     auto& lm = eng->getLightManager();
        //     lm.setIntensity(lm.getInstance(sunOwner.entity), lightIntensity);
        // }
        //
        ImGui::SeparatorText("Light Options");
        static ImVec4 bgColor = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
        if (ImGui::ColorEdit3("BG Color", (float*)&bgColor, ImGuiColorEditFlags_None)) {
            objectManager.clearOptions.get().clearColor = {bgColor.x, bgColor.y, bgColor.z, bgColor.w};
            objectManager.clearOptions.update();
        }
        HelpMarkers::colorInput();
        ImGui::End();
    }
}
