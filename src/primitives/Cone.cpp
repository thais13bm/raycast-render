#include "Cone.h"
#include "Plane.h"
#include "SceneFormat.h"
#include <algorithm>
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

bool insideCap(const Vector3& point,const Vector3& center,const Vector3& axis,float radius){
    Vector3 radial = perpendicularProjection(point-center,axis);
    return radial.dot(radial)<=radius*radius+epsilon;
}
}

Cone::Cone(const Vector3& baseCenter,const Vector3& direction,float radius,float height,bool hasBase):
    Cone(baseCenter,direction,radius,height,Material(),hasBase){}

Cone::Cone(const Vector3& baseCenter,const Vector3& direction,float radius,float height,const Material& material,bool hasBase):
    baseCenter_(baseCenter),axis_(direction.normalized()),radius_(radius),
    height_(height),hasBase_(hasBase){
    if(direction.length()<epsilon)throw std::invalid_argument("A direcao do cone nao pode ser nula");
    if(radius<=0||height<=0)throw std::invalid_argument("O raio e a altura do cone devem ser positivos");
    setMaterial(material);
}

std::shared_ptr<Object> Cone::clone()const{
    return std::make_shared<Cone>(*this);
}

void Cone::transformAttributes(const Matrix4& translation,const Matrix4& rotation,
                               const Matrix4& scale){
    const float radialScale=requireUniformPositiveRadialScale(scale);
    baseCenter_= translation.multiplyPoint(baseCenter_);
    axis_=rotation.transformDirection(axis_).normalized();
    radius_*=radialScale;
    height_*=scale(1,1);
}

void Cone::transformGeometryGlobal(const Matrix4& transformation){
    baseCenter_=transformation.multiplyPoint(baseCenter_);
    axis_=transformation.transformDirection(axis_).normalized();
}

std::string Cone::debugDescription()const{
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(4)<<"Cone | base=("<<baseCenter_.x<<", "<<baseCenter_.y<<", "<<baseCenter_.z
       <<"), eixo=("<<axis_.x<<", "<<axis_.y<<", "<<axis_.z<<"), raio="<<radius_<<", altura="<<height_;
    return out.str();
}

void Cone::writeSceneFormat(std::ostream& output)const{
    output<<"cone\n";
    writeSceneVector(output,baseCenter_);
    writeSceneVector(output,axis_);
    output<<radius_<<' '<<height_<<'\n';
    writeSceneMaterial(output,material_);
    output<<(hasBase_?1:0)<<"\n\n";
}

