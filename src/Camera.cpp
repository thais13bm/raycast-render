#include "Camera.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace{
constexpr float sensorHeightMm=24.f;
constexpr float pi=3.14159265358979323846f;

float focalLengthFromVerticalFov(float verticalFovDegrees){
    if(!std::isfinite(verticalFovDegrees)||
       verticalFovDegrees<=0.f||verticalFovDegrees>=180.f){
        throw std::invalid_argument("Camera vertical FOV must be between 0 and 180 degrees.");
    }
    const float focalLength=
        sensorHeightMm/(2.f*std::tan(verticalFovDegrees*pi/360.f));
    if(!std::isfinite(focalLength)||focalLength<=0.f){
        throw std::invalid_argument("Camera FOV does not produce a valid focal length.");
    }
    return focalLength;
}
}

Camera::Camera():eye_(0,0,0),lookAt_(0,0,-5),up_(0,1,0),
    focalLength_(focalLengthFromVerticalFov(45.f)),
    windowCenter_(0,0,0),windowWidth_(1.f),windowHeight_(1.f),
    projection_(Projection::Perspective),projectionAlpha_(45.f),
    projectionTheta_(45.f){updateBasis();}

Camera::Camera(const Vector3&e,const Vector3&l,const Vector3&u,
               float legacyVerticalFovDegrees):
    eye_(e),lookAt_(l),up_(u),
    focalLength_(legacyVerticalFovDegrees),
    windowCenter_(0,0,0),windowWidth_(1.f),windowHeight_(1.f),
    projection_(Projection::Perspective),projectionAlpha_(45.f),
    projectionTheta_(45.f){
    updateBasis();
}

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

float Camera::getfocalLength()const{
    return focalLength_;
}

Vector3 Camera::getWindowCenter()const{
    return windowCenter_;
}

float Camera::getWindowWidth()const{
    return windowWidth_;
}

float Camera::getWindowHeight()const{
    return windowHeight_;
}

Camera::Projection Camera::getProjection()const{
    return projection_;
}

float Camera::getProjectionAlpha()const{
    return projectionAlpha_;
}

float Camera::getProjectionTheta()const{
    return projectionTheta_;
}

bool Camera::setWindow(const Vector3& center,float width,float height){
    if(!std::isfinite(center.x)||!std::isfinite(center.y)||
       !std::isfinite(width)||width<=0.f||
       !std::isfinite(height)||height<=0.f){
        return false;
    }
    windowCenter_=center;
    windowWidth_=width;
    windowHeight_=height;
    return true;
}

bool Camera::setProjection(Projection projection,float alpha,float theta){
    if(projection!=Projection::Perspective&&projection!=Projection::Parallel){
        return false;
    }
    if(projection==Projection::Parallel&&
       (!std::isfinite(alpha)||!std::isfinite(theta)||
        theta<=0.f||theta>90.f)){
        return false;
    }

    projection_=projection;
    if(projection==Projection::Parallel){
        projectionAlpha_=alpha;
        projectionTheta_=theta;
    }
    return true;
}

bool Camera::setPose(const Vector3& eye,const Vector3& lookAt,const Vector3& upPoint,
                     float focalLength){
    if(!std::isfinite(focalLength)||focalLength<=0.f){
        return false;
    }
    const float halfHeight=sensorHeightMm/(2.f*focalLength);
    if(!std::isfinite(halfHeight)||halfHeight<=0.f){
        return false;
    }

    const Vector3 up=upPoint.normalized();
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
    focalLength_=focalLength;
    updateBasis();
    return true;
}

// tentativa para projetar o eixo de rotação arbitrário na tela, para que o usuário possa ver o eixo de rotação
// necessario corrigir, pois esta usando sensorheight e nao a altura da janela de visualizacao
bool Camera::projectPoint(const Vector3& point,int width,int height,
                          float& pixelX,float& pixelY)const{
    if(width<=0||height<=0)return false;

    const Vector3 relative=point-eye_;
    const float depth=relative.dot(-w_);
    if(depth<=1e-8f)return false;

    if(projection_==Projection::Parallel){
        const float thetaRadians=projectionTheta_*pi/180.f;
        const float lateralDistance=
            depth*std::cos(thetaRadians)/std::sin(thetaRadians);
        const float alphaRadians=projectionAlpha_*pi/180.f;
        const float sx=relative.dot(u_)-
            lateralDistance*std::cos(alphaRadians);
        const float sy=relative.dot(v_)-
            lateralDistance*std::sin(alphaRadians);
        const float xmin=windowCenter_.x-windowWidth_/2.f;
        const float ymax=windowCenter_.y+windowHeight_/2.f;
        pixelX=(sx-xmin)*width/windowWidth_;
        pixelY=(ymax-sy)*height/windowHeight_;
        return std::isfinite(pixelX)&&std::isfinite(pixelY);
    }

    const float halfHeight=sensorHeightMm/(2.f*focalLength_);
    const float halfWidth=static_cast<float>(width)/height*halfHeight;
    const float normalizedX=relative.dot(u_)/(depth*halfWidth);
    const float normalizedY=relative.dot(v_)/(depth*halfHeight);
    pixelX=(normalizedX+1.f)*.5f*width;
    pixelY=(1.f-normalizedY)*.5f*height;
    return std::isfinite(pixelX)&&std::isfinite(pixelY);
}

void Camera::orbit(float yawDelta,float pitchDelta){
    constexpr float PI=3.14159265358979323846f;
    
    // orbitar em torno do look at; look at permanece fixo, eye se move em torno do look at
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

// projecao perspectiva
Ray Camera::generateRay(int px,int py,int width,int height)const
{
    if(projection_==Projection::Parallel){
        return generateRay(px,py,width,height,
                           projectionAlpha_,projectionTheta_);
    }

    float xmin = windowCenter_.x - windowWidth_ / 2.f;
    float ymin = windowCenter_.y - windowHeight_ / 2.f;

    float sx = xmin + (px + 0.5f) * windowWidth_ / width;
    float sy = ymin + windowHeight_ -
               (py + 0.5f) * windowHeight_ / height;

    Vector3 direction =
        -w_ * focalLength_ +
         u_ * sx +
         v_ * sy;

    return Ray(eye_, direction);
}

// Alfa e theta sao expressos em graus; theta e medido a partir do plano da janela.
Ray Camera::generateRay(int px,int py,int width,int height,
                        float alpha,float theta)const{
    if(width<=0||height<=0){
        throw std::invalid_argument("Image dimensions must be positive.");
    }
    if(!std::isfinite(alpha)||!std::isfinite(theta)||
       theta<=0.f||theta>90.f){
        throw std::invalid_argument(
            "Oblique projection angles must be finite and theta must be in (0, 90].");
    }

    const float xmin=windowCenter_.x-windowWidth_/2.f;
    const float ymin=windowCenter_.y-windowHeight_/2.f;
    const float sx=xmin+(px+0.5f)*windowWidth_/width;
    const float sy=ymin+windowHeight_-(py+0.5f)*windowHeight_/height;

    const float alphaRadians=alpha*pi/180.f;
    const float thetaRadians=theta*pi/180.f;
    const float lateralScale=std::cos(thetaRadians);
    
    const Vector3 origin=eye_-w_*focalLength_+u_*sx+v_*sy;


    const Vector3 direction=
        u_*(lateralScale*std::cos(alphaRadians))+
        v_*(lateralScale*std::sin(alphaRadians))-
        w_*std::sin(thetaRadians);

    return Ray(origin,direction);
}
