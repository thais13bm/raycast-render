#include "SceneLoader.h"
#include "Cone.h"
#include "Cylinder.h"
#include "Mesh.h"
#include "Plane.h"
#include "Sphere.h"
#include "Texture.h"
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>
#include <cmath>

struct Transformation{
    char type;
    Vector3 values;
};

static Vector3 v3(std::istream&i){
    float x,y,z;
    i>>x>>y>>z;
    return{x,y,z};
}

static Color col(std::istream&i){
    float r,g,b;
    i>>r>>g>>b;
    return{r,g,b};
}

static float parseLightCoordinate(const std::string& token){
    std::size_t parsedLength=0;
    float value;
    try{
        value=std::stof(token,&parsedLength);
    }catch(const std::invalid_argument&){
        throw std::runtime_error("Tipo de luz invalido: "+token);
    }catch(const std::out_of_range&){
        throw std::runtime_error("Coordenada da luz fora do intervalo permitido.");
    }
    if(parsedLength!=token.size()||!std::isfinite(value))
        throw std::runtime_error("Coordenada da luz deve ser numerica e finita.");
    return value;
}

static Vector3 readLightVector(std::istream& input,const std::string& attribute){
    float x,y,z;
    if(!(input>>x>>y>>z))
        throw std::runtime_error("Dados incompletos para "+attribute+" da luz.");
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))
        throw std::runtime_error("Os valores de "+attribute+" da luz devem ser finitos.");
    return{x,y,z};
}

static Color readLightIntensity(std::istream& input){
    float r,g,b;
    if(!(input>>r>>g>>b))
        throw std::runtime_error("Intensidade incompleta na luz.");
    return{r,g,b};
}

static bool optionalBoolean(std::istream& input,std::string& pending,bool& hasPending,bool defaultValue){
    std::string token;
    if(!(input>>token))return defaultValue;
    if(token=="1"||token=="true")return true;
    if(token=="0"||token=="false")return false;
    pending=token;
    hasPending=true;
    return defaultValue;
}

static std::vector<Transformation> readOptionalTransformations(
    std::istream& input,std::string& pending,bool& hasPending){
    std::vector<Transformation> transformations;
    std::string token;
    while(true){
        if(hasPending){
            token=pending;
            hasPending=false;
        }else if(!(input>>token)){
            break;
        }

        if(!token.empty()&&token[0]=='#'){
            std::string line;
            std::getline(input,line);
            continue;
        }

        char type;
        if(token=="T")type='T';
        else if(token=="S")type='S';
        else if(token=="R")type='R';
        else if(token=="H")type='H';
        else{
            pending=token;
            hasPending=true;
            break;
        }

        float x,y,z;
        if(!(input>>x>>y>>z))
            throw std::runtime_error(std::string("Transformacao ")+type+" deve ter tres valores");
        transformations.push_back({type,{x,y,z}});
    }
    return transformations;
}

static void applyTransformations(
    Object& object,const std::vector<Transformation>& transformations,
    const Vector3* pivot=nullptr){
    for(const Transformation& transformation:transformations){
        const Vector3& values=transformation.values;
        if(transformation.type=='T'){
            object.setTranslation(values.x,values.y,values.z);
        }else if(transformation.type=='S'){
            object.setScale(values.x,values.y,values.z);
        }else if(transformation.type=='R'){
            object.setRotation(values.x,values.y,values.z);
        }else if(transformation.type=='H'){
            object.setShear(values.x,values.y,values.z);
        }
    }
    if(!transformations.empty()){
        if(pivot)object.applyTransformationsWithPivot(*pivot);
        else object.applyTransformations();
    }
}

static void addObjectWithOptionalTransformations(
    std::vector<std::shared_ptr<Object>>& objects,std::istream& input,
    std::string& pending,bool& hasPending,std::shared_ptr<Object> object){
    const std::vector<Transformation> transformations=
        readOptionalTransformations(input,pending,hasPending);
    applyTransformations(*object,transformations);
    objects.push_back(std::move(object));
}

