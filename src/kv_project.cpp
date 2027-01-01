#include <nlohmann/json.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <nfd.h>
#include <stdio.h>
#include <stdlib.h>

#include "kv_project.h"
#include "kv_ui.h"
#include "kv_object_manager.h"

using json = nlohmann::json;
using namespace std;

static string getUTCTimeString() {
    auto now = chrono::system_clock::now();
    time_t time = chrono::system_clock::to_time_t(now);

    tm utc_tm{};
    gmtime_r(&time, &utc_tm);

    ostringstream oss;
    oss << put_time(&utc_tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

namespace KV_PROJECT {
    json currentProject;
    KV_OBJECT_MANAGER* KV_objectManager = nullptr;

    namespace DataID {
        //data IDs defined in header
    }

    namespace DataParsers {
        int KV_CLEAR_OPTIONS(int jsonIterator) {
            KV_objectManager->clearOptions.projectDataIndex = jsonIterator;
            KV_objectManager->clearOptions.clearOptions.clearColor = {currentProject["data"][jsonIterator]["r"].get<double>(), currentProject["data"][jsonIterator]["g"].get<double>(), currentProject["data"][jsonIterator]["b"].get<double>(), 1.0f};
            KV_objectManager->clearOptions.update(false);
            return 0;
        }
    }

    void init(KV_OBJECT_MANAGER* objectManagerPtr) {
        currentProject = json::object();
        KV_objectManager = objectManagerPtr;
        createNew();
    }

    int saveNewProject() {
        //save dialog
        NFD_Init();

        nfdu8char_t *outPath;
        nfdu8filteritem_t filters[0] = {};
        nfdsavedialogu8args_t args = {0};
        args.filterList = filters;
        args.filterCount = 0;
        nfdresult_t result = NFD_SaveDialogU8_With(&outPath, &args);

        if (result == NFD_OKAY) {
            //set root directory for all project files
            currentProject["location"] = outPath;
            //set project name to given save name (project directory name)
            currentProject["name"] = std::filesystem::path(currentProject["location"].get<string>()).filename().string();
            NFD_FreePathU8(outPath);
        } else if (result == NFD_CANCEL) {
            cout << "User cancelled saving, cancel save." << endl;
            return -1;
        } else {
            cout << "Error saving project file: " << NFD_GetError() << endl;
            KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Failed to get project path from file picker.");
            return -1;
        }

        NFD_Quit();

        //init project directory and double check it is empty
        if (filesystem::create_directory(currentProject["location"].get<string>())) {
            std::cout << "Project directory created.\n";
        } else {
            std::cout << "Project directory already exists or could not be created. Assuming project already exists.\n";
            //ask if user wants to overwrite current project
            int dialogResult = KV_UI::Helpers::systemWarning_YesNo_NoDefault("Overwrite warning", "The directory you chose to save your project already contains files. Do you want to ERASE and OVERWRITE these files?");

            if (dialogResult == 0) {
                //continue making project, delete existing files
                cout << "Overwriting existing files.\n";
                for (const auto& entry : filesystem::directory_iterator(currentProject["location"].get<string>())) {
                    filesystem::remove_all(entry.path());
                }
            } else if (dialogResult == 1) {
                //user cancelled
                cout << "User cancelled save.\n";
                return 1;
            } else {
                cout << "Save cancelled due to dialog error.\n";
                KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Failed to save project due to dialog error.");
                return -1;
            }
        }

        //create project files directory
        if (filesystem::create_directory(currentProject["location"].get<string>() + "/files")) {
            cout << "Project files directory created.\n";
        } else {
            cout << "Project files directory creation failed.\n";
            KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Creating project file directory failed.");
            return -1;
        }

        //set edited date
        currentProject["dateEdited"] = getUTCTimeString();

        //create project data file and save the in-program json
        ofstream file(currentProject["location"].get<string>() + "/project_data.json");
        if (!file.is_open()) {
            cerr << "Could not create project file for save\n";
            KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Could not create project data file for save.");
            return -1;
        }
        file << setw(4) << currentProject << endl;
        isSaved = true;

        //TODO: save project files to new directory when performing save as operation

        return 0;
    }

    int save() {
        //check if project already has location and if not pass to other func
        if (currentProject["location"].is_null()) {
            cout << "Current project location null, save as new.\n";
            return saveNewProject();
        }

        //set edited date
        currentProject["dateEdited"] = getUTCTimeString();

        //open project data file and save the in-program json
        ofstream file(currentProject["location"].get<string>() + "/project_data.json");
        if (!file.is_open()) {
            cerr << "Could not open project file for save\n";
            KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Could not open project data file for save.");
            return -1;
        }
        file << setw(4) << currentProject << endl;
        isSaved = true;

        return 0;
    }

    int projectDataParse() {
        if (currentProject.contains("data") && currentProject["data"].is_array()) {
            int i = 0;

            for (const auto& item : currentProject["data"]) {
                switch (item["type"].get<int>()) {
                case DataID::KV_CLEAR_OPTIONS:
                    if (DataParsers::KV_CLEAR_OPTIONS(i) != 0) {
                        return -1;
                    }
                    break;
                default:
                    std::cout << "Invalid data type.\n";
                    KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Invalid data type in project data file. Are you loading a project from a newer version of KittenVisuals?");
                    return -1;
                    break;
                }

                ++i;
            }
        } else {
            KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Project data structure not found or corrupted.");
            return -1;
        }

        return 0;
    }

    int createNew() {
        //save project if it isn't empty and isn't saved
        if (!currentProject.empty() && !isSaved) {
            int dialogResult = KV_UI::Helpers::systemWarning_NoYes_YesDefault("Unsaved project warning", "Would you like to save the current project before creating a new one?");
            if (dialogResult == 0) {
                cout << "Current unsaved project not saved before new project." << endl;
            } else if (dialogResult == 1) {
                if (save() != 0) {
                    KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Current project save failed. Aborting new project.");
                    return -1;
                }
            } else {
                cout << "Dialog error, create new project failed." << endl;
                KV_UI::Helpers::systemError("KV_PROJECT ERROR", "New project creation failed due to dialog error.");
                return -1;
            }
        }

        currentProject.clear();

        //initialize new project values
        currentProject["name"] = "Untitled project";
        currentProject["dateCreated"] = getUTCTimeString();
        currentProject["dateEdited"] = getUTCTimeString();
        currentProject["location"] = nullptr;
        currentProject["files"] = json::array();
        currentProject["data"] = json::array();

        KV_objectManager->projectRequirements();

        projectDataParse();

        isSaved = false;

        return 0;
    }

    int openAndLoad() {
        //save project if it isn't empty and isn't saved
        if (!currentProject.empty() && !isSaved) {
            int dialogResult = KV_UI::Helpers::systemWarning_NoYes_YesDefault("Unsaved project warning", "Would you like to save the current project before opening a different one?");
            if (dialogResult == 0) {
                cout << "Current unsaved project not saved before open project." << endl;
            } else if (dialogResult == 1) {
                if (save() != 0) {
                    KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Current project save failed. Aborting open project.");
                    return -1;
                }
            } else {
                cout << "Dialog error, open project failed." << endl;
                KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Open project failed due to dialog error.");
                return -1;
            }
        }

        //open dialog
        NFD_Init();

        nfdu8char_t *outPath = nullptr;
        nfdpickfolderu8args_t args = {0};
        nfdresult_t result = NFD_PickFolderU8_With(&outPath, &args);

        if (result == NFD_OKAY) {
            cout << "Opening and loading " << outPath << endl;
        } else if (result == NFD_CANCEL) {
            cout << "User cancelled open project." << endl;
            return -1;
        } else {
            cout << "Error opening project: " << NFD_GetError() << endl;
            KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Failed to get project path from file picker.");
            return -1;
        }

        string directoryStringVer(outPath);

        //load json project data
        ifstream file((directoryStringVer + "/project_data.json").c_str());
        if (!file.is_open()) {
            std::cerr << "Could not open project data for load\n";
            KV_UI::Helpers::systemError("KV_PROJECT ERROR", "Failed to load project data file.");
            return -1;
        }

        currentProject.clear();
        currentProject = json::parse(file);

        NFD_FreePathU8(outPath);
        NFD_Quit();

        isSaved = true;

        //TODO: destroy all existing loaded project elements

        return projectDataParse();
    }
}