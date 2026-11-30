#include "Plane.h"
#include "SceneFormat.h"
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
             const TextureMatrix& texture,const std::string& texturePath,
             float texturePatchSize):
    point_(point),normal_(normal.normalized()),material_(material),texture_(texture),
    texturePath_(texturePath),texturePatchSize_(texturePatchSize){
    if(!std::isfinite(texturePatchSize_)||texturePatchSize_<=0.f)
        throw std::invalid_argument("O tamanho do patch da textura deve ser positivo.");
    const Vector3 reference=std::fabs(normal_.y)<0.999f?Vector3(0,1,0):Vector3(1,0,0);
    textureU_=reference.cross(normal_).normalized();
    textureV_=normal_.cross(textureU_).normalized();
}

Plane::Plane(const Vector3& first,const Vector3& second,const Vector3& third):
    Plane(first,normalFromPoints(first,second,third),Material()){}

std::shared_ptr<Object> Plane::clone()const{
    return std::make_shared<Plane>(*this);
}

void Plane::transformAttributes(const Matrix4& translation,const Matrix4& rotation,
                                const Matrix4& scale){
    const float scaleX=scale(0,0),scaleY=scale(1,1),scaleZ=scale(2,2);
    if(scaleX==0.0f||scaleY==0.0f||scaleZ==0.0f){
        throw std::invalid_argument("A plane cannot be transformed with a zero scale.");
    }
    point_=Matrix4::transformPoint(point_,translation,rotation,scale);
    normal_=rotation.transformDirection(
        {normal_.x/scaleX,normal_.y/scaleY,normal_.z/scaleZ}).normalized();
    textureU_=rotation.transformDirection(
        {textureU_.x/scaleX,textureU_.y/scaleY,textureU_.z/scaleZ});
    textureV_=rotation.transformDirection(
        {textureV_.x/scaleX,textureV_.y/scaleY,textureV_.z/scaleZ});
}

void Plane::transformGeometryGlobal(const Matrix4& transformation){
    point_=transformation.multiplyPoint(point_);
    normal_=transformation.transformDirection(normal_).normalized();
    textureU_=transformation.transformDirection(textureU_);
    textureV_=transformation.transformDirection(textureV_);
}

std::string Plane::debugDescription()const{
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(4)<<"Plano | ponto=("<<point_.x<<", "<<point_.y<<", "<<point_.z
       <<"), normal=("<<normal_.x<<", "<<normal_.y<<", "<<normal_.z<<")";
    return out.str();
}

void Plane::writeSceneFormat(std::ostream& output)const{
    output<<"plane\n";
    writeSceneVector(output,point_);
    writeSceneVector(output,normal_);
    writeSceneMaterial(output,material_);
    if(!texturePath_.empty())
        output<<"texture "<<texturePath_<<' '<<texturePatchSize_<<'\n';
    output<<'\n';
}

bool Plane::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit,
                      std::vector<std::string>* details)const{
    constexpr float epsilon = 1e-8f;
    float denominator = ray.direction.dot(normal_);
    Vector3 displacement=point_-ray.origin;
    float numerator=displacement.dot(normal_);
    if(details){
        std::ostringstream line;
        line<<"Plano Q = ("<<point_.x<<", "<<point_.y<<", "<<point_.z<<"), N = ("
            <<normal_.x<<", "<<normal_.y<<", "<<normal_.z<<")";
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Q-O = ("<<displacement.x<<", "<<displacement.y<<", "<<displacement.z
            <<"); D dot N = "<<denominator<<", (Q-O) dot N = "<<numerator;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Criterio paralelo: |D dot N| < "<<epsilon
            <<"; intervalo t = ["<<tMin<<", "<<tMax<<"]";
        details->push_back(line.str());
    }
    if(std::fabs(denominator)<epsilon){
        if(details)details->push_back("Raio paralelo ao plano; sem interseccao.");
        return false;
    }

    float t = numerator/denominator;
    if(details){
        std::ostringstream line;
        line<<"t = ((Q-O) dot N)/(D dot N) = "<<t;
        details->push_back(line.str());
    }
    if(t<tMin||t>tMax){
        if(details)details->push_back("t fora do intervalo permitido.");
        return false;
    }

    hit.t        = t;
    hit.point    = ray.at(t);
    hit.normal   = normal_;
    hit.material = &material_;
    if(!texture_.empty() && hit.point.x >=-500){
        const float aspect=static_cast<float>(texture_[0].size())/
                            static_cast<float>(texture_.size());
        const Vector3 relative=hit.point-point_;
        hit.u=relative.dot(textureU_)/texturePatchSize_;
        hit.v=(relative.dot(textureV_)/texturePatchSize_)*aspect;
        hit.texture=&texture_;
    }
    hit.object   = this;
    if(details){
        std::ostringstream line;
        line<<"P = O + t*D = ("<<hit.point.x<<", "<<hit.point.y<<", "<<hit.point.z
            <<"), normal da interseccao = ("<<hit.normal.x<<", "<<hit.normal.y<<", "<<hit.normal.z<<")";
        details->push_back(line.str());
        if(!texture_.empty()){
            line.str("");line.clear();
            line<<"Textura: u = "<<hit.u<<", v = "<<hit.v;
            details->push_back(line.str());
        }
    }
    return true;
}
