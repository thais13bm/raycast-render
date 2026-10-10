#include "Cylinder.h"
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

/*
Verifica se o ponto está dentro do círculo definido pelo centro e raio, projetado no plano perpendicular ao eixo do cilindro.
@param point O ponto a ser verificado.
@param center O centro do círculo (base ou topo do cilindro).
@param axis O eixo do cilindro (normal ao plano do círculo).
@param radius O raio do círculo.
@return true se o ponto estiver dentro do círculo, false caso contrário.
*/
bool insideCap(const Vector3& point,const Vector3& center,const Vector3& axis,float radius){
    Vector3 radial = point-center;
    return radial.dot(radial)<=radius*radius+epsilon;
}
}

Cylinder::Cylinder(const Vector3& baseCenter,const Vector3& direction,float radius,float height,bool hasCaps):
    Cylinder(baseCenter,direction,radius,height,Material(),hasCaps){}

Cylinder::Cylinder(const Vector3& baseCenter,const Vector3& direction,float radius,float height,const Material& material,bool hasCaps):
    baseCenter_(baseCenter),axis_(direction.normalized()),radius_(radius),height_(height),hasCaps_(hasCaps),material_(material){
    if(direction.length()<epsilon)throw std::invalid_argument("A direcao do cilindro nao pode ser nula");
    if(radius<=0||height<=0)throw std::invalid_argument("O raio e a altura do cilindro devem ser positivos");
}

std::string Cylinder::debugDescription()const{
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(4)<<"Cilindro | base=("<<baseCenter_.x<<", "<<baseCenter_.y<<", "<<baseCenter_.z
       <<"), eixo=("<<axis_.x<<", "<<axis_.y<<", "<<axis_.z<<"), raio="<<radius_<<", altura="<<height_;
    return out.str();
}

bool Cylinder::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit)const{
    float closest = tMax;
    Vector3 closestNormal;
    bool found = false;

    Vector3 offset = ray.origin-baseCenter_;
    Vector3 originPerpendicular = perpendicularProjection(offset,axis_);
    Vector3 directionPerpendicular = perpendicularProjection(ray.direction,axis_);

    float a = directionPerpendicular.dot(directionPerpendicular);
    float halfB = originPerpendicular.dot(directionPerpendicular);
    float c = originPerpendicular.dot(originPerpendicular)-radius_*radius_;
    float discriminant = halfB*halfB-a*c;

    if(std::fabs(a)>epsilon&&discriminant>=0){
        float root = std::sqrt(discriminant);
        float roots[2] = {(-halfB-root)/a,(-halfB+root)/a};
        for(float t:roots){
            if(t<tMin||t>closest)continue;
            float axialDistance = offset.dot(axis_)+t*ray.direction.dot(axis_);
            if(axialDistance<0||axialDistance>height_)continue;
            Vector3 point = ray.at(t);
            Vector3 radial = perpendicularProjection(point-baseCenter_,axis_);
            closest = t;
            closestNormal = radial.normalized();
            found = true;
        }
    }

    if(hasCaps_){
        Vector3 topCenter = baseCenter_+axis_*height_;
        Plane caps[2] = {
            Plane(baseCenter_,-axis_,material_),
            Plane(topCenter,axis_,material_)
        };
        Vector3 capCenters[2] = {baseCenter_,topCenter};
        for(int i=0;i<2;++i){
            HitRecord capHit;
            if(!caps[i].intersect(ray,tMin,closest,capHit))continue;
            if(!insideCap(capHit.point,capCenters[i],axis_,radius_))continue;
            closest = capHit.t;
            closestNormal = capHit.normal;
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