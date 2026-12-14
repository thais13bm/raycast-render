#pragma once

#include "Camera.h"
#include "Framebuffer.h"
#include "Material.h"
#include "Renderer.h"
#include <functional>
#include <string>

class Display
{
public:
    struct CameraPose {
        Vector3 eye;
        Vector3 atPoint;
        Vector3 upPoint;
        float focalLength;
        Vector3 windowCenter;
        float windowWidth;
        float windowHeight;
        Camera::Projection projection;
        float alpha;
        float theta;
    };

    struct TransformRequest {
        Vector3 translation;
        Vector3 scale{1.0f, 1.0f, 1.0f};
        Vector3 rotation;
        bool useArbitraryAxis = false;
        Vector3 axisStart;
        Vector3 axisEnd{0.0f, 1.0f, 0.0f};
        float axisDegrees = 0.0f;
        Vector3 shear;
        bool useMirror = false;
        Vector3 mirrorPoint;
        Vector3 mirrorNormal{0.0f, 1.0f, 0.0f};
    };

    enum class AddObjectType {
        Sphere,
        Cylinder,
        Cone,
        Mesh
    };

    struct AddObjectRequest {
        AddObjectType type;
        Vector3 position;
        Vector3 axis{0.0f, 1.0f, 0.0f};
        Vector3 size{1.0f, 1.0f, 1.0f};
        float radius = 1.0f;
        float height = 2.0f;
        bool closed = true;
        Material material;
    };

    struct Callbacks {
        std::function<void(float, float, Framebuffer&)> orbitCamera;
        std::function<void(Framebuffer&)> render;
        std::function<void(int, int, int, int)> pickObject;
        std::function<bool()> deselectObject;
        std::function<bool()> hasSelection;
        std::function<std::string(const TransformRequest&)> applyTransform;
        std::function<std::string(const Color&,const Color&,const Color&,float)> changeSelectedMaterial;
        std::function<CameraPose()> cameraPose;
        std::function<std::string(const CameraPose&)> setCameraPose;
        std::function<bool(const Vector3&,float&,float&)> projectPoint;
        std::function<Renderer::IntersectionTrace(const Ray&)> traceClosestHit;
        std::function<Renderer::PhongTrace(const Ray&, const HitRecord&)> tracePhong;
        std::string defaultSavePath;
        std::function<std::string(const std::string&)> saveScene;
        std::function<std::string(const AddObjectRequest&)> addObject;
        std::function<std::string()> removeSelectedObject;
        std::function<std::string(const Vector3&)> copySelectedObject;
        std::function<Color()> ambientLight;
        std::function<std::string(const Color&)> setAmbientLight;
    };

    static void show(
        Framebuffer& framebuffer,
        const Callbacks& callbacks,
        const char* title,
        int displayWidth,
        int displayHeight);
};
