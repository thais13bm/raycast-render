#pragma once
#include "Object.h"
#include <string>

class Cone: public Object{
    Vector3 baseCenter_;
    Vector3 axis_;
    float   radius_;
    float   height_;
    Material material_;
public:
    Cone(const Vector3&,const Vector3&,float,float);
    Cone(const Vector3&,const Vector3&,float,float,const Material&);
    bool intersect(const Ray&,float,float,HitRecord&)const override;
    std::string debugDescription()const override;
};