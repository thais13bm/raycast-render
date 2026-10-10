#include "Cone.h"
#include "Plane.h"
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace{
constexpr float epsilon = 1e-8f;

Vector3 perpendicularProjection(const Vector3& vector,const Vector3& axis){
    return vector-axis*vector.dot(axis);
}

bool insideCap(const Vector3& point,const Vector3& center,const Vector3& axis,float radius){
    Vector3 radial = perpendicularProjection(point-center,axis);
    return radial.dot(radial)<=radius*radius+epsilon;
}
}

Cone::Cone(const Vector3& baseCenter,const Vector3& direction,float radius,float height,bool hasBase):
    Cone(baseCenter,direction,radius,height,Material(),hasBase){}

Cone::Cone(const Vector3& baseCenter,const Vector3& direction,float radius,float height,const Material& material,bool hasBase):
    baseCenter_(baseCenter),axis_(direction.normalized()),radius_(radius),height_(height),hasBase_(hasBase),material_(material){
    if(direction.length()<epsilon)throw std::invalid_argument("A direcao do cone nao pode ser nula");
    if(radius<=0||height<=0)throw std::invalid_argument("O raio e a altura do cone devem ser positivos");
}

std::string Cone::debugDescription()const{
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(4)<<"Cone | base=("<<baseCenter_.x<<", "<<baseCenter_.y<<", "<<baseCenter_.z
       <<"), eixo=("<<axis_.x<<", "<<axis_.y<<", "<<axis_.z<<"), raio="<<radius_<<", altura="<<height_;
    return out.str();
}

bool Cone::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit)const{
    float closest = tMax;
    Vector3 closestNormal;
    bool found = false;

    Vector3 offset = ray.origin-baseCenter_;
    float originAxial = offset.dot(axis_);
    float directionAxial = ray.direction.dot(axis_);
    Vector3 originPerpendicular = perpendicularProjection(offset,axis_);
    Vector3 directionPerpendicular = perpendicularProjection(ray.direction,axis_);

    float slope = radius_/height_;
    float slopeSquared = slope*slope;
    float a = directionPerpendicular.dot(directionPerpendicular)-slopeSquared*directionAxial*directionAxial;
    float halfB = originPerpendicular.dot(directionPerpendicular)+slopeSquared*(height_-originAxial)*directionAxial;
    float c = originPerpendicular.dot(originPerpendicular)-slopeSquared*(height_-originAxial)*(height_-originAxial);

    auto checkSide = [&](float t){
        if(t<tMin||t>closest)return;
        float axialDistance = originAxial+t*directionAxial;
        if(axialDistance<0||axialDistance>=height_)return;
        Vector3 point = ray.at(t);
        Vector3 radial = perpendicularProjection(point-baseCenter_,axis_);
        float remainingHeight = height_-axialDistance;
        Vector3 normal = radial+axis_*(slopeSquared*remainingHeight);
        if(normal.length()<epsilon)return;
        closest = t;
        closestNormal = normal.normalized();
        found = true;
    };

    if(std::fabs(a)>epsilon){
        float discriminant = halfB*halfB-a*c;
        if(discriminant>=0){
            float root = std::sqrt(discriminant);
            checkSide((-halfB-root)/a);
            checkSide((-halfB+root)/a);
        }
    }else if(std::fabs(halfB)>epsilon){
        checkSide(-c/(2*halfB));
    }

    if(hasBase_){
        Plane base(baseCenter_,-axis_,material_);
        HitRecord baseHit;
        if(base.intersect(ray,tMin,closest,baseHit)&&insideCap(baseHit.point,baseCenter_,axis_,radius_)){
            closest = baseHit.t;
            closestNormal = baseHit.normal;
            found = true;
        }
    }

    if(!found)return false;
    hit.t = closest;
    hit.point = ray.at(closest);
    hit.normal = closestNormal;
    hit.material = &material_;
    hit.object = this;
    return true;
}