#pragma once
#include <nlohmann/json.hpp>
#include "kv_object_manager.h"

namespace KV_PROJECT {
    namespace DataID {
        constexpr int KV_CLEAR_OPTIONS = 0;
    }

    void init(KV_OBJECT_MANAGER* objectManagerPtr);
    int save();
    int createNew();
    int saveNewProject();
    int openAndLoad();
    inline bool isSaved = true;
    extern nlohmann::json currentProject;
}