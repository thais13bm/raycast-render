#pragma once
#include "Matrix4.h"
#include "Ray.h"
#include "HitRecord.h"
#include <string>
#include <vector>

class Object{
    Matrix4 translationMatrix_;
    Matrix4 scaleMatrix_;
    Matrix4 rotationMatrix_;

protected:
    virtual void transformAttributes(const Matrix4& translation,
                                    const Matrix4& rotation,
                                    const Matrix4& scale)=0;
    static float requireUniformPositiveScale(const Matrix4& scale);
    static float requireUniformPositiveRadialScale(const Matrix4& scale);

public:
    virtual ~Object();
    virtual bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const=0;
    virtual std::string debugDescription()const;

    void setTranslation(float x,float y,float z);
    void setScale(float x,float y,float z);
    void setRotation(float x,float y,float z);
    // Bakes the pending TRS matrices into the object's geometric attributes.
    void applyTransformations();
};
