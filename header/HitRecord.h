#pragma once
#include "Vector3.h"
#include "Material.h"
#include "Texture.h"
#include <cstddef>

class Object;
class HitRecord{
public:
    float   t=0;
    Vector3 point,normal;
    float u=0,v=0;
    const Material* material = nullptr;
    const TextureMatrix* texture = nullptr;
    const Object* object=nullptr;
    std::size_t objectIndex=0;
};
