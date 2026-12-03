#pragma once
#include "Object.h"
#include "Texture.h"
#include <string>
#include <vector>

struct PlaneTextureLayer{
    TextureMatrix texture;
    std::string path;
    float patchSize=100.f;
    bool hasRegion=false;
    char regionAxis='x';
    float regionBoundary=0.f;
    bool below=false;
};

class Plane: public Object{
    Vector3 point_;
    Vector3 normal_;
    Vector3 textureU_;
    Vector3 textureV_;
    Material material_;
    std::vector<PlaneTextureLayer> textures_;
    const PlaneTextureLayer* textureForPoint(const Vector3&)const;
    void transformAttributes(const Matrix4&,const Matrix4&,const Matrix4&) override;
    void transformGeometryGlobal(const Matrix4&) override;
public:
    Plane(const Vector3&,const Vector3&,const Material&);
    Plane(const Vector3&,const Vector3&,const Material&,const TextureMatrix&,
          const std::string& texturePath={},float texturePatchSize=100.f);
    Plane(const Vector3&,const Vector3&,const Material&,
          std::vector<PlaneTextureLayer>);
    Plane(const Vector3&,const Vector3&,const Vector3&);
    std::shared_ptr<Object> clone()const override;
    bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const override;
    std::string debugDescription()const override;
    void writeSceneFormat(std::ostream& output)const override;
};
