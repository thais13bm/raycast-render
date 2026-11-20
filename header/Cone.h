#pragma once
#include "Object.h"
#include <string>

class Cone: public Object{
    Vector3 baseCenter_;
    Vector3 axis_;
    float   radius_;
    float   height_;
    bool    hasBase_;
    Material material_;
    void transformAttributes(const Matrix4&,const Matrix4&,const Matrix4&) override;
    void transformGeometryGlobal(const Matrix4&) override;
public:
    Cone(const Vector3&,const Vector3&,float,float,bool hasBase=true);
    Cone(const Vector3&,const Vector3&,float,float,const Material&,bool hasBase=true);
    std::shared_ptr<Object> clone()const override;
    bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const override;
    std::string debugDescription()const override;
    void writeSceneFormat(std::ostream& output)const override;
};