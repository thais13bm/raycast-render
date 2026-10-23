#pragma once

#include "Framebuffer.h"
#include "Renderer.h"

class Display
{
public:
    static void show(
        Framebuffer& framebuffer,
        Scene& scene,
        const Renderer& renderer,
        const char* title,
        int displayWidth,
        int displayHeight);
};
