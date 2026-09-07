#include "Plane.h"
#include <cmath>
#include <stdexcept>

static Vector3 normalFromPoints(const Vector3& first,const Vector3& second,const Vector3& third){
    Vector3 normal = (second-first).cross(third-first);
    if(normal.length()<1e-8f)throw std::invalid_argument("Os tres pontos do plano devem ser nao colineares");
    return normal;
}

Plane::Plane(const Vector3& point,const Vector3& normal,const Material& material):
    point_(point),normal_(normal.normalized()),material_(material){}

Plane::Plane(const Vector3& first,const Vector3& second,const Vector3& third):
    Plane(first,normalFromPoints(first,second,third),Material()){}

bool Plane::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit)const{
    constexpr float epsilon = 1e-8f;
    float denominator = ray.direction.dot(normal_);
    if(std::fabs(denominator)<epsilon)return false;

    float t = (point_-ray.origin).dot(normal_)/denominator;
    if(t<tMin||t>tMax)return false;

    hit.t        = t;
    hit.point    = ray.at(t);
    hit.normal   = normal_;
    hit.material = &material_;
    hit.object   = this;
    return true;
}
