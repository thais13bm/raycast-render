cmake_minimum_required(VERSION 3.16)

project(raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RAYTRACER_SOURCES
    src/Camera.cpp
    src/Color.cpp
    src/Display.cpp
    src/Framebuffer.cpp
    src/Janela.cpp
    src/main.cpp
    src/Material.cpp
    src/PointLight.cpp
    src/Ray.cpp
    src/Renderer.cpp
    src/Scene.cpp
    src/SceneLoader.cpp
    src/primitives/Cone.cpp
    src/primitives/Cylinder.cpp
    src/primitives/Plane.cpp
    src/primitives/Sphere.cpp
    src/Vector3.cpp
)

add_executable(raytracer ${RAYTRACER_SOURCES})

target_include_directories(raytracer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/header
)

find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

if(TARGET glfw)
    set(GLFW_TARGET glfw)
elseif(TARGET glfw3::glfw)
    set(GLFW_TARGET glfw3::glfw)
else()
    message(FATAL_ERROR "Could not find a GLFW CMake target")
endif()

target_link_libraries(raytracer PRIVATE
    ${GLFW_TARGET}
    OpenGL::GL
)

if(WIN32)
    target_link_libraries(raytracer PRIVATE opengl32)
elseif(APPLE)
    target_link_libraries(raytracer PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()
