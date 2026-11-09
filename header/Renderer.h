#pragma once
#include "Scene.h"
#include "Framebuffer.h"
#include <string>
#include <vector>

class Renderer{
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
        std::vector<std::string> calculationDetails;
    };

    struct IntersectionTrace{
        Ray ray;
        bool found=false;
        HitRecord closestHit;
        std::vector<IntersectionStep> steps;
    };

    struct ShadowStep{
        std::size_t objectIndex=0;
        std::string objectDescription;
        float tMin=0.f;
        float tMax=0.f;
        bool intersects=false;
        bool ignoredSource=false;
        HitRecord hit;
        std::vector<std::string> calculationDetails;
    };

    struct LightTrace{
        Vector3 position;
        Color intensity;
        Vector3 toLight;
        float distance=0.f;
        Ray shadowRay;
        std::vector<ShadowStep> shadowSteps;
        bool inShadow=false;
        Vector3 direction;
        float normalDotLight=0.f;
        float diffuseFactor=0.f;
        Color diffuse;
        Vector3 reflection;
        float reflectionDotView=0.f;
        float specularFactor=0.f;
        Color specular;
        Color contribution;
    };

    struct PhongTrace{
        Color ka;
        Color kd;
        Color ks;
        Color ambientLight;
        Color albedo;
        bool hasTexture=false;
        float shininess=0.f;
        float epsilon=0.f;
        Vector3 normal;
        Vector3 view;
        Color ambient;
        std::vector<LightTrace> lights;
        Color accumulated;
        Color result;
    };

private:
    float eps_=1e-4f;
    bool  closestHit(const Scene&,const Ray&,HitRecord&)const;
    Color shade(const Scene&,const Ray&,const HitRecord&)const;
    Color evaluatePhong(const Scene&,const Ray&,const HitRecord&,PhongTrace*)const;

public:
    void render(const Scene&,Framebuffer&)const;
    void renderFixedCamera(const Scene&,Framebuffer&)const;
    IntersectionTrace traceClosestHit(const Scene&,const Ray&)const;
    PhongTrace tracePhong(const Scene&,const Ray&,const HitRecord&)const;
};
