#pragma once
#include "Ray.h"

class Camera{
public:
    enum class Projection{
        Perspective,
        Parallel
    };
private:
    Vector3 eye_,lookAt_,up_,u_,v_,w_;
    float   focalLength_;
    Vector3 windowCenter_;
    float windowWidth_,windowHeight_;
    Projection projection_;
    float projectionAlpha_,projectionTheta_;
public:
    Camera();
    Camera(const Vector3& eye,const Vector3& lookAt,const Vector3& up,
           float legacyVerticalFovDegrees);
    void updateBasis();
    Vector3 getEye()const;
    Vector3 getLookAt()const;
    Vector3 getUp()const;
    float getfocalLength()const;
    Vector3 getWindowCenter()const;
    float getWindowWidth()const;
    float getWindowHeight()const;
    Projection getProjection()const;
    float getProjectionAlpha()const;
    float getProjectionTheta()const;
    bool setPose(const Vector3& eye,const Vector3& lookAt,const Vector3& upPoint,
                 float focalLength);
    bool setWindow(const Vector3& center,float width,float height);
    bool setProjection(Projection projection,float alpha,float theta);
    void orbit(float yawDelta,float pitchDelta);
    bool projectPoint(const Vector3&,int width,int height,float& pixelX,float& pixelY)const;
    Ray generateRay(int px,int py,int width,int height)const;
    Ray generateRay(int px,int py,int width,int height,float alpha,float theta)const;
};
