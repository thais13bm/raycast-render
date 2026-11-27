
#include <iostream>
#include <exception>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <string>

#include "SceneLoader.h"
#include "Framebuffer.h"
#include "Renderer.h"
#include "Display.h"
#include "SceneSaver.h"


namespace fs = std::filesystem;


static fs::path getDefaultScenePath()
{
    /*
     * Estrutura esperada:
     *
     * RayTracer/
     *
     *     src/
     *         main.cpp
     *
     *     scenes/
     *         scene1.txt
     *
     *
     * __FILE__ aponta para:
     *
     * RayTracer/src/main.cpp
     *
     * Portanto:
     *
     * parent_path()             -> src
     * parent_path().parent()    -> RayTracer
     */

    fs::path sourceFile(__FILE__);

    fs::path projectDirectory = sourceFile.parent_path().parent_path();


    return projectDirectory/ "scenes"/ "projeto_final.txt";
}


int main(int argc, char* argv[])
{
    try
    {
        // -----------------------------------------------------
        // Resolução da imagem
        // -----------------------------------------------------

        constexpr int WIDTH  = 800;
        constexpr int HEIGHT = 500;
        constexpr float FRAMEBUFFER_RESOLUTION_SCALE = (1.0f)/(1.0f);
        const int framebufferWidth=std::max(
            1,static_cast<int>(WIDTH*FRAMEBUFFER_RESOLUTION_SCALE));
        const int framebufferHeight=std::max(
            1,static_cast<int>(HEIGHT*FRAMEBUFFER_RESOLUTION_SCALE));


        // -----------------------------------------------------
        // Arquivo da cena
        // -----------------------------------------------------

        fs::path sceneFile;


        if (argc > 1)
        {
            /*
             * Permite passar outro arquivo no Xcode:
             *
             * Product
             *   -> Scheme
             *   -> Edit Scheme
             *   -> Run
             *   -> Arguments
             */

            sceneFile = fs::path(argv[1]);
        }
        else
        {
            sceneFile = getDefaultScenePath();
        }


        // -----------------------------------------------------
        // Verifica arquivo
        // -----------------------------------------------------

        if (!fs::exists(sceneFile))
        {
            std::cerr
                << "\nScene file not found:\n"
                << sceneFile
                << "\n";

            return 1;
        }


        std::cout
            << "\nLoading scene:\n"
            << sceneFile
            << "\n\n";


        // -----------------------------------------------------
        // Lê a cena
        // -----------------------------------------------------

        Scene scene = SceneLoader::loadFromFile(sceneFile.string());


        // -----------------------------------------------------
        // Cria framebuffer
        // -----------------------------------------------------

        Framebuffer framebuffer(framebufferWidth,framebufferHeight);


        // -----------------------------------------------------
        // Ray Tracing
        //
        // TODO: alunos trabalham principalmente daqui para
        // baixo nas classes Renderer, Camera e Sphere.
        // -----------------------------------------------------

        Renderer renderer;


        std::cout
            << "Rendering "
            << framebufferWidth
            << " x "
            << framebufferHeight
            << " pixels...\n";


        renderer.render(
            scene,
            framebuffer
        );


        std::cout << "Rendering completed.\n";

        const Display::Callbacks displayCallbacks{
            [&scene, &renderer](float deltaX, float deltaY, Framebuffer& target) {
                scene.camera.orbit(deltaX, deltaY);
                renderer.render(scene, target);
            },
            [&scene, &renderer](Framebuffer& target) {
                renderer.render(scene, target);
            },
            [&scene, &renderer](int pixelX, int pixelY, int width, int height) {
                const Ray ray=scene.camera.generateRay(
                    pixelX,pixelY,width,height);
                const Renderer::IntersectionTrace trace=
                    renderer.traceClosestHit(scene,ray);
                scene.selectedObjectIndex.reset();
                if(!trace.found){
                    return;
                }
                for(std::size_t index=0;index<scene.objects.size();++index){
                    if(scene.objects[index].get()==trace.closestHit.object){
                        scene.selectedObjectIndex=index;
                        return;
                    }
                }
            },
            [&scene]() {
                const bool hadSelection=scene.selectedObjectIndex.has_value();
                scene.selectedObjectIndex.reset();
                return hadSelection;
            },
            [&scene]() {
                return scene.selectedObjectIndex.has_value()&&
                    *scene.selectedObjectIndex<scene.objects.size();
            },
            [&scene](const Display::TransformRequest& request) {
                if(!scene.selectedObjectIndex||
                   *scene.selectedObjectIndex>=scene.objects.size()){
                    return std::string("Selecione um objeto antes de aplicar transformacoes.");
                }

                try{
                    Object& object=*scene.objects[*scene.selectedObjectIndex];
                    const Ray arbitraryAxis(
                        request.axisStart,request.axisEnd-request.axisStart);
                    if(request.useArbitraryAxis){
                        Matrix4::rotationAroundAxis(arbitraryAxis,request.axisDegrees);
                    }
                    if(request.useMirror){
                        Matrix4::mirrorRelativeToPlane(
                            request.mirrorPoint,request.mirrorNormal);
                    }
                    if(request.shear.x!=0.f||request.shear.y!=0.f||
                       request.shear.z!=0.f){
                        object.setShear(
                            request.shear.x,request.shear.y,request.shear.z);
                    }
                    object.setTranslation(
                        request.translation.x,request.translation.y,request.translation.z);
                    object.setScale(request.scale.x,request.scale.y,request.scale.z);
                    if(!request.useArbitraryAxis)
                    {
                        object.setRotation(
                            request.rotation.x,request.rotation.y,request.rotation.z);
                    }
                    object.applyTransformations();
                    if(request.useArbitraryAxis){
                        object.rotateAroundAxis(arbitraryAxis,request.axisDegrees);
                    }
                    if(request.useMirror){
                        object.mirrorRelativeToPlane(
                            request.mirrorPoint,request.mirrorNormal);
                    }
                    return std::string();
                }catch(const std::exception& error){
                    return std::string(error.what());
                }
            },
            [&scene]() {
                const Vector3 eye=scene.camera.getEye();
                return Display::CameraPose{
                    eye,
                    scene.camera.getLookAt(),
                    scene.camera.getUp(),
                    scene.camera.getfocalLength(),
                    scene.camera.getWindowCenter(),
                    scene.camera.getWindowWidth(),
                    scene.camera.getWindowHeight(),
                    scene.camera.getProjection(),
                    scene.camera.getProjectionAlpha(),
                    scene.camera.getProjectionTheta()
                };
            },
            [&scene](const Display::CameraPose& pose) {
                if(!std::isfinite(pose.windowCenter.x)||
                   !std::isfinite(pose.windowCenter.y)||
                   !std::isfinite(pose.windowWidth)||pose.windowWidth<=0.f||
                   !std::isfinite(pose.windowHeight)||pose.windowHeight<=0.f){
                    return std::string(
                        "O centro deve ser finito e a largura e altura da janela devem ser positivas.");
                }
                Camera updatedCamera=scene.camera;
                if(!updatedCamera.setProjection(
                       pose.projection,pose.alpha,pose.theta)){
                    return std::string(
                        "Para projecao paralela, alfa deve ser finito e theta deve estar entre 0 e 90 graus.");
                }
                if(!updatedCamera.setPose(
                       pose.eye,pose.atPoint,pose.upPoint,pose.focalLength)){
                    return std::string(
                        "Informe pontos que definam uma orientacao valida e uma distancia focal positiva.");
                }
                if(!updatedCamera.setWindow(
                       pose.windowCenter,pose.windowWidth,pose.windowHeight)){
                    return std::string(
                        "O centro deve ser finito e a largura e altura da janela devem ser positivas.");
                }
                scene.camera=updatedCamera;
                return std::string();
            },
            [&scene,framebufferWidth,framebufferHeight](
                const Vector3& point,float& pixelX,float& pixelY) {
                return scene.camera.projectPoint(
                    point,framebufferWidth,framebufferHeight,pixelX,pixelY);
            },
            [&scene, &renderer](const Ray& ray) {
                return renderer.traceClosestHit(scene, ray);
            },
            [&scene, &renderer](const Ray& ray, const HitRecord& hit) {
                return renderer.tracePhong(scene, ray, hit);
            },
            (sceneFile.parent_path()/
             (sceneFile.stem().string()+"_salva.txt")).string(),
            [&scene](const std::string& path) {
                try{
                    SceneSaver::saveToFile(scene,path);
                    return std::string();
                }catch(const std::exception& error){
                    return std::string(error.what());
                }
            }
        };

        Display::show(
            framebuffer,displayCallbacks,"CPU Ray Tracer",WIDTH,HEIGHT);
    }

    catch (
        const std::exception& e
    )
    {
        std::cerr
            << "\nERROR: "
            << e.what()
            << "\n";

        return 1;
    }


    return 0;
}
