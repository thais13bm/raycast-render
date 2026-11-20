#pragma once
#include "Object.h"
#include <string>

class Cylinder: public Object{
    Vector3 baseCenter_;
    Vector3 axis_;
    float   radius_;
    float   height_;
    bool    hasCaps_;
    Material material_;
    void transformAttributes(const Matrix4&,const Matrix4&,const Matrix4&) override;
    void transformGeometryGlobal(const Matrix4&) override;
public:
    Cylinder(const Vector3&,const Vector3&,float,float,bool hasCaps=true);
    Cylinder(const Vector3&,const Vector3&,float,float,const Material&,bool hasCaps=true);
    std::shared_ptr<Object> clone()const override;
    bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const override;
    std::string debugDescription()const override;
    void writeSceneFormat(std::ostream& output)const override;
};