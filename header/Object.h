#pragma once
#include "Ray.h"
#include "HitRecord.h"
#include <string>
#include <vector>

class Object{
public:
    virtual ~Object() = default;
    virtual bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const=0;
    virtual std::string debugDescription()const{return "Objeto";}
};
