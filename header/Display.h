#pragma once

#include "Framebuffer.h"
#include "Renderer.h"

class Display
{
public:
    static void show(
        const Framebuffer& framebuffer,
        const Scene& scene,
        const Renderer& renderer,
        const char* title);
};
