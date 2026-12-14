#include "Mesh.h"
#include "SceneFormat.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace{
constexpr float epsilon=1e-8f;

Vector3 minimumCoordinates(const std::vector<MeshVertex>& vertices){
    if(vertices.empty())
        throw std::logic_error("Cannot find minimum coordinates of an empty mesh.");

    Vector3 minimum=vertices.front().position;
    for(const auto& vertex:vertices){
        minimum.x=std::min(minimum.x,vertex.position.x);
        minimum.y=std::min(minimum.y,vertex.position.y);
        minimum.z=std::min(minimum.z,vertex.position.z);
    }
    return minimum;
}

float mixedProduct(const Vector3& a,const Vector3& b,const Vector3& c){
    return c.dot(a.cross(b));
}

bool barycentricInside(const Vector3& point,const Vector3& a,const Vector3& b,const Vector3& c,
                       float& beta,float& gamma,std::vector<std::string>* details){
    const Vector3 v0=b-a;
    const Vector3 v1=c-a;
    const Vector3 v2=point-a;
    const Vector3 normal=v0.cross(v1);
    const float denominator=mixedProduct(v0,v1,normal);
    const float betaNumerator=mixedProduct(v2,v1,normal);
    const float gammaNumerator=mixedProduct(v0,v2,normal);
    if(details){
        std::ostringstream line;
        line<<"v0 = B-A = ("<<v0.x<<", "<<v0.y<<", "<<v0.z
            <<"), v1 = C-A = ("<<v1.x<<", "<<v1.y<<", "<<v1.z
            <<"), v2 = P-A = ("<<v2.x<<", "<<v2.y<<", "<<v2.z
            <<"), N = v0 cross v1 = ("<<normal.x<<", "<<normal.y<<", "<<normal.z<<")";
        details->push_back(line.str());
        line.str("");line.clear();
        line<<"Produto misto (v0, v1, N) = "<<denominator
            <<", produto misto (v2, v1, N) = "<<betaNumerator
            <<", produto misto (v0, v2, N) = "<<gammaNumerator;
        details->push_back(line.str());
    }
    if(std::fabs(denominator)<epsilon){
        if(details)details->push_back("Triangulo degenerado: produto misto proximo de zero.");
        return false;
    }

    beta=betaNumerator/denominator;
    gamma=gammaNumerator/denominator;
    const float alpha=1.f-beta-gamma;
    const bool inside=alpha>=-epsilon && beta>=-epsilon && gamma>=-epsilon;
    if(details){
        std::ostringstream line;
        line<<"Coordenadas baricentricas: beta = "<<beta<<", gamma = "<<gamma
            <<", alpha = 1-beta-gamma = "<<alpha<<"; dentro do triangulo = "
            <<(inside?"sim":"nao");
        details->push_back(line.str());
    }
    return inside;
}

