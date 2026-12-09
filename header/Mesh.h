#pragma once

#include "Object.h"
#include <array>
#include <string>
#include <vector>

struct MeshVertex{
    int id;
    Vector3 position;
};

struct MeshEdge{
    int id;
    int startVertexId;
    int endVertexId;
};

struct MeshFace{
    int id;
    std::array<int,3> vertexIds;
};

class Mesh: public Object{
    std::vector<MeshVertex> vertices_;
    std::vector<MeshEdge> edges_;
    std::vector<MeshFace> faces_;
    Material material_;
    Vector3 boundsMin_;
    Vector3 boundsMax_;
    bool boundsValid_=false;

    static std::vector<MeshEdge> buildEdges(const std::vector<MeshFace>&);
    void updateAABB();
    const MeshVertex& vertexById(int)const;
    std::array<Vector3,3> faceVertices(const MeshFace&)const;
    void transformAttributes(const Matrix4&,const Matrix4&,const Matrix4&) override;
    void transformAttributesWithPivot(const Matrix4&,const Matrix4&,
                                      const Matrix4&,const Vector3&) override;
    void transformGeometryGlobal(const Matrix4&) override;

public:
    Mesh(std::vector<MeshVertex>,std::vector<MeshFace>);
    Mesh(std::vector<MeshVertex>,std::vector<MeshFace>,const Material&);
    std::shared_ptr<Object> clone()const override;
    bool supportsShear()const override;
    float getMinX()const;
    float getMinY()const;
    float getMinZ()const;
    bool intersect(const Ray&,float,float,HitRecord&,std::vector<std::string>* details=nullptr)const override;
    std::string debugDescription()const override;
    void writeSceneFormat(std::ostream& output)const override;
};

std::shared_ptr<Mesh> makeUnitCubeMesh(const Material& material);
