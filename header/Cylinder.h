#pragma once
#include "Object.h"

class Cylinder: public Object{
    Vector3 baseCenter_;
    Vector3 axis_;
    float   radius_;
    float   height_;
    Material material_;
public:
    Cylinder(const Vector3&,const Vector3&,float,float);
    Cylinder(const Vector3&,const Vector3&,float,float,const Material&);
    bool intersect(const Ray&,float,float,HitRecord&)const override;
};