static std::string readRequiredName(std::istream& input,const std::string& context){
    std::string name;
    while(input>>name){
        if(!name.empty()&&name[0]=='#'){
            std::string line;
            std::getline(input,line);
            continue;
        }
        return name;
    }
    throw std::runtime_error("Nome ausente apos "+context);
}

static void addCustomInstance(
    std::vector<std::shared_ptr<Object>>& objects,
    const std::vector<std::shared_ptr<Object>>& definition,
    std::istream& input,std::string& pending,bool& hasPending){
    const std::vector<Transformation> transformations=
        readOptionalTransformations(input,pending,hasPending);
    Vector3 groupPivot(0.f,0.f,0.f);
    bool hasMesh=false;
    for(const std::shared_ptr<Object>& original:definition){
        const auto mesh=std::dynamic_pointer_cast<Mesh>(original);
        if(!mesh)continue;
        const Vector3 meshMinimum(
            mesh->getMinX(),mesh->getMinY(),mesh->getMinZ());
        if(!hasMesh){
            groupPivot=meshMinimum;
            hasMesh=true;
        }else{
            groupPivot.x=std::min(groupPivot.x,meshMinimum.x);
            groupPivot.y=std::min(groupPivot.y,meshMinimum.y);
            groupPivot.z=std::min(groupPivot.z,meshMinimum.z);
        }
    }
    for(const std::shared_ptr<Object>& original:definition){
        std::shared_ptr<Object> instance=original->clone();
        applyTransformations(*instance,transformations,
                             hasMesh?&groupPivot:nullptr);
        objects.push_back(std::move(instance));
    }
}

static int objVertexIndex(const std::string& token,std::size_t vertexCount){
    const std::size_t separator=token.find('/');
    const int index=std::stoi(token.substr(0,separator));
    if(index==0)throw std::runtime_error("Indice de vertice OBJ nao pode ser zero");
    if(index>0)return index-1;
    return static_cast<int>(vertexCount)+index;
}

