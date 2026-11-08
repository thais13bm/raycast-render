#include "Camera.h"
#include <algorithm>
#include <cmath>

Camera::Camera():eye_(0,0,0),lookAt_(0,0,-5),up_(0,1,0),fov_(45){updateBasis();}

Camera::Camera(const Vector3&e,const Vector3&l,const Vector3&u,float f):eye_(e),lookAt_(l),up_(u),fov_(f){updateBasis();}

void Camera::updateBasis(){
    w_ = (eye_-lookAt_).normalized();
    u_ = up_.cross(w_).normalized();
    v_ = w_.cross(u_).normalized();
}

Vector3 Camera::getEye()const{
    return eye_;
}

Vector3 Camera::getLookAt()const{
    return lookAt_;
}

Vector3 Camera::getUp()const{
    return up_;
}

bool Camera::setPose(const Vector3& eye,const Vector3& lookAt,const Vector3& upPoint){
    const Vector3 up=upPoint-eye;
    const Vector3 view=lookAt-eye;
    const float viewLength=view.length();
    const float upLength=up.length();
    if(!std::isfinite(eye.x)||!std::isfinite(eye.y)||!std::isfinite(eye.z)||
       !std::isfinite(lookAt.x)||!std::isfinite(lookAt.y)||!std::isfinite(lookAt.z)||
       !std::isfinite(upPoint.x)||!std::isfinite(upPoint.y)||!std::isfinite(upPoint.z)||
       !std::isfinite(viewLength)||!std::isfinite(upLength)||
       viewLength<=1e-8f||upLength<=1e-8f||
       view.normalized().cross(up.normalized()).length()<=1e-6f){
        return false;
    }

    eye_=eye;
    lookAt_=lookAt;
    up_=up;
    updateBasis();
    return true;
}

bool Camera::projectPoint(const Vector3& point,int width,int height,
                          float& pixelX,float& pixelY)const{
    if(width<=0||height<=0)return false;

    constexpr float PI=3.14159265358979323846f;
    const Vector3 relative=point-eye_;
    const float depth=relative.dot(-w_);
    if(depth<=1e-8f)return false;

    const float halfHeight=std::tan((fov_*PI/180.f)*.5f);
    const float halfWidth=static_cast<float>(width)/height*halfHeight;
    const float normalizedX=relative.dot(u_)/(depth*halfWidth);
    const float normalizedY=relative.dot(v_)/(depth*halfHeight);
    pixelX=(normalizedX+1.f)*.5f*width;
    pixelY=(1.f-normalizedY)*.5f*height;
    return std::isfinite(pixelX)&&std::isfinite(pixelY);
}

void Camera::orbit(float yawDelta,float pitchDelta){
    constexpr float PI=3.14159265358979323846f;
    const Vector3 offset=eye_-lookAt_;
    const float radius=offset.length();
    if(radius<=1e-8f)return;

    float yaw=std::atan2(offset.z,offset.x)+yawDelta;
    float pitch=std::asin(std::clamp(offset.y/radius,-1.f,1.f))+pitchDelta;
    pitch=std::clamp(pitch,-PI*.5f+1e-4f,PI*.5f-1e-4f);
    const float horizontalRadius=radius*std::cos(pitch);
    eye_=lookAt_+Vector3(horizontalRadius*std::cos(yaw),
                         radius*std::sin(pitch),
                         horizontalRadius*std::sin(yaw));
    updateBasis();
}

Ray Camera::generateRay(int px,int py,int width,int height)const{
 // STUDENT TODO 2: gerar raio primario para o centro do pixel.
    constexpr float PI = 3.14159265358979323846f;
    float  aspect      = float(width)/height;
    float  hh          = std::tan((fov_*PI/180.f)*.5f);
    float  hw          = aspect*hh;
    float  sx          = ((px+.5f)/width)*2.f - 1.f;
    float  sy          = 1.f - ((py+.5f)/height)*2.f;
    /*
    float  hj          = std::tan((fov_*PI/180.f)*.5f)*std::abs(eye_.z)*2.f;
    float  wj          = aspect*hj;
    float  deltax      = wj/width;
    float  deltay      = hj/height;
    float  cpx = -wj/2.f + deltax/2.f + px*deltax;
    float  cpy = -hj/2.f + deltay/2.f + py*deltay;
    float  cpz =  lookAt_.z;
    Vector3 dr = Vector3(cpx-eye_.x, cpy-eye_.y, cpz-eye_.z);
    return Ray(eye_,dr);
     */
    return Ray(eye_,(-w_)+u_*(sx*hw)+v_*(sy*hh));
}
