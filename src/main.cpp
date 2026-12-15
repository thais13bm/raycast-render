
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
#include "Cone.h"
#include "Cylinder.h"
#include "Mesh.h"
#include "Sphere.h"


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


    return projectDirectory/ "scenes"/ "projeto_final_salva.txt";
}


int main(int argc, char* argv[])
{
    try
    {
        // -----------------------------------------------------
        // Resolução da imagem
        // -----------------------------------------------------

        constexpr int WIDTH  = 500;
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

        Display::Callbacks displayCallbacks;
        displayCallbacks.orbitCamera =
            [&scene, &renderer](float deltaX, float deltaY, Framebuffer& target) {
                scene.camera.orbit(deltaX, deltaY);
                renderer.render(scene, target);
            };
        displayCallbacks.render =
            [&scene, &renderer](Framebuffer& target) {
                renderer.render(scene, target);
            };
        displayCallbacks.pickObject =
            [&scene, &renderer](int pixelX, int pixelY, int width, int height) {
                const Ray ray=scene.camera.generateRay(
                    pixelX,pixelY,width,height);
                const Renderer::IntersectionTrace trace=
                    renderer.traceClosestHit(scene,ray);
                scene.selectedObjectIndex.reset();
                if(!trace.found||
                   trace.closestHit.objectIndex>=scene.objects.size()){
                    return;
                }
                scene.selectedObjectIndex=trace.closestHit.objectIndex;
            };
        displayCallbacks.deselectObject =
            [&scene]() {
                const bool hadSelection=scene.selectedObjectIndex.has_value();
                scene.selectedObjectIndex.reset();
                return hadSelection;
            };
        displayCallbacks.hasSelection =
            [&scene]() {
                return scene.selectedObjectIndex.has_value()&&
                    *scene.selectedObjectIndex<scene.objects.size();
            };
        displayCallbacks.applyTransform =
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
            };
        displayCallbacks.changeSelectedMaterial =
            [&scene](const Color& ka,const Color& kd,const Color& ks,
                     float shininess) {
                if(!scene.selectedObjectIndex||
                   *scene.selectedObjectIndex>=scene.objects.size()){
                    return std::string("Selecione um objeto antes de mudar o material.");
                }
                const auto finiteColor=[](const Color& value) {
                    return std::isfinite(value.r)&&std::isfinite(value.g)&&
                        std::isfinite(value.b);
                };
                if(!finiteColor(ka)||!finiteColor(kd)||!finiteColor(ks)){
                    return std::string("Ka, Kd e Ks devem conter valores finitos.");
                }
                if(!std::isfinite(shininess)||shininess<=0.f){
                    return std::string("Shininess deve ser finito e maior que zero.");
                }
                Object& object=*scene.objects[*scene.selectedObjectIndex];
                Material material=object.getMaterial();
                material.ka=ka;
                material.kd=kd;
                material.ks=ks;
                material.shininess=shininess;
                object.setMaterial(material);
                return std::string();
            };
        displayCallbacks.cameraPose =
            [&scene]() {
                const Vector3 eye=scene.camera.getEye();
                return Display::CameraPose{
                    eye,
                    scene.camera.getLookAt(),
                    scene.camera.getUp(),
                    scene.camera.getFocalLength(),
                    scene.camera.getWindowCenter(),
                    scene.camera.getWindowWidth(),
                    scene.camera.getWindowHeight(),
                    scene.camera.getProjection(),
                    scene.camera.getProjectionAlpha(),
                    scene.camera.getProjectionTheta()
                };
            };
        displayCallbacks.setCameraPose =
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
            };
        displayCallbacks.projectPoint =
            [&scene,framebufferWidth,framebufferHeight](
                const Vector3& point,float& pixelX,float& pixelY) {
                return scene.camera.projectPoint(
                    point,framebufferWidth,framebufferHeight,pixelX,pixelY);
            };
        displayCallbacks.traceClosestHit =
            [&scene, &renderer](const Ray& ray) {
                return renderer.traceClosestHit(scene, ray);
            };
        displayCallbacks.tracePhong =
            [&scene, &renderer](const Ray& ray, const HitRecord& hit) {
                return renderer.tracePhong(scene, ray, hit);
            };
        displayCallbacks.defaultSavePath =
            (sceneFile.parent_path()/
             (sceneFile.stem().string()+"_salva.txt")).string();
        displayCallbacks.saveScene =
            [&scene](const std::string& path) {
                try{
                    SceneSaver::saveToFile(scene,path);
                    return std::string();
                }catch(const std::exception& error){
                    return std::string(error.what());
                }
            };
        displayCallbacks.addObject =
            [&scene](const Display::AddObjectRequest& request) {
                const auto finiteVector=[](const Vector3& value) {
                    return std::isfinite(value.x)&&std::isfinite(value.y)&&
                        std::isfinite(value.z);
                };
                const auto finiteColor=[](const Color& value) {
                    return std::isfinite(value.r)&&std::isfinite(value.g)&&
                        std::isfinite(value.b);
                };
                if(!finiteVector(request.position)||!finiteVector(request.axis)||
                   !finiteVector(request.size)||!finiteColor(request.material.ka)||
                   !finiteColor(request.material.kd)||!finiteColor(request.material.ks)||
                   !std::isfinite(request.material.shininess)||request.material.shininess<=0.f){
                    return std::string("Informe valores finitos e shininess maior que zero.");
                }

                try{
                    std::shared_ptr<Object> object;
                    switch(request.type){
                    case Display::AddObjectType::Sphere:
                        if(!std::isfinite(request.radius)||request.radius<=0.f)
                            return std::string("O raio deve ser finito e maior que zero.");
                        object=std::make_shared<Sphere>(
                            request.position,request.radius,request.material);
                        break;
                    case Display::AddObjectType::Cylinder:
                    case Display::AddObjectType::Cone:{
                        if(!std::isfinite(request.radius)||request.radius<=0.f||
                           !std::isfinite(request.height)||request.height<=0.f)
                            return std::string("Raio e altura devem ser finitos e maiores que zero.");
                        const float axisLength=request.axis.length();
                        if(!std::isfinite(axisLength)||axisLength<=1e-8f)
                            return std::string("O eixo deve ter comprimento maior que zero.");
                        if(request.type==Display::AddObjectType::Cylinder){
                            object=std::make_shared<Cylinder>(
                                request.position,request.axis,request.radius,
                                request.height,request.material,request.closed);
                        }else{
                            object=std::make_shared<Cone>(
                                request.position,request.axis,request.radius,
                                request.height,request.material,request.closed);
                        }
                        break;
                    }
                    case Display::AddObjectType::Mesh:{
                        if(request.size.x<=0.f||request.size.y<=0.f||request.size.z<=0.f)
                            return std::string("As dimensoes da mesh devem ser maiores que zero.");
                        const std::shared_ptr<Mesh> mesh=makeUnitCubeMesh(request.material);
                        mesh->setScale(request.size.x,request.size.y,request.size.z);
                        mesh->setTranslation(
                            request.position.x,request.position.y,request.position.z);
                        mesh->applyTransformations();
                        object=mesh;
                        break;
                    }
                    default:
                        return std::string("Tipo de objeto desconhecido.");
                    }
                    scene.objects.push_back(std::move(object));
                    scene.selectedObjectIndex=scene.objects.size()-1;
                    return std::string();
                }catch(const std::exception& error){
                    return std::string(error.what());
                }
            };
        displayCallbacks.removeSelectedObject =
            [&scene]() {
                if(!scene.selectedObjectIndex||
                   *scene.selectedObjectIndex>=scene.objects.size()){
                    return std::string("Selecione um objeto antes de removê-lo.");
                }
                scene.objects.erase(
                    scene.objects.begin()+
                    static_cast<std::ptrdiff_t>(*scene.selectedObjectIndex));
                scene.selectedObjectIndex.reset();
                return std::string();
            };
        displayCallbacks.copySelectedObject =
            [&scene](const Vector3& translation) {
                if(!scene.selectedObjectIndex||
                   *scene.selectedObjectIndex>=scene.objects.size()){
                    return std::string("Selecione um objeto antes de copia-lo.");
                }
                if(!std::isfinite(translation.x)||!std::isfinite(translation.y)||
                   !std::isfinite(translation.z)){
                    return std::string("A translacao deve conter valores finitos.");
                }
                try{
                    std::shared_ptr<Object> copy=
                        scene.objects[*scene.selectedObjectIndex]->clone();
                    copy->setTranslation(
                        translation.x,translation.y,translation.z);
                    copy->applyTransformations();
                    scene.objects.push_back(std::move(copy));
                    scene.selectedObjectIndex=scene.objects.size()-1;
                    return std::string();
                }catch(const std::exception& error){
                    return std::string(error.what());
                }
            };
        displayCallbacks.ambientLight =
            [&scene]() {
                return scene.ambientLight;
            };
        displayCallbacks.setAmbientLight =
            [&scene](const Color& ambientLight) {
                if(!std::isfinite(ambientLight.r)||
                   !std::isfinite(ambientLight.g)||
                   !std::isfinite(ambientLight.b)){
                    return std::string(
                        "A luz ambiente deve conter valores RGB finitos.");
                }
                scene.ambientLight=ambientLight;
                return std::string();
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
