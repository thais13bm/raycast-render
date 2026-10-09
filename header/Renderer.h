#pragma once
#include "Scene.h"
#include "Framebuffer.h"
#include <string>
#include <vector>

class Renderer{
    float eps_=1e-4f;
    bool  closestHit(const Scene&,const Ray&,HitRecord&)const;
    bool  isInShadow(const Scene&,const Vector3&,const Vector3&,const PointLight&,const Object*)const;
    Color shade(const Scene&,const Ray&,const HitRecord&)const;
public:
    struct IntersectionStep{
        std::size_t objectIndex=0;
        std::string objectDescription;
        float tMin=0.f;
        float tMax=0.f;
        float closestAfter=0.f;
        bool intersects=false;
        bool becomesClosest=false;
        HitRecord hit;
    };

    struct IntersectionTrace{
        Ray ray;
        bool found=false;
        HitRecord closestHit;
        std::vector<IntersectionStep> steps;
    };

    void render(const Scene&,Framebuffer&)const;
    IntersectionTrace traceClosestHit(const Scene&,const Ray&)const;
};
