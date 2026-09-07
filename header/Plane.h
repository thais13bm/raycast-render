#pragma once
#include "Object.h"

class Plane: public Object{
    Vector3 point_;
    Vector3 normal_;
    Material material_;
public:
    Plane(const Vector3&,const Vector3&,const Material&);
    Plane(const Vector3&,const Vector3&,const Vector3&);
    bool intersect(const Ray&,float,float,HitRecord&)const override;
};