Scene SceneLoader::loadFromFile(const std::string&f){
    std::ifstream in(f);
    if(!in) throw std::runtime_error("Nao abriu: "+f);
    Scene s;
    const auto setCameraWindow=[&s](){
        const Vector3 window=s.janela.getJanela();
        if(!s.camera.setWindow(Vector3(0.f,0.f,0.f),window.x,window.y))
            throw std::runtime_error("Dimensoes da janela devem ser positivas.");
    };
    std::string t;
    std::string pending;
    bool hasPending=false;
    std::map<std::string,std::vector<std::shared_ptr<Object>>> customDefinitions;
    std::string activeCustom;
    std::vector<std::shared_ptr<Object>>* destination=&s.objects;
    const std::filesystem::path sceneDirectory=std::filesystem::path(f).parent_path();
    while(hasPending || in>>t){
        if(hasPending){
            t=pending;
            hasPending=false;
        }
        if(t[0] == '#'){
            std::string line;
            std::getline(in,line);
            continue;
        }

        if(t=="custom"){
            if(!activeCustom.empty())
                throw std::runtime_error("Definicoes custom nao podem ser aninhadas");
            const std::string name=readRequiredName(in,"custom");
            const auto inserted=customDefinitions.emplace(
                name,std::vector<std::shared_ptr<Object>>{});
            if(!inserted.second)
                throw std::runtime_error("Definicao custom duplicada: "+name);
            activeCustom=name;
            destination=&inserted.first->second;
        }else if(t=="endcustom"){
            if(activeCustom.empty())
                throw std::runtime_error("endcustom sem custom correspondente");
            activeCustom.clear();
            destination=&s.objects;
        }else if(activeCustom.empty()&&t=="camera"){
            auto  e=v3(in),l=v3(in),u=v3(in);
            float focalLength;
            if(!(in>>focalLength)||!std::isfinite(focalLength)||focalLength<=0.f){
                throw std::runtime_error("Distancia focal da camera invalida.");
            }
            s.camera=Camera(e,l,u,focalLength);
            setCameraWindow();
        }else if(activeCustom.empty()&&t=="janela"){
            auto  j=v3(in);
            s.janela = Janela(j);
            setCameraWindow();
        }else if(activeCustom.empty()&&t=="cameraWindow"){
            const Vector3 center=v3(in);
            float width,height;
            if(!(in>>width>>height)||
               !s.camera.setWindow(center,width,height)){
                throw std::runtime_error("Janela da camera invalida.");
            }
        }else if(activeCustom.empty()&&t=="ambient"){
            s.ambientLight=col(in);
        }else if(activeCustom.empty()&&t=="background"){
            s.background=col(in);
        }else if(activeCustom.empty()&&t=="light"){
            std::string lightType;
            if(!(in>>lightType))
                throw std::runtime_error("Tipo ou posicao ausente apos light.");
            if(lightType=="point"){
                auto p=readLightVector(in,"posicao");
                auto c=readLightIntensity(in);
                s.lights.emplace_back(p,c);
            }else if(lightType=="spot"){
                auto p=readLightVector(in,"posicao");
                auto direction=readLightVector(in,"direcao");
                float theta;
                if(!(in>>theta))
                    throw std::runtime_error("Theta ausente na luz Spot.");
                auto c=readLightIntensity(in);
                s.lights.push_back(Light::spot(p,direction,theta,c));
            }else if(lightType=="directional"){
                auto direction=readLightVector(in,"direcao");
                auto c=readLightIntensity(in);
                s.lights.push_back(Light::directional(direction,c));
            }else{
                const float x=parseLightCoordinate(lightType);
                float y,z;
                if(!(in>>y>>z)||!std::isfinite(y)||!std::isfinite(z))
                    throw std::runtime_error("Posicao incompleta na luz pontual.");
                auto c=readLightIntensity(in);
                s.lights.emplace_back(Vector3(x,y,z),c);
            }
        }else if(t=="sphere"){
            auto c=v3(in);
            float r;
            in>>r;
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            addObjectWithOptionalTransformations(
                *destination,in,pending,hasPending,
                std::make_shared<Sphere>(c,r,Material(ka,kd,ks,n)));
        }else if(t=="cylinder"){
            auto baseCenter=v3(in);
            auto direction=v3(in);
            float radius,height;
            in>>radius>>height;
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            const bool hasCaps=optionalBoolean(in,pending,hasPending,true);
            addObjectWithOptionalTransformations(
                *destination,in,pending,hasPending,
                std::make_shared<Cylinder>(baseCenter,direction,radius,height,Material(ka,kd,ks,n),hasCaps));
        }else if(t=="cone"){
            auto baseCenter=v3(in);
            auto direction=v3(in);
            float radius,height;
            in>>radius>>height;
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            const bool hasBase=optionalBoolean(in,pending,hasPending,true);
            addObjectWithOptionalTransformations(
                *destination,in,pending,hasPending,
                std::make_shared<Cone>(baseCenter,direction,radius,height,Material(ka,kd,ks,n),hasBase));
        }else if(t=="cube"){
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            addObjectWithOptionalTransformations(
                *destination,in,pending,hasPending,makeUnitCubeMesh(Material(ka,kd,ks,n)));
        }else if(t=="mesh"){
            std::vector<MeshVertex> vertices;
            std::vector<MeshFace> faces;
            std::string meshToken;
            while(in>>meshToken){
                if(meshToken[0]=='#'){
                    std::string line;
                    std::getline(in,line);
                    continue;
                }
                if(meshToken=="endmesh")break;
                if(meshToken=="v"){
                    vertices.push_back({static_cast<int>(vertices.size()),v3(in)});
                }else if(meshToken=="f"){
                    std::string first,second,third;
                    if(!(in>>first>>second>>third))
                        throw std::runtime_error("Face de mesh deve ter tres vertices");
                    faces.push_back({static_cast<int>(faces.size()),{
                        objVertexIndex(first,vertices.size()),
                        objVertexIndex(second,vertices.size()),
                        objVertexIndex(third,vertices.size())}});
                }else{
                    throw std::runtime_error("Token desconhecido dentro da mesh: "+meshToken);
                }
            }
            if(meshToken!="endmesh")throw std::runtime_error("Mesh sem endmesh");
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            addObjectWithOptionalTransformations(
                *destination,in,pending,hasPending,
                std::make_shared<Mesh>(std::move(vertices),std::move(faces),Material(ka,kd,ks,n)));
        }else if(t=="plane"){
            auto point=v3(in);
            auto normal=v3(in);
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            std::string next;
            std::vector<PlaneTextureLayer> textures;
            while(true){
                if(hasPending){
                    next=pending;
                    hasPending=false;
                }else if(!(in>>next)){
                    break;
                }

                if(!next.empty()&&next[0]=='#'){
                    std::string comment;
                    std::getline(in,comment);
                    continue;
                }

                if(next=="texture"){
                    PlaneTextureLayer layer;
                    if(!(in>>layer.path))
                        throw std::runtime_error("Caminho da textura ausente no plano.");
                    const std::filesystem::path relativePath=sceneDirectory/layer.path;
                    const std::filesystem::path projectPath=
                        sceneDirectory.parent_path()/layer.path;
                    const std::filesystem::path resolvedPath=
                        std::filesystem::exists(relativePath)?relativePath:projectPath;
                    layer.texture=TextureLoader::load(resolvedPath.string());

                    std::string optionalPatchSize;
                    if(in>>optionalPatchSize){
                        std::size_t parsedLength=0;
                        try{
                            const float parsedSize=std::stof(optionalPatchSize,&parsedLength);
                            if(parsedLength==optionalPatchSize.size()){
                                if(!std::isfinite(parsedSize)||parsedSize<=0.f)
                                    throw std::runtime_error(
                                        "O tamanho do patch da textura deve ser positivo.");
                                layer.patchSize=parsedSize;
                            }else{
                                pending=optionalPatchSize;
                                hasPending=true;
                            }
                        }catch(const std::invalid_argument&){
                            pending=optionalPatchSize;
                            hasPending=true;
                        }catch(const std::out_of_range&){
                            throw std::runtime_error(
                                "Tamanho do patch da textura fora do intervalo permitido.");
                        }
                    }
                    textures.push_back(std::move(layer));
                }else if(next=="textureRegion"){
                    if(textures.empty())
                        throw std::runtime_error(
                            "A regiao da textura deve vir depois de uma textura no plano.");
                    PlaneTextureLayer& layer=textures.back();
                    if(layer.hasRegion)
                        throw std::runtime_error(
                            "Uma textura do plano nao pode ter mais de uma regiao.");
                    std::string axis;
                    std::string boundary;
                    if(!(in>>axis>>boundary))
                        throw std::runtime_error(
                            "A regiao da textura deve informar eixo e limite.");
                    if(axis!="x"&&axis!="y"&&axis!="z")
                        throw std::runtime_error(
                            "O eixo da regiao da textura deve ser x, y ou z.");
                    std::size_t parsedLength=0;
                    try{
                        layer.regionBoundary=std::stof(boundary,&parsedLength);
                    }catch(const std::invalid_argument&){
                        throw std::runtime_error(
                            "O limite da regiao da textura deve ser numerico.");
                    }catch(const std::out_of_range&){
                        throw std::runtime_error(
                            "O limite da regiao da textura esta fora do intervalo permitido.");
                    }
                    if(parsedLength!=boundary.size()||
                       !std::isfinite(layer.regionBoundary))
                        throw std::runtime_error(
                            "O limite da regiao da textura deve ser numerico e finito.");
                    layer.hasRegion=true;
                    layer.regionAxis=axis[0];
                    std::string direction;
                    if(in>>direction){
                        if(direction=="below"){
                            layer.below=true;
                        }else{
                            pending=direction;
                            hasPending=true;
                        }
                    }
                }else{
                    pending=next;
                    hasPending=true;
                    break;
                }
            }
            addObjectWithOptionalTransformations(
                *destination,in,pending,hasPending,
                std::make_shared<Plane>(
                    point,normal,Material(ka,kd,ks,n),std::move(textures)));
        }else{
            const auto custom=customDefinitions.find(t);
            if(custom!=customDefinitions.end()){
                addCustomInstance(
                    *destination,custom->second,in,pending,hasPending);
            }else{
                throw std::runtime_error("Token desconhecido: "+t);
            }
        }
    }
    if(!activeCustom.empty())
        throw std::runtime_error("Definicao custom sem endcustom: "+activeCustom);
    return s;
}
