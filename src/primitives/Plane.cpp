#include "Plane.h"
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

static Vector3 normalFromPoints(const Vector3& first,const Vector3& second,const Vector3& third){
    Vector3 normal = (second-first).cross(third-first);
    if(normal.length()<1e-8f)throw std::invalid_argument("Os tres pontos do plano devem ser nao colineares");
    return normal;
}

Plane::Plane(const Vector3& point,const Vector3& normal,const Material& material):
    point_(point),normal_(normal.normalized()),material_(material){}

Plane::Plane(const Vector3& point,const Vector3& normal,const Material& material,
             const TextureMatrix& texture):
    point_(point),normal_(normal.normalized()),material_(material),texture_(texture){
    const Vector3 reference=std::fabs(normal_.y)<0.999f?Vector3(0,1,0):Vector3(1,0,0);
    textureU_=reference.cross(normal_).normalized();
    textureV_=normal_.cross(textureU_).normalized();
}

Plane::Plane(const Vector3& first,const Vector3& second,const Vector3& third):
    Plane(first,normalFromPoints(first,second,third),Material()){}

std::string Plane::debugDescription()const{
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(4)<<"Plano | ponto=("<<point_.x<<", "<<point_.y<<", "<<point_.z
       <<"), normal=("<<normal_.x<<", "<<normal_.y<<", "<<normal_.z<<")";
    return out.str();
}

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
    if(!texture_.empty()){
        const float aspect=static_cast<float>(texture_[0].size())/
                            static_cast<float>(texture_.size());
        const Vector3 relative=hit.point-point_;
        hit.u=relative.dot(textureU_);
        hit.v=relative.dot(textureV_)*aspect;
        hit.texture=&texture_;
    }
    hit.object   = this;
    return true;
}
