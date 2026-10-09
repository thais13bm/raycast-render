#pragma once
#include "Ray.h"
#include "HitRecord.h"
#include <string>

class Object{
public:
    virtual ~Object() = default;
    virtual bool intersect(const Ray&, float, float, HitRecord&)const=0;
    virtual std::string debugDescription()const{return "Objeto";}
};
