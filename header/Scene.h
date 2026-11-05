#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>
#include "Camera.h"
#include "Janela.h"
#include "Object.h"
#include "PointLight.h"

class Scene{
public:
    Camera camera;
    Janela janela;
    Color  ambientLight{.1f,.1f,.1f};
    Color  background{.03f,.04f,.08f};
    std::vector<std::shared_ptr<Object>> objects;
    std::vector<PointLight> lights;
    std::optional<std::size_t> selectedObjectIndex;
    Material selectionMaterial{
Color(0.7f, 0.7f, 0.7f),
Color(0.95f, 0.95f, 0.95f),
Color(0.6f, 0.6f, 0.6f), 16.f};
};
