#include "Renderer.h"
#include <limits>
#include <cmath>
#include <iostream>
#include <algorithm>

namespace{
constexpr float pi=3.14159265358979323846f;
}

static Color sampleTexture(const TextureMatrix& texture,float u,float v){
    const std::size_t height=texture.size();
    const std::size_t width=texture[0].size();

    // Funcoes auxiliares para lidar com coordenadas de textura fora do intervalo [0, 1]
    // wrap: mapeia coordenadas de textura para o intervalo [0, 1]
    const auto wrap=[](float coordinate){
        coordinate-=std::floor(coordinate);
        return coordinate<0.f?coordinate+1.f:coordinate;
    };
    // wrapIndex: mapeia indices de textura para o intervalo [0, size-1]
    const auto wrapIndex=[](long index,std::size_t size){
        const long signedSize=static_cast<long>(size);
        const long wrapped=index%signedSize;
        return static_cast<std::size_t>(wrapped<0?wrapped+signedSize:wrapped);
    };
    
    const float x=wrap(u)*static_cast<float>(width)-0.5f;
    const float y=(1.f-wrap(v))*static_cast<float>(height)-0.5f;
    const long x0=static_cast<long>(std::floor(x));
    const long y0=static_cast<long>(std::floor(y));
    const float tx=x-static_cast<float>(x0);
    const float ty=y-static_cast<float>(y0);

    // Interpolacao bilinear da textura
    const Color top=texture[wrapIndex(y0,height)][wrapIndex(x0,width)]*(1.f-tx)+
                    texture[wrapIndex(y0,height)][wrapIndex(x0+1,width)]*tx;
    const Color bottom=texture[wrapIndex(y0+1,height)][wrapIndex(x0,width)]*(1.f-tx)+
                       texture[wrapIndex(y0+1,height)][wrapIndex(x0+1,width)]*tx;
    return top*(1.f-ty)+bottom*ty;
}


bool Renderer::closestHit(const Scene&s,const Ray&r,HitRecord&hit)const{
    // STUDENT TODO 3: escolher a intersecao mais proxima.
    bool  found   = false;
    float closest = std::numeric_limits<float>::infinity();
    
    for(std::size_t index=0;index<s.objects.size();++index){
        const auto& o=s.objects[index];
        HitRecord h;
        if(o->intersect(r,eps_,closest,h)){
            found   = true;
            closest = h.t;
            h.objectIndex=index;
            hit     = h;
        }
    }
    return found;
}

Renderer::IntersectionTrace Renderer::traceClosestHit(const Scene&s,const Ray&r)const{
    IntersectionTrace trace;
    trace.ray=r;
    float closest=std::numeric_limits<float>::infinity();

    for(std::size_t index=0;index<s.objects.size();++index){
        const auto& object=s.objects[index];
        IntersectionStep step;
        step.objectIndex=index;
        step.objectDescription=object->debugDescription();
        step.tMin=eps_;
        step.tMax=closest;
        step.intersects=object->intersect(r,eps_,closest,step.hit,&step.calculationDetails);
        if(step.intersects){
            step.hit.objectIndex=index;
            closest=step.hit.t;
            trace.found=true;
            trace.closestHit=step.hit;
            step.becomesClosest=true;
        }
        step.closestAfter=closest;
        trace.steps.push_back(std::move(step));
    }
    return trace;
}

Color Renderer::shade(const Scene&s, const Ray& r, const HitRecord& h)const{
    return evaluatePhong(s,r,h,nullptr);
}