bool Cone::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit,
                     std::vector<std::string>* details)const{
    float closest = tMax;
    Vector3 closestNormal;
    bool found = false;

    Vector3 offset = ray.origin-baseCenter_;
    float originAxial = offset.dot(axis_);
    float directionAxial = ray.direction.dot(axis_);
    Vector3 apex = baseCenter_+axis_*height_;
    Vector3 apexToOrigin = apex-ray.origin;
    float cosTheta = height_/std::sqrt(height_*height_+radius_*radius_);
    float cosThetaSquared = cosTheta*cosTheta;
    float sinThetaSquared = 1.f-cosThetaSquared;
    float directionSquared = ray.direction.dot(ray.direction);
    float directionDotV = ray.direction.dot(apexToOrigin);
    float vDotAxis = apexToOrigin.dot(axis_);
    float vSquared = apexToOrigin.dot(apexToOrigin);
    float a = directionAxial*directionAxial-directionSquared*cosThetaSquared;
    float b = directionDotV*cosThetaSquared-vDotAxis*directionAxial;
    float c = vDotAxis*vDotAxis-vSquared*cosThetaSquared;

    if(details){
        std::ostringstream line;
        line<<"Base B = ("<<baseCenter_.x<<", "<<baseCenter_.y<<", "<<baseCenter_.z
            <<"), eixo A = ("<<axis_.x<<", "<<axis_.y<<", "<<axis_.z
            <<"), raio = "<<radius_<<", altura = "<<height_
            <<", base fechada = "<<(hasBase_?"sim":"nao");
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"O-B = ("<<offset.x<<", "<<offset.y<<", "<<offset.z
            <<"), altura axial da origem = "<<originAxial<<", D dot A = "<<directionAxial;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"V = apex - O = ("<<apexToOrigin.x<<", "<<apexToOrigin.y<<", "
            <<apexToOrigin.z<<"), cos(theta) = h/sqrt(h^2+r^2) = "<<cosTheta
            <<", cos^2(theta) = "<<cosThetaSquared;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Produtos escalares: D dot D = "<<directionSquared<<", D dot A = "<<directionAxial
            <<", D dot V = "<<directionDotV<<", V dot A = "<<vDotAxis
            <<", V dot V = "<<vSquared;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Coeficiente a = (D dot A)^2 - (D dot D)*cos^2(theta) = "
            <<directionAxial<<"^2 - "<<directionSquared<<"*"<<cosThetaSquared
            <<" = "<<directionAxial*directionAxial<<" - "<<directionSquared*cosThetaSquared
            <<" = "<<a;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Coeficiente b = (V dot D)*cos^2(theta) - (V dot A)*(D dot A) = "
            <<directionDotV<<"*"<<cosThetaSquared<<" - "<<vDotAxis<<"*"<<directionAxial
            <<" = "<<directionDotV*cosThetaSquared<<" - "<<vDotAxis*directionAxial
            <<" = "<<b;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Coeficiente c = (V dot A)^2 - (V dot V)*cos^2(theta) = "
            <<vDotAxis<<"^2 - "<<vSquared<<"*"<<cosThetaSquared
            <<" = "<<vDotAxis*vDotAxis<<" - "<<vSquared*cosThetaSquared<<" = "<<c;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Equacao lateral a*t^2 + 2*b*t + c = 0: a = "<<a<<", b = "<<b<<", c = "<<c
            <<"; intervalo t = ["<<tMin<<", "<<tMax<<"]";
        details->push_back(line.str());
    }

    auto checkSide = [&](float t,const char* rootLabel){
        if(t<tMin||t>closest){
            if(details){
                std::ostringstream line;
                line<<rootLabel<<" = "<<t<<" fora do intervalo atual ["<<tMin<<", "<<closest<<"].";
                details->push_back(line.str());
            }
            return;
        }
        float axialDistance = originAxial+t*directionAxial;
        if(details){
            std::ostringstream line;
            line<<rootLabel<<": altura axial = origemAxial + t*(D dot A) = "<<axialDistance
                <<"; intervalo da lateral [0, "<<height_<<")";
            details->push_back(line.str());
        }
        if(axialDistance<0||axialDistance>=height_){
            if(details)details->push_back("Candidato fora da extensao lateral do cone.");
            return;
        }
        Vector3 point = ray.at(t);
        Vector3 radial = perpendicularProjection(point-baseCenter_,axis_);
        float remainingHeight = height_-axialDistance;
        Vector3 normal = radial+axis_*(sinThetaSquared/cosThetaSquared*remainingHeight);
        if(details){
            std::ostringstream line;
            line<<"P = O+tD = ("<<point.x<<", "<<point.y<<", "<<point.z
                <<"), radial = ("<<radial.x<<", "<<radial.y<<", "<<radial.z
                <<"), altura restante = "<<remainingHeight<<", vetor normal = ("
                <<normal.x<<", "<<normal.y<<", "<<normal.z<<"), comprimento = "<<normal.length();
            details->push_back(line.str());
        }
        if(normal.length()<epsilon){
            if(details)details->push_back("Normal degenerada; candidato ignorado.");
            return;
        }
        closest = t;
        closestNormal=faceForwardNormal(normal,ray,details,"Normal lateral");
        found = true;
        if(details){
            std::ostringstream line;
            line<<"Candidato lateral aceito; normal orientada = ("<<closestNormal.x<<", "
                <<closestNormal.y<<", "<<closestNormal.z<<"), melhor t = "<<closest;
            details->push_back(line.str());
        }
    };

    if(std::fabs(a)>epsilon){
        float discriminant = b*b-a*c;
        if(details){
            std::ostringstream line;
            line<<"Delta = b^2-a*c = "<<discriminant;
            details->push_back(line.str());
        }
        if(discriminant>=0){
            float root = std::sqrt(discriminant);
            float roots[2]={(-b-root)/a,(-b+root)/a};
            std::sort(roots,roots+2);
            if(details){
                std::ostringstream line;
                line<<"sqrt(Delta) = "<<root<<"; raizes laterais ordenadas t_near = "<<roots[0]
                    <<", t_far = "<<roots[1];
                details->push_back(line.str());
            }
            checkSide(roots[0],"t_near");
            checkSide(roots[1],"t_far");
        }else if(details){
            details->push_back("Delta < 0: sem interseccao real com a lateral.");
        }
    }else if(std::fabs(b)>epsilon){
        const float t=-c/(2*b);
        if(details){
            std::ostringstream line;
            line<<"a proximo de zero; equacao linear: t = -c/(2*b) = "<<t;
            details->push_back(line.str());
        }
        checkSide(t,"t linear");
    }else if(details){
        details->push_back("a e b proximos de zero; sem candidato lateral.");
    }

    if(hasBase_){
        Plane base(baseCenter_,-axis_,material_);
        HitRecord baseHit;
        std::vector<std::string> baseDetails;
        const bool planeHit=base.intersect(ray,tMin,closest,baseHit,
                                           details?&baseDetails:nullptr);
        if(details){
            details->push_back("Teste do disco da base:");
            details->insert(details->end(),baseDetails.begin(),baseDetails.end());
        }
        const bool inside=planeHit&&insideCap(baseHit.point,baseCenter_,axis_,radius_);
        if(details&&planeHit){
            const Vector3 capOffset=baseHit.point-baseCenter_;
            std::ostringstream line;
            line<<"Deslocamento ao centro = ("<<capOffset.x<<", "<<capOffset.y<<", "
                <<capOffset.z<<"), distancia^2 = "<<capOffset.dot(capOffset)
                <<", raio^2 = "<<radius_*radius_<<"; dentro = "<<(inside?"sim":"nao");
            details->push_back(line.str());
        }
        if(inside){
            closest = baseHit.t;
            closestNormal=faceForwardNormal(baseHit.normal,ray,details,"Normal da base");
            found = true;
            if(details){
                std::ostringstream line;
                line<<"Disco da base aceito; melhor t = "<<closest;
                details->push_back(line.str());
            }
        }
    }else if(details){
        details->push_back("Base aberta: o disco nao foi testado.");
    }

    if(!found){
        if(details)details->push_back("Nenhuma interseccao valida com o cone.");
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