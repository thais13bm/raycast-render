#pragma once
#include "Matrix4.h"
#include "Ray.h"
#include "HitRecord.h"
#include <memory>
#include <iosfwd>
#include <string>
#include <vector>

class Object{
    Matrix4 translationMatrix_;
    Matrix4 scaleMatrix_;
    Matrix4 rotationMatrix_;
    Matrix4 shearMatrix_;

protected:
    Material material_;
    virtual void transformAttributes(const Matrix4& translation,
                                    const Matrix4& rotation,
                                    const Matrix4& scale)=0;
    virtual void transformAttributesWithPivot(const Matrix4& translation,
                                             const Matrix4& rotation,
                                             const Matrix4& scale,
                                             const Vector3& pivot);
    virtual void transformGeometryGlobal(const Matrix4& transformation)=0;
    const Matrix4& shearMatrix()const;
    static float requireUniformPositiveScale(const Matrix4& scale);
    static float requireUniformPositiveRadialScale(const Matrix4& scale);

public:
    virtual ~Object();
    virtual std::shared_ptr<Object> clone()const=0;
    virtual bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const=0;
    virtual std::string debugDescription()const;
    virtual void writeSceneFormat(std::ostream& output)const=0;
    const Material& getMaterial()const;
    void setMaterial(const Material& material);

    void setTranslation(float x,float y,float z);
    void setScale(float x,float y,float z);
    void setRotation(float x,float y,float z);
    // Applies X, then Y, then Z shear angles to supported objects.
    void setShear(float x,float y,float z);
    void rotateAroundAxis(const Ray& axis,float degrees);
    void mirrorRelativeToPlane(const Vector3& point,const Vector3& normal);
    virtual bool supportsShear()const;
    // Bakes the pending transform matrices into the object's geometry.
    void applyTransformations();
    // Uses a shared pivot for object types that support grouped transforms.
    void applyTransformationsWithPivot(const Vector3& pivot);
};
