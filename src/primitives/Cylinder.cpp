#include "Cylinder.h"
#include "Plane.h"
#include "SceneFormat.h"
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace{
constexpr float epsilon = 1e-8f;

Vector3 perpendicularProjection(const Vector3& vector,const Vector3& axis){
    return vector-axis*vector.dot(axis);
}

Vector3 faceForwardNormal(const Vector3& normal,const Ray& ray,
                          std::vector<std::string>* details,const char* surface){
    Vector3 oriented=normal.normalized();
    const float incidence=oriented.dot(ray.direction);
    const bool inverted=incidence>0.f;
    if(inverted)oriented=-oriented;
    if(details){
        std::ostringstream line;
        line<<surface<<": N dot D = "<<incidence
            <<(inverted?"; hit pelo interior, normal invertida para (":"; hit pelo exterior, normal mantida em (")
            <<oriented.x<<", "<<oriented.y<<", "<<oriented.z<<")";
        details->push_back(line.str());
    }
    return oriented;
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
    baseCenter_(baseCenter),axis_(direction.normalized()),radius_(radius),
    height_(height),hasCaps_(hasCaps){
    if(direction.length()<epsilon)throw std::invalid_argument("A direcao do cilindro nao pode ser nula");
    if(radius<=0||height<=0)throw std::invalid_argument("O raio e a altura do cilindro devem ser positivos");
    setMaterial(material);
}

std::shared_ptr<Object> Cylinder::clone()const{
    return std::make_shared<Cylinder>(*this);
}

void Cylinder::transformAttributes(const Matrix4& translation,const Matrix4& rotation,
                                   const Matrix4& scale){
    const float radialScale=requireUniformPositiveRadialScale(scale);
    baseCenter_= translation.multiplyPoint(baseCenter_);
    axis_=rotation.transformDirection(axis_).normalized();
    radius_*=radialScale;
    height_*=scale(1,1);
}

void Cylinder::transformGeometryGlobal(const Matrix4& transformation){
    baseCenter_=transformation.multiplyPoint(baseCenter_);
    axis_=transformation.transformDirection(axis_).normalized();
}

std::string Cylinder::debugDescription()const{
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(4)<<"Cilindro | base=("<<baseCenter_.x<<", "<<baseCenter_.y<<", "<<baseCenter_.z
       <<"), eixo=("<<axis_.x<<", "<<axis_.y<<", "<<axis_.z<<"), raio="<<radius_<<", altura="<<height_;
    return out.str();
}

void Cylinder::writeSceneFormat(std::ostream& output)const{
    output<<"cylinder\n";
    writeSceneVector(output,baseCenter_);
    writeSceneVector(output,axis_);
    output<<radius_<<' '<<height_<<'\n';
    writeSceneMaterial(output,material_);
    output<<(hasCaps_?1:0)<<"\n\n";
}

bool Cylinder::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit,
                         std::vector<std::string>* details)const{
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

    if(details){
        std::ostringstream line;
        line<<"Base B = ("<<baseCenter_.x<<", "<<baseCenter_.y<<", "<<baseCenter_.z
            <<"), eixo A = ("<<axis_.x<<", "<<axis_.y<<", "<<axis_.z
            <<"), raio = "<<radius_<<", altura = "<<height_
            <<", tampas = "<<(hasCaps_?"sim":"nao");
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"O-B = ("<<offset.x<<", "<<offset.y<<", "<<offset.z<<")";
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Projecao perpendicular O_p = O-B - A*((O-B) dot A) = ("
            <<originPerpendicular.x<<", "<<originPerpendicular.y<<", "<<originPerpendicular.z
            <<"), D_p = D - A*(D dot A) = ("<<directionPerpendicular.x<<", "
            <<directionPerpendicular.y<<", "<<directionPerpendicular.z<<")";
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Equacao lateral: a = D_p dot D_p = "<<a<<", halfB = O_p dot D_p = "
            <<halfB<<", c = O_p dot O_p - r^2 = "<<c<<", Delta = halfB^2-a*c = "
            <<discriminant<<"; intervalo t = ["<<tMin<<", "<<tMax<<"]";
        details->push_back(line.str());
    }

    if(std::fabs(a)>epsilon&&discriminant>=0){
        float root = std::sqrt(discriminant);
        float roots[2] = {(-halfB-root)/a,(-halfB+root)/a};
        if(details){
            std::ostringstream line;
            line<<"sqrt(Delta) = "<<root<<"; raizes laterais t1 = "<<roots[0]<<", t2 = "<<roots[1];
            details->push_back(line.str());
        }
        for(int index=0;index<2;++index){
            float t=roots[index];
            if(t<tMin||t>closest){
                if(details){
                    std::ostringstream line;
                    line<<"t"<<index+1<<" = "<<t<<" fora do intervalo atual ["<<tMin<<", "<<closest<<"].";
                    details->push_back(line.str());
                }
                continue;
            }
            float axialDistance = offset.dot(axis_)+t*ray.direction.dot(axis_);
            if(details){
                std::ostringstream line;
                line<<"t"<<index+1<<": distancia axial = (O-B) dot A + t*(D dot A) = "
                    <<axialDistance<<"; intervalo [0, "<<height_<<"]";
                details->push_back(line.str());
            }
            if(axialDistance<0||axialDistance>height_){
                if(details)details->push_back("Interseccao lateral fora da altura do cilindro.");
                continue;
            }
            Vector3 point = ray.at(t);
            Vector3 radial = perpendicularProjection(point-baseCenter_,axis_);
            closest = t;
            closestNormal=faceForwardNormal(radial,ray,details,"Normal lateral");
            found = true;
            if(details){
                std::ostringstream line;
                line<<"P = O+tD = ("<<point.x<<", "<<point.y<<", "<<point.z
                    <<"), radial = ("<<radial.x<<", "<<radial.y<<", "<<radial.z
                    <<"), normal lateral orientada = ("<<closestNormal.x<<", "
                    <<closestNormal.y<<", "<<closestNormal.z<<"); melhor t = "<<closest;
                details->push_back(line.str());
            }
        }
    }else if(details){
        details->push_back(std::fabs(a)<=epsilon
            ? "Direcao paralela ao eixo (a proximo de zero): sem teste das laterais."
            : "Delta < 0: sem interseccao real com a superficie lateral.");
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
            std::vector<std::string> capDetails;
            if(details){
                details->push_back(i==0?"Teste da tampa inferior:":"Teste da tampa superior:");
            }
            if(!caps[i].intersect(ray,tMin,closest,capHit,details?&capDetails:nullptr)){
                if(details)details->insert(details->end(),capDetails.begin(),capDetails.end());
                continue;
            }
            if(details)details->insert(details->end(),capDetails.begin(),capDetails.end());
            const Vector3 capOffset=capHit.point-capCenters[i];
            const bool inside=insideCap(capHit.point,capCenters[i],axis_,radius_);
            if(details){
                std::ostringstream line;
                line<<"Deslocamento ao centro da tampa = ("<<capOffset.x<<", "<<capOffset.y<<", "
                    <<capOffset.z<<"); distancia^2 = "<<capOffset.dot(capOffset)
                    <<", raio^2 = "<<radius_*radius_<<"; dentro = "<<(inside?"sim":"nao");
                details->push_back(line.str());
            }
            if(!inside)continue;
            closest = capHit.t;
            closestNormal=faceForwardNormal(capHit.normal,ray,details,"Normal da tampa");
            found = true;
            if(details){
                std::ostringstream line;
                line<<"Tampa aceita; melhor t = "<<closest<<", normal = ("
                    <<closestNormal.x<<", "<<closestNormal.y<<", "<<closestNormal.z<<")";
                details->push_back(line.str());
            }
        }
    }else if(details){
        details->push_back("Tampas desativadas: nao foram testadas.");
    }

    if(!found){
        if(details)details->push_back("Nenhuma interseccao valida com o cilindro.");
        return false;
    }
    hit.t = closest;
    hit.point = ray.at(closest);
    hit.normal = closestNormal;
    hit.material = &material_;
    hit.object = this;
    if(details){
        std::ostringstream line;
        line<<"Hit final: t = "<<hit.t<<", P = ("<<hit.point.x<<", "<<hit.point.y<<", "
            <<hit.point.z<<"), N = ("<<hit.normal.x<<", "<<hit.normal.y<<", "<<hit.normal.z<<")";
        details->push_back(line.str());
    }
    return true;
}