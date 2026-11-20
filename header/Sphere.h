#pragma once
#include "Object.h"
#include <string>

class Sphere: public Object{
    Vector3 center_;
    float   radius_;
    Material material_;
    void transformAttributes(const Matrix4&,const Matrix4&,const Matrix4&) override;
    void transformGeometryGlobal(const Matrix4&) override;
public:
    Sphere(const Vector3&,float,const Material&);
    std::shared_ptr<Object> clone()const override;
    bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const override;
    std::string debugDescription()const override;
    void writeSceneFormat(std::ostream& output)const override;
};
