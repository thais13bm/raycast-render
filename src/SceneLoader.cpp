#include "SceneLoader.h"
#include "Cone.h"
#include "Cylinder.h"
#include "Mesh.h"
#include "Plane.h"
#include "Sphere.h"
#include "Texture.h"
#include <fstream>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <utility>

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

static bool optionalBoolean(std::istream& input,std::string& pending,bool& hasPending,bool defaultValue){
    std::string token;
    if(!(input>>token))return defaultValue;
    if(token=="1"||token=="true")return true;
    if(token=="0"||token=="false")return false;
    pending=token;
    hasPending=true;
    return defaultValue;
}

static void addObjectWithOptionalTransformations(
    Scene& scene,std::istream& input,std::string& pending,bool& hasPending,
    std::shared_ptr<Object> object){
    bool hasTransformations=false;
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

        float x,y,z;
        if(token=="T"){
            if(!(input>>x>>y>>z))
                throw std::runtime_error("Transformacao T deve ter tres valores");
            object->setTranslation(x,y,z);
        }else if(token=="S"){
            if(!(input>>x>>y>>z))
                throw std::runtime_error("Transformacao S deve ter tres valores");
            object->setScale(x,y,z);
        }else if(token=="R"){
            if(!(input>>x>>y>>z))
                throw std::runtime_error("Transformacao R deve ter tres valores");
            object->setRotation(x,y,z);
        }else if(token=="H"){
            if(!(input>>x>>y>>z))
                throw std::runtime_error("Transformacao H deve ter tres valores");
            object->setShear(x,y,z);
        }else{
            pending=token;
            hasPending=true;
            break;
        }
        hasTransformations=true;
    }

    if(hasTransformations)object->applyTransformations();
    scene.objects.push_back(std::move(object));
}

static int objVertexIndex(const std::string& token,std::size_t vertexCount){
    const std::size_t separator=token.find('/');
    const int index=std::stoi(token.substr(0,separator));
    if(index==0)throw std::runtime_error("Indice de vertice OBJ nao pode ser zero");
    if(index>0)return index-1;
    return static_cast<int>(vertexCount)+index;
}

static std::shared_ptr<Mesh> makeUnitCube(const Material& material){
    std::vector<MeshVertex> vertices{
        {0,{0.0f,0.0f,0.0f}},
        {1,{1.0f,0.0f,0.0f}},
        {2,{1.0f,0.0f,1.0f}},
        {3,{0.0f,0.0f,1.0f}},
        {4,{0.0f,1.0f,0.0f}},
        {5,{1.0f,1.0f,0.0f}},
        {6,{1.0f,1.0f,1.0f}},
        {7,{0.0f,1.0f,1.0f}}
    };
    std::vector<MeshFace> faces{
        {0,{0,1,2}},
        {1,{0,2,3}},
        {2,{4,6,5}},
        {3,{4,7,6}},
        {4,{0,5,1}},
        {5,{0,4,5}},
        {6,{1,6,2}},
        {7,{1,5,6}},
        {8,{2,7,3}},
        {9,{2,6,7}},
        {10,{3,4,0}},
        {11,{3,7,4}}
    };
    return std::make_shared<Mesh>(std::move(vertices),std::move(faces),material);
}

Scene SceneLoader::loadFromFile(const std::string&f){
    std::ifstream in(f);
    if(!in) throw std::runtime_error("Nao abriu: "+f);
    Scene s;
    std::string t;
    std::string pending;
    bool hasPending=false;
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
        
        if(t=="camera"){
            auto  e=v3(in),l=v3(in),u=v3(in);
            float fov;
            in>>fov;
            s.camera = Camera(e,l,u,fov);
        }
        else if(t=="janela"){
            auto  j=v3(in);
            s.janela = Janela(j);
        }
        else if (t=="ambient")    s.ambientLight = col(in);
        else if (t=="background") s.background   = col(in);
        else if (t=="light"){
            auto p=v3(in);
            auto c=col(in);
            s.lights.emplace_back(p,c);
        }else if (t=="sphere"){
            auto c=v3(in);
            float r;
            in>>r;
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            addObjectWithOptionalTransformations(
                s,in,pending,hasPending,
                std::make_shared<Sphere>(c,r,Material(ka,kd,ks,n)));
        }else if (t=="cylinder"){
            auto baseCenter=v3(in);
            auto direction=v3(in);
            float radius,height;
            in>>radius>>height;
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            const bool hasCaps=optionalBoolean(in,pending,hasPending,true);
            addObjectWithOptionalTransformations(
                s,in,pending,hasPending,
                std::make_shared<Cylinder>(baseCenter,direction,radius,height,Material(ka,kd,ks,n),hasCaps));
        }else if (t=="cone"){
            auto baseCenter=v3(in);
            auto direction=v3(in);
            float radius,height;
            in>>radius>>height;
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            const bool hasBase=optionalBoolean(in,pending,hasPending,true);
            addObjectWithOptionalTransformations(
                s,in,pending,hasPending,
                std::make_shared<Cone>(baseCenter,direction,radius,height,Material(ka,kd,ks,n),hasBase));
        }else if(t=="cube"){
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            addObjectWithOptionalTransformations(
                s,in,pending,hasPending,makeUnitCube(Material(ka,kd,ks,n)));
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
                s,in,pending,hasPending,
                std::make_shared<Mesh>(std::move(vertices),std::move(faces),Material(ka,kd,ks,n)));
        }else if (t=="plane"){
            auto point=v3(in);
            auto normal=v3(in);
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            std::string next;
            TextureMatrix texture;
            if(in>>next){
                if(next=="texture"){
                    std::string texturePath;
                    in>>texturePath;
                    const std::filesystem::path relativePath=sceneDirectory/texturePath;
                    const std::filesystem::path projectPath=sceneDirectory.parent_path()/texturePath;
                    const std::filesystem::path resolvedPath=
                        std::filesystem::exists(relativePath)?relativePath:projectPath;
                    texture=TextureLoader::load(resolvedPath.string());
                }else{
                    pending=next;
                    hasPending=true;
                }
            }
            addObjectWithOptionalTransformations(
                s,in,pending,hasPending,
                std::make_shared<Plane>(point,normal,Material(ka,kd,ks,n),texture));
        }else throw std::runtime_error("Token desconhecido: "+t);}return s;}
