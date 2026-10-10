#pragma once
#include "Object.h"
#include <string>

class Sphere: public Object{
    Vector3 center_;
    float   radius_;
    Material material_;
public:
    Sphere(const Vector3&,float,const Material&);
    bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const override;
    std::string debugDescription()const override;
};