Color Renderer::evaluatePhong(const Scene&s,const Ray&r,const HitRecord&h,PhongTrace* trace)const{
    
    // checar se o objeto está selecionado; se sim, usar o material de seleção
    const bool selected=s.selectedObjectIndex&&
        *s.selectedObjectIndex<s.objects.size()&&
        h.object==s.objects[*s.selectedObjectIndex].get();
    const Material&m=selected?s.selectionMaterial:*h.material;
    
    // calcular a cor do ponto de interseccao usando o modelo de Phong
    // textura, se houver, substitui a cor difusa do material
    const Color albedo=!selected&&h.texture
        ?sampleTexture(*h.texture,h.u,h.v):m.kd;
    const Vector3 N=h.normal.normalized();
    const Vector3 V=(-r.direction).normalized();
    Color out=m.ka*s.ambientLight;

    if(trace){
        trace->ka=m.ka;
        trace->kd=m.kd;
        trace->ks=m.ks;
        trace->ambientLight=s.ambientLight;
        trace->albedo=albedo;
        trace->hasTexture=h.texture!=nullptr;
        trace->shininess=m.shininess;
        trace->epsilon=eps_;
        trace->normal=N;
        trace->view=V;
        trace->ambient=out;
    }

    for (const auto&l:s.lights){
        LightTrace lightTrace;
        lightTrace.type=l.type();
        lightTrace.position=l.position();
        lightTrace.lightDirection=l.direction();
        lightTrace.theta=l.theta();
        lightTrace.intensity=l.intensity();
        if(l.type()==LightType::Directional){
            lightTrace.toLight=-*l.direction();
            lightTrace.distance=std::numeric_limits<float>::infinity();
        }else{
            lightTrace.toLight=*l.position()-h.point;
            lightTrace.distance=lightTrace.toLight.length();
            if(lightTrace.distance<=eps_){
                lightTrace.active=false;
                lightTrace.attenuation=0.f;
            }
        }
        lightTrace.direction=lightTrace.toLight.normalized();
        if(l.type()==LightType::Spot){
            const float spotCosine=(-lightTrace.direction).dot(*l.direction());
            const float cutoffCosine=std::cos(*l.theta()*pi/180.f);
            lightTrace.inSpotlight=spotCosine>=cutoffCosine;
            lightTrace.attenuation=lightTrace.inSpotlight
                ?std::max(0.f,spotCosine):0.f;
        }
        lightTrace.shadowRay=Ray(h.point+N*eps_,lightTrace.direction);

        // teste de sombra: verificar se o raio da luz atinge algum objeto antes do ponto de interseção
        for(std::size_t index=0;lightTrace.active&&lightTrace.inSpotlight&&index<s.objects.size();++index){
            const auto& object=s.objects[index];
            ShadowStep step;
            step.objectIndex=index;
            if(trace)step.objectDescription=object->debugDescription();
            step.tMin=eps_;
            step.tMax=l.type()==LightType::Directional
                ?std::numeric_limits<float>::infinity():lightTrace.distance-eps_;
            step.intersects=object->intersect(lightTrace.shadowRay,step.tMin,step.tMax,step.hit,
                                              trace?&step.calculationDetails:nullptr);
            if(step.intersects){
                step.hit.objectIndex=index;
                step.ignoredSource=step.hit.object==h.object;
                if(!step.ignoredSource)lightTrace.inShadow=true;
            }
            if(trace)lightTrace.shadowSteps.push_back(std::move(step));
            if(lightTrace.inShadow)break;
        }

        // passou no teste de sombra, calcular contribuição difusa e especular
        if(!lightTrace.inShadow&&lightTrace.active&&lightTrace.inSpotlight){
            lightTrace.normalDotLight=N.dot(lightTrace.direction);
            lightTrace.diffuseFactor=std::max(0.f,lightTrace.normalDotLight);
            lightTrace.diffuse=(albedo*l.intensity())*
                (lightTrace.diffuseFactor*lightTrace.attenuation);
            lightTrace.reflection=(2.f*N.dot(lightTrace.direction)*N-lightTrace.direction).normalized();
            lightTrace.reflectionDotView=std::max(0.f,lightTrace.reflection.dot(V));
            lightTrace.specularFactor=std::pow(lightTrace.reflectionDotView,m.shininess);
            lightTrace.specular=(m.ks*l.intensity())*
                (lightTrace.specularFactor*lightTrace.attenuation);
            lightTrace.contribution=lightTrace.diffuse+lightTrace.specular;
            out+=lightTrace.contribution;
        }
        if(trace)trace->lights.push_back(std::move(lightTrace));
    }

    if(trace){
        trace->accumulated=out;
        trace->result=out.clamped();
    }
    return out.clamped();
}

Renderer::PhongTrace Renderer::tracePhong(const Scene&s,const Ray&r,const HitRecord&h)const{
    PhongTrace trace;
    evaluatePhong(s,r,h,&trace);
    return trace;
}


void Renderer::render(const Scene&s,Framebuffer&fb)const{

    for (int y=0; y<fb.height();++y)
    {
    
        for(int x=0;x<fb.width();++x){
            // coordenadas de camera
            Ray       r = s.camera.generateRay(x,y,fb.width(),fb.height());
            
            HitRecord h;
            fb.setPixel(x,y,closestHit(s,r,h)?shade(s,r,h):s.background);
        }
    }
}

void Renderer::renderFixedCamera(const Scene&s,Framebuffer&fb)const{
 // STUDENT TODO 6: loop sobre pixels.
    float wj = s.janela.getJanela().x; //2.f;
    float hj = s.janela.getJanela().y; //2.f;
    float delx = wj/fb.width();
    float dely = hj/fb.height();
    
    Vector3 cm;
    Vector3 dr;
    
    cm.z = s.janela.getJanela().z; //-3.f;
    for (int y=0; y<fb.height();++y)
    {
        cm.y = hj/2 - dely/2.f - dely*y;
        
        for(int x=0;x<fb.width();++x){
            cm.x = -wj/2.f + delx/2.f + delx*x;
            dr = cm - s.camera.getEye();
            dr = dr.normalized();

           
            //se quiser camera fixa
            Ray r = Ray(s.camera.getEye(), dr);
            
            HitRecord h;
            fb.setPixel(x,y,closestHit(s,r,h)?shade(s,r,h):s.background);
        }
    }
}
