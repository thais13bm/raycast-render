#pragma once
#include "Object.h"
#include "Texture.h"
#include <string>

class Plane: public Object{
    Vector3 point_;
    Vector3 normal_;
    Vector3 textureU_;
    Vector3 textureV_;
    Material material_;
    TextureMatrix texture_;
    std::string texturePath_;
    float texturePatchSize_=100.f;
    void transformAttributes(const Matrix4&,const Matrix4&,const Matrix4&) override;
    void transformGeometryGlobal(const Matrix4&) override;
public:
    Plane(const Vector3&,const Vector3&,const Material&);
    Plane(const Vector3&,const Vector3&,const Material&,const TextureMatrix&,
          const std::string& texturePath={},float texturePatchSize=100.f);
    Plane(const Vector3&,const Vector3&,const Vector3&);
    std::shared_ptr<Object> clone()const override;
    bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const override;
    std::string debugDescription()const override;
    void writeSceneFormat(std::ostream& output)const override;
};
