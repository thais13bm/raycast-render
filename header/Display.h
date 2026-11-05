#pragma once

#include "Framebuffer.h"
#include "Renderer.h"
#include <functional>

class Display
{
public:
    struct Callbacks {
        std::function<void(float, float, Framebuffer&)> orbitCamera;
        std::function<void(Framebuffer&)> render;
        std::function<void(int, int, int, int)> pickObject;
        std::function<bool()> deselectObject;
        std::function<Vector3()> cameraEye;
        std::function<Renderer::IntersectionTrace(const Ray&)> traceClosestHit;
        std::function<Renderer::PhongTrace(const Ray&, const HitRecord&)> tracePhong;
    };

    static void show(
        Framebuffer& framebuffer,
        const Callbacks& callbacks,
        const char* title,
        int displayWidth,
        int displayHeight);
};
