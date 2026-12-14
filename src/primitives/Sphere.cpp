#include "Sphere.h"
#include "SceneFormat.h"
#include <cmath>
#include <sstream>
#include <iomanip>

Sphere::Sphere(const Vector3&c,float r,const Material&m):
    center_(c),radius_(r){
    setMaterial(m);
}

std::shared_ptr<Object> Sphere::clone()const{
    return std::make_shared<Sphere>(*this);
}

void Sphere::transformAttributes(const Matrix4& translation,const Matrix4& rotation,
                                 const Matrix4& scale){
    const float uniformScale=requireUniformPositiveScale(scale);
    center_= translation.multiplyPoint(center_);
    radius_*=uniformScale;
}

void Sphere::transformGeometryGlobal(const Matrix4& transformation){
    center_=transformation.multiplyPoint(center_);
}

std::string Sphere::debugDescription()const{
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(4)<<"Esfera | centro=("<<center_.x<<", "<<center_.y<<", "<<center_.z
       <<"), raio="<<radius_;
    return out.str();
}

void Sphere::writeSceneFormat(std::ostream& output)const{
    output<<"sphere\n";
    writeSceneVector(output,center_);
    output<<radius_<<'\n';
    writeSceneMaterial(output,material_);
}

bool Sphere::intersect(const Ray&ray,float tMin,float tMax,HitRecord&hit,
                       std::vector<std::string>* details)const{
 // STUDENT TODO 1: intersecao raio-esfera.
    Vector3 oc=ray.origin-center_;
    float   a=ray.direction.dot(ray.direction);
    float   hb=oc.dot(ray.direction);
    float   c=oc.dot(oc)-radius_*radius_;
    float   disc=hb*hb-a*c;
    if(details){
        std::ostringstream line;
        line<<"Centro C = ("<<center_.x<<", "<<center_.y<<", "<<center_.z<<"), raio = "<<radius_;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Offset O-C = ("<<oc.x<<", "<<oc.y<<", "<<oc.z<<")";
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Equacao: a = D dot D = "<<a<<", halfB = (O-C) dot D = "<<hb
            <<", c = |O-C|^2 - r^2 = "<<c;
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Delta = halfB^2 - a*c = "<<disc<<"; intervalo t = ["<<tMin<<", "<<tMax<<"]";
        details->push_back(line.str());
    }
    if(disc<0){
        if(details)details->push_back("Delta < 0: nao ha interseccao real.");
        return false;
    }
    float s=std::sqrt(disc);
    float roots[2]={(-hb-s)/a,(-hb+s)/a};
    if(details){
        std::ostringstream line;
        line<<"sqrt(Delta) = "<<s<<"; t1 = "<<roots[0]<<", t2 = "<<roots[1];
        details->push_back(line.str());
    }
    float t=roots[0];
    if(t<tMin||t>tMax){
        if(details){
            std::ostringstream line;
            line<<"t1 fora do intervalo; testando t2 = "<<roots[1];
            details->push_back(line.str());
        }
        t=roots[1];
        if(t<tMin||t>tMax){
            if(details)details->push_back("Ambas as raizes estao fora do intervalo.");
            return false;
        }
    }else if(details){
        details->push_back("t1 e a primeira raiz valida no intervalo.");
    }
    hit.t        = t;
    hit.point    = ray.at(t);
    hit.normal   = (hit.point-center_)/radius_;
    hit.material = &material_;
    hit.object   = this;
    if(details){
        std::ostringstream line;
        line<<"P = O + t*D = ("<<hit.point.x<<", "<<hit.point.y<<", "<<hit.point.z
            <<"), N = (P-C)/r = ("<<hit.normal.x<<", "<<hit.normal.y<<", "<<hit.normal.z<<")";
        details->push_back(line.str());
    }
    return true;
}
