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
        Color(.3f,.3f,.3f), Color(.72f,.72f,.72f), Color(.2f,.2f,.2f), 16.f};
};
