#include "SceneSaver.h"
#include "SceneFormat.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>

namespace{
std::filesystem::path withTxtExtension(const std::string& path){
    if(path.empty())throw std::invalid_argument("Informe um nome para o arquivo da cena.");
    std::filesystem::path result(path);
    if(result.extension().empty())result+=".txt";
    else if(result.extension()!=".txt")result.replace_extension(".txt");
    return result;
}
}

void SceneSaver::saveToFile(const Scene& scene,const std::string& path){
    const std::filesystem::path outputPath=withTxtExtension(path);
    std::ofstream output(outputPath);
    if(!output)throw std::runtime_error("Nao foi possivel criar o arquivo: "+outputPath.string());

    output<<std::setprecision(std::numeric_limits<float>::max_digits10);
    const Vector3 eye=scene.camera.getEye();
    output<<"camera\n";
    writeSceneVector(output,eye);
    writeSceneVector(output,scene.camera.getLookAt());
    writeSceneVector(output,scene.camera.getUp());
    output<<scene.camera.getFocalLength()<<"\n\n";

    output<<"janela\n";
    writeSceneVector(output,scene.janela.getJanela());
    output<<"\ncameraWindow\n";
    writeSceneVector(output,scene.camera.getWindowCenter());
    output<<scene.camera.getWindowWidth()<<' '
          <<scene.camera.getWindowHeight()<<"\n\n";

    output<<"ambient\n";
    writeSceneColor(output,scene.ambientLight);
    output<<"\nbackground\n";
    writeSceneColor(output,scene.background);
    output<<'\n';

    for(const Light& light:scene.lights){
        output<<"light ";
        if(light.type()==LightType::Point){
            output<<"point\n";
            writeSceneVector(output,*light.position());
        }else if(light.type()==LightType::Spot){
            output<<"spot\n";
            writeSceneVector(output,*light.position());
            writeSceneVector(output,*light.direction());
            output<<*light.theta()<<'\n';
        }else{
            output<<"directional\n";
            writeSceneVector(output,*light.direction());
        }
        writeSceneColor(output,light.intensity());
        output<<'\n';
    }

    for(const std::shared_ptr<Object>& object:scene.objects){
        object->writeSceneFormat(output);
    }

    if(!output)throw std::runtime_error("Falha ao gravar o arquivo: "+outputPath.string());
}
