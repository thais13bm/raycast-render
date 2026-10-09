#include "Mesh.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace{
constexpr float epsilon=1e-8f;

bool barycentricInside(const Vector3& point,const Vector3& a,const Vector3& b,const Vector3& c,
                       float& beta,float& gamma){
    const Vector3 v0=b-a;
    const Vector3 v1=c-a;
    const Vector3 v2=point-a;
    const float d00=v0.dot(v0);
    const float d01=v0.dot(v1);
    const float d11=v1.dot(v1);
    const float d20=v2.dot(v0);
    const float d21=v2.dot(v1);
    const float denominator=d00*d11-d01*d01;
    if(std::fabs(denominator)<epsilon)return false;

    beta=(d11*d20-d01*d21)/denominator;
    gamma=(d00*d21-d01*d20)/denominator;
    const float alpha=1.f-beta-gamma;
    return alpha>=-epsilon && beta>=-epsilon && gamma>=-epsilon;
}
}

std::vector<MeshEdge> Mesh::buildEdges(const std::vector<MeshFace>& faces){
    std::vector<MeshEdge> edges;
    std::map<std::pair<int,int>,int> edgeIds;
    for(const auto& face:faces){
        for(std::size_t index=0;index<face.vertexIds.size();++index){
            const int start=face.vertexIds[index];
            const int end=face.vertexIds[(index+1)%face.vertexIds.size()];
            const auto key=std::minmax(start,end);
            if(edgeIds.find(key)!=edgeIds.end())continue;
            const int edgeId=static_cast<int>(edges.size());
            edgeIds.emplace(key,edgeId);
            edges.push_back({edgeId,start,end});
        }
    }
    return edges;
}

Mesh::Mesh(std::vector<MeshVertex> vertices,std::vector<MeshFace> faces):
    Mesh(std::move(vertices),std::move(faces),Material()){}

Mesh::Mesh(std::vector<MeshVertex> vertices,std::vector<MeshFace> faces,const Material& material):
    vertices_(std::move(vertices)),faces_(std::move(faces)),material_(material){
    edges_=buildEdges(faces_);
}

std::string Mesh::debugDescription()const{
    std::ostringstream out;
    out<<"Malha | vertices="<<vertices_.size()<<", arestas="<<edges_.size()<<", faces="<<faces_.size();
    return out.str();
}

const MeshVertex& Mesh::vertexById(int id)const{
    for(const auto& vertex:vertices_){
        if(vertex.id==id)return vertex;
    }
    throw std::invalid_argument("Vertice inexistente na malha");
}

std::array<Vector3,3> Mesh::faceVertices(const MeshFace& face)const{
    return {vertexById(face.vertexIds[0]).position,
            vertexById(face.vertexIds[1]).position,
            vertexById(face.vertexIds[2]).position};
}

bool Mesh::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit)const{
    bool found=false;
    float closest=tMax;

    for(const auto& face:faces_){
        const std::array<Vector3,3> vertices=faceVertices(face);

        const Vector3 side0=vertices[1]-vertices[0];
        const Vector3 side1=vertices[2]-vertices[0];
        const Vector3 normal=side0.cross(side1);

        // Se a normal for muito pequeno, a face é degenerada e não pode ser usada para interseção.
        // Se a normal estiver apontando para o mesmo lado do raio, a face está voltada para trás e não precisa ser usada para interseção.
        if(normal.length()<epsilon||normal.dot(ray.direction)>=0.f)continue;

        
        // interseção do plano da face com o raio
        const float denominator=normal.dot(ray.direction);
        const float t=normal.dot(vertices[0]-ray.origin)/denominator;

        if(t<tMin||t>closest)continue;

        
        const Vector3 point=ray.at(t);
        float beta=0.f,gamma=0.f;
        if(!barycentricInside(point,vertices[0],vertices[1],vertices[2],beta,gamma))continue;

        closest=t;
        hit.t=t;
        hit.point=point;
        hit.normal=normal.normalized();
        hit.material=&material_;
        hit.object=this;
        found=true;
    }
    return found;
}