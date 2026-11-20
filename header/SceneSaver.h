#pragma once

#include "Scene.h"
#include <string>

class SceneSaver{
public:
    static void saveToFile(const Scene& scene,const std::string& path);
};
