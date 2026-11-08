#pragma once
#include "Ray.h"

class Camera{
    Vector3 eye_,lookAt_,up_,u_,v_,w_;
    float   fov_;
public:
    Camera();
    Camera(const Vector3&,const Vector3&,const Vector3&,float);
    void updateBasis();
    Vector3 getEye()const;
    Vector3 getLookAt()const;
    Vector3 getUp()const;
    bool setPose(const Vector3& eye,const Vector3& lookAt,const Vector3& upPoint);
    void orbit(float yawDelta,float pitchDelta);
    bool projectPoint(const Vector3&,int width,int height,float& pixelX,float& pixelY)const;
    Ray generateRay(int,int,int,int)const;
};
