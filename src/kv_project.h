#pragma once
#include <nlohmann/json.hpp>

namespace KV_PROJECT {
    void init();
    int save();
    int createNew();
    int saveNewProject();
    inline nlohmann::json currentProject;
}