bool intersectAABB(const Ray& ray,const Vector3& minimum,const Vector3& maximum,
                   float tMin,float tMax){
    const float origins[3]={ray.origin.x,ray.origin.y,ray.origin.z};
    const float directions[3]={ray.direction.x,ray.direction.y,ray.direction.z};
    const float boundsMin[3]={minimum.x,minimum.y,minimum.z};
    const float boundsMax[3]={maximum.x,maximum.y,maximum.z};

    for(int axis=0;axis<3;++axis){
        if(directions[axis]==0.f){
            if(origins[axis]<boundsMin[axis]||origins[axis]>boundsMax[axis])
                return false;
            continue;
        }

        float near=(boundsMin[axis]-origins[axis])/directions[axis];
        float far=(boundsMax[axis]-origins[axis])/directions[axis];
        if(near>far)std::swap(near,far);
        tMin=std::max(tMin,near);
        tMax=std::min(tMax,far);
        if(tMin>tMax)return false;
    }
    return true;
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
    vertices_(std::move(vertices)),faces_(std::move(faces)){
    setMaterial(material);
    edges_=buildEdges(faces_);
    updateAABB();
}

void Mesh::updateAABB(){
    if(vertices_.empty()){
        boundsValid_=false;
        return;
    }

    boundsMin_=vertices_.front().position;
    boundsMax_=vertices_.front().position;
    for(const MeshVertex& vertex:vertices_){
        boundsMin_.x=std::min(boundsMin_.x,vertex.position.x);
        boundsMin_.y=std::min(boundsMin_.y,vertex.position.y);
        boundsMin_.z=std::min(boundsMin_.z,vertex.position.z);
        boundsMax_.x=std::max(boundsMax_.x,vertex.position.x);
        boundsMax_.y=std::max(boundsMax_.y,vertex.position.y);
        boundsMax_.z=std::max(boundsMax_.z,vertex.position.z);
    }
    boundsValid_=true;
}

std::shared_ptr<Mesh> makeUnitCubeMesh(const Material& material){
    std::vector<MeshVertex> vertices{
        {0,{0.0f,0.0f,0.0f}},
        {1,{1.0f,0.0f,0.0f}},
        {2,{1.0f,0.0f,1.0f}},
        {3,{0.0f,0.0f,1.0f}},
        {4,{0.0f,1.0f,0.0f}},
        {5,{1.0f,1.0f,0.0f}},
        {6,{1.0f,1.0f,1.0f}},
        {7,{0.0f,1.0f,1.0f}}
    };
    std::vector<MeshFace> faces{
        {0,{0,1,2}},
        {1,{0,2,3}},
        {2,{4,6,5}},
        {3,{4,7,6}},
        {4,{0,5,1}},
        {5,{0,4,5}},
        {6,{1,6,2}},
        {7,{1,5,6}},
        {8,{2,7,3}},
        {9,{2,6,7}},
        {10,{3,4,0}},
        {11,{3,7,4}}
    };
    return std::make_shared<Mesh>(std::move(vertices),std::move(faces),material);
}

std::shared_ptr<Object> Mesh::clone()const{
    return std::make_shared<Mesh>(*this);
}

bool Mesh::supportsShear()const{
    return true;
}

float Mesh::getMinX()const{
    return boundsValid_?boundsMin_.x:minimumCoordinates(vertices_).x;
}

float Mesh::getMinY()const{
    return boundsValid_?boundsMin_.y:minimumCoordinates(vertices_).y;
}

float Mesh::getMinZ()const{
    return boundsValid_?boundsMin_.z:minimumCoordinates(vertices_).z;
}

void Mesh::transformAttributes(const Matrix4& translation,const Matrix4& rotation,
                               const Matrix4& scale){
    if(vertices_.empty()){
        updateAABB();
        return;
    }

    const Vector3 pivot=boundsValid_?boundsMin_:minimumCoordinates(vertices_);
    transformAttributesWithPivot(translation,rotation,scale,pivot);
}

void Mesh::transformAttributesWithPivot(const Matrix4& translation,
                                        const Matrix4& rotation,
                                        const Matrix4& scale,
                                        const Vector3& pivot){
    if(vertices_.empty()){
        updateAABB();
        return;
    }

    const Matrix4 toOrigin=Matrix4::translation(-pivot.x,-pivot.y,-pivot.z);
    const Matrix4 fromOrigin=Matrix4::translation(pivot.x,pivot.y,pivot.z);
    const Matrix4 transformation=
        translation*rotation*fromOrigin*shearMatrix()*scale*toOrigin;

    for(auto& vertex:vertices_){
        vertex.position=transformation.multiplyPoint(vertex.position);
    }
    updateAABB();
}

void Mesh::transformGeometryGlobal(const Matrix4& transformation){
    for(auto& vertex:vertices_){
        vertex.position=transformation.multiplyPoint(vertex.position);
    }
    updateAABB();

    // Se a transformação global inverteu a orientação da malha, inverta a ordem dos vértices de cada face. (reflexao)
    const float determinant=
        transformation(0,0)*(transformation(1,1)*transformation(2,2)-
                             transformation(1,2)*transformation(2,1))-
        transformation(0,1)*(transformation(1,0)*transformation(2,2)-
                             transformation(1,2)*transformation(2,0))+
        transformation(0,2)*(transformation(1,0)*transformation(2,1)-
                             transformation(1,1)*transformation(2,0));
    if(determinant<0.0f){
        for(auto& face:faces_){
            std::swap(face.vertexIds[1],face.vertexIds[2]);
        }
    }
}

std::string Mesh::debugDescription()const{
    std::ostringstream out;
    out<<"Malha | vertices="<<vertices_.size()<<", arestas="<<edges_.size()<<", faces="<<faces_.size();
    return out.str();
}

void Mesh::writeSceneFormat(std::ostream& output)const{
    output<<"mesh\n";
    for(const MeshVertex& vertex:vertices_){
        output<<"v ";
        writeSceneVector(output,vertex.position);
    }
    for(const MeshFace& face:faces_){
        output<<"f "<<face.vertexIds[0]+1<<' '
              <<face.vertexIds[1]+1<<' '
              <<face.vertexIds[2]+1<<'\n';
    }
    output<<"endmesh\n";
    writeSceneMaterial(output,material_);
    output<<'\n';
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

bool Mesh::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit,
                     std::vector<std::string>* details)const{
    if(!boundsValid_||!intersectAABB(ray,boundsMin_,boundsMax_,tMin,tMax)){
        if(details)details->push_back("Raio rejeitado pelo teste de interseccao SLAB da AABB.");
        return false;
    }

    bool found=false;
    float closest=tMax;

    for(const auto& face:faces_){
        const std::array<Vector3,3> vertices=faceVertices(face);

        const Vector3 side0=vertices[1]-vertices[0];
        const Vector3 side1=vertices[2]-vertices[0];
        const Vector3 normal=side0.cross(side1);

        if(details){
            std::ostringstream line;
            line<<"Face "<<face.id+1<<" (vertices "<<face.vertexIds[0]+1<<", "
                <<face.vertexIds[1]+1<<", "<<face.vertexIds[2]+1<<"): A = ("
                <<vertices[0].x<<", "<<vertices[0].y<<", "<<vertices[0].z
                <<"), B = ("<<vertices[1].x<<", "<<vertices[1].y<<", "<<vertices[1].z
                <<"), C = ("<<vertices[2].x<<", "<<vertices[2].y<<", "<<vertices[2].z<<")";
            details->push_back(line.str());
            line.str("");line.clear();
            line<<"E1 = B-A = ("<<side0.x<<", "<<side0.y<<", "<<side0.z
                <<"), E2 = C-A = ("<<side1.x<<", "<<side1.y<<", "<<side1.z
                <<"), N = E1 cross E2 = ("<<normal.x<<", "<<normal.y<<", "<<normal.z
                <<"), |N| = "<<normal.length()<<", N dot D = "<<normal.dot(ray.direction);
            details->push_back(line.str());
        }

        // Se a normal for muito pequeno, a face é degenerada e não pode ser usada para interseção.
        // Se a normal estiver apontando para o mesmo lado do raio, a face está voltada para trás e não precisa ser usada para interseção.
        if(normal.length()<epsilon){
            if(details)details->push_back("Face ignorada: normal degenerada.");
            continue;
        }
        if(normal.dot(ray.direction)>=0.f){
            if(details)details->push_back("Face ignorada: backface (N dot D >= 0).");
            continue;
        }

        
        // interseção do plano da face com o raio
        const float denominator=normal.dot(ray.direction);
        const Vector3 toVertex=vertices[0]-ray.origin;
        const float numerator=normal.dot(toVertex);
        const float t=numerator/denominator;
        if(details){
            std::ostringstream line;
            line<<"Plano da face: A-O = ("<<toVertex.x<<", "<<toVertex.y<<", "<<toVertex.z
                <<"), numerador = N dot (A-O) = "<<numerator
                <<", denominador = N dot D = "<<denominator<<", t = "<<t
                <<"; intervalo = ["<<tMin<<", "<<closest<<"]";
            details->push_back(line.str());
        }

        if(t<tMin||t>closest){
            if(details)details->push_back("Candidato fora do intervalo t permitido.");
            continue;
        }

        
        const Vector3 point=ray.at(t);
        float beta=0.f,gamma=0.f;
        if(details){
            std::ostringstream line;
            line<<"P = O+tD = ("<<point.x<<", "<<point.y<<", "<<point.z<<")";
            details->push_back(line.str());
        }
        if(!barycentricInside(point,vertices[0],vertices[1],vertices[2],beta,gamma,details))
            continue;

        closest=t;
        hit.t=t;
        hit.point=point;
        hit.normal=normal.normalized();
        hit.material=&material_;
        hit.object=this;
        found=true;
        if(details){
            std::ostringstream line;
            line<<"Face aceita como mais proxima: t = "<<closest<<", normal unitaria = ("
                <<hit.normal.x<<", "<<hit.normal.y<<", "<<hit.normal.z<<")";
            details->push_back(line.str());
        }
    }
    if(details)details->push_back(found?"Resultado da malha: interseccao encontrada."
                                         :"Resultado da malha: nenhuma face intersectada.");
    return found;
}