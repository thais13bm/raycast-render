#pragma once

#include "Color.h"
#include <string>
#include <vector>

using TextureMatrix = std::vector<std::vector<Color>>;

class TextureLoader{
public:
    static TextureMatrix load(const std::string& path);
};