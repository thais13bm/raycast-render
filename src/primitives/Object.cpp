#include "Object.h"
#include <cmath>
#include <stdexcept>

Object::~Object() = default;

const Material& Object::getMaterial()const{
    return material_;
}

void Object::setMaterial(const Material& material){
    material_=material;
}

float Object::requireUniformPositiveScale(const Matrix4& scale){
    const float x=scale(0,0),y=scale(1,1),z=scale(2,2);
    constexpr float epsilon=1.0e-6f;
    if(x<=0.0f||y<=0.0f||z<=0.0f||
       std::abs(x-y)>epsilon||std::abs(x-z)>epsilon){
        throw std::invalid_argument(
            "This parametric object requires a uniform positive scale.");
    }
    return x;
}

float Object::requireUniformPositiveRadialScale(const Matrix4& scale){
    const float x=scale(0,0),y=scale(1,1),z=scale(2,2);
    constexpr float epsilon=1.0e-6f;
    if(x<=0.0f||y<=0.0f||z<=0.0f||std::abs(x-z)>epsilon){
        throw std::invalid_argument(
            "This parametric object requires equal positive X and Z scales.");
    }
    return x;
}

std::string Object::debugDescription()const{
    return "Objeto";
}

void Object::setTranslation(float x,float y,float z){
    translationMatrix_=Matrix4::translation(x,y,z);
}

void Object::setScale(float x,float y,float z){
    scaleMatrix_=Matrix4::scale(x,y,z);
}

void Object::setRotation(float x,float y,float z){
    rotationMatrix_=Matrix4::rotationXYZ({x,y,z});
}

void Object::rotateAroundAxis(const Ray& axis,float degrees){
    transformGeometryGlobal(Matrix4::rotationAroundAxis(axis,degrees));
}

void Object::mirrorRelativeToPlane(const Vector3& point,const Vector3& normal){
    transformGeometryGlobal(Matrix4::mirrorRelativeToPlane(point,normal));
}

void Object::setShear(float x,float y,float z){
    if(!supportsShear())
        throw std::logic_error(
            "Shear transformations are only supported for meshes.");

    shearMatrix_=Matrix4::shearZ(z)*Matrix4::shearY(y)*Matrix4::shearX(x);
}

bool Object::supportsShear()const{
    return false;
}

void Object::transformAttributesWithPivot(const Matrix4& translation,
                                          const Matrix4& rotation,
                                          const Matrix4& scale,
                                          const Vector3&){
    transformAttributes(translation,rotation,scale);
}

const Matrix4& Object::shearMatrix()const{
    return shearMatrix_;
}

void Object::applyTransformations(){
    transformAttributes(translationMatrix_,rotationMatrix_,scaleMatrix_);
    translationMatrix_=Matrix4();
    scaleMatrix_=Matrix4();
    rotationMatrix_=Matrix4();
    shearMatrix_=Matrix4();
}

void Object::applyTransformationsWithPivot(const Vector3& pivot){
    transformAttributesWithPivot(
        translationMatrix_,rotationMatrix_,scaleMatrix_,pivot);
    translationMatrix_=Matrix4();
    scaleMatrix_=Matrix4();
    rotationMatrix_=Matrix4();
    shearMatrix_=Matrix4();
}
