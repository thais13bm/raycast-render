cmake_minimum_required(VERSION 3.16)

project(raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui-1.92.9b)

set(RAYTRACER_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp
    src/Camera.cpp
    src/Color.cpp
    src/Display.cpp
    src/Framebuffer.cpp
    src/Janela.cpp
    src/main.cpp
    src/Material.cpp
    src/Matrix4.cpp
    src/Object.cpp
    src/PointLight.cpp
    src/Ray.cpp
    src/Renderer.cpp
    src/Scene.cpp
    src/SceneLoader.cpp
    src/SceneSaver.cpp
    src/Texture.cpp
    src/primitives/Cone.cpp
    src/primitives/Cylinder.cpp
    src/primitives/Mesh.cpp
    src/primitives/Plane.cpp
    src/primitives/Sphere.cpp
    src/Vector3.cpp
)

add_executable(raytracer ${RAYTRACER_SOURCES})

target_include_directories(raytracer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/header
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

file(DOWNLOAD
    https://raw.githubusercontent.com/nothings/stb/master/stb_image.h
    ${CMAKE_CURRENT_BINARY_DIR}/stb_image.h
    STATUS STB_IMAGE_DOWNLOAD_STATUS
)
list(GET STB_IMAGE_DOWNLOAD_STATUS 0 STB_IMAGE_DOWNLOAD_CODE)
if(NOT STB_IMAGE_DOWNLOAD_CODE EQUAL 0)
    message(FATAL_ERROR "Nao foi possivel baixar stb_image.h: ${STB_IMAGE_DOWNLOAD_STATUS}")
endif()
target_include_directories(raytracer PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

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
