#define GL_SILENCE_DEPRECATION

#include "Display.h"

#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl2.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace{
constexpr float displayScale=1.4f;
constexpr float toolbarHeight=40.f;
constexpr float interfaceScale=1.6f;
constexpr float sidePanelWidth=530.f;

void handleWindowClose(GLFWwindow* window){
    bool* closeRequested=static_cast<bool*>(glfwGetWindowUserPointer(window));
    if(closeRequested)*closeRequested=true;
    glfwSetWindowShouldClose(window,GLFW_FALSE);
}

void vectorControls(const char* label,float values[3]){
    constexpr char axes[]={'x','y','z'};
    ImGui::TextUnformatted(label);
    for(int index=0;index<3;++index){
        ImGui::PushID(label);
        ImGui::PushID(index);
        ImGui::Text("%c:",axes[index]);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-82.f);
        ImGui::InputFloat("##value",&values[index],0.f,0.f,"%.3f");
        ImGui::SameLine();
        if(ImGui::Button("-"))values[index]-=0.1f;
        ImGui::SameLine();
        if(ImGui::Button("+"))values[index]+=0.1f;
        ImGui::PopID();
        ImGui::PopID();
    }
}

std::string vectorText(const Vector3& value){
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(5)
       <<"("<<value.x<<", "<<value.y<<", "<<value.z<<")";
    return out.str();
}

std::string colorText(const Color& value){
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(5)
       <<"("<<value.r<<", "<<value.g<<", "<<value.b<<")";
    return out.str();
}

void sectionHeading(const char* label,const ImVec4& color){
    ImGui::PushStyleColor(ImGuiCol_Text,color);
    ImGui::PushFont(nullptr,ImGui::GetStyle().FontSizeBase*1.25f);
    ImGui::SeparatorText(label);
    ImGui::PopFont();
    ImGui::PopStyleColor();
}

void showHitDetails(const HitRecord& hit){
    ImGui::Text("t = %.7g",hit.t);
    ImGui::Text("P(t) = %s",vectorText(hit.point).c_str());
    ImGui::Text("Normal = %s",vectorText(hit.normal).c_str());
    ImGui::Text("P0 + t * D = %s",vectorText(hit.point).c_str());
    ImGui::Text("Coordenadas de textura (u, v) = (%.6g, %.6g)",hit.u,hit.v);
}

void showPhongDetails(const Renderer::PhongTrace& trace){
    sectionHeading("Material e vetores",ImVec4(0.45f,0.78f,1.f,1.f));
    ImGui::Text("Material: Ka = %s, Kd = %s, Ks = %s, shininess = %.5g",
                colorText(trace.ka).c_str(),colorText(trace.kd).c_str(),
                colorText(trace.ks).c_str(),trace.shininess);
    ImGui::Text("Albedo usado = %s (%s)",colorText(trace.albedo).c_str(),
                trace.hasTexture?"textura":"Kd");
    ImGui::Text("Luz ambiente = %s",colorText(trace.ambientLight).c_str());
    ImGui::Text("N = %s, V = %s",vectorText(trace.normal).c_str(),vectorText(trace.view).c_str());
    ImGui::Text("Ambiente: Ka * ambiente = %s",colorText(trace.ambient).c_str());
    ImGui::Text("Epsilon do raio de sombra = %.7g",trace.epsilon);

    sectionHeading("Iluminacao direta",ImVec4(1.f,0.72f,0.35f,1.f));
    if(ImGui::TreeNode("Iluminacao direta e teste de sombra")){
        for(std::size_t index=0;index<trace.lights.size();++index){
            const auto& light=trace.lights[index];
            ImGui::PushID(static_cast<int>(index));
            const std::string label="Luz "+std::to_string(index+1)+
                (light.type==LightType::Spot&&!light.inSpotlight?" [fora do cone]":
                 !light.active?" [sem direcao]":
                 light.inShadow?" [em sombra]":" [visivel]");
            if(ImGui::TreeNode(label.c_str())){
                const char* typeName=light.type==LightType::Point?"Point":
                    light.type==LightType::Spot?"Spot":"Directional";
                ImGui::Text("Tipo = %s; intensidade = %s",
                            typeName,colorText(light.intensity).c_str());
                if(light.position){
                    ImGui::Text("Posicao da luz = %s",
                                vectorText(*light.position).c_str());
                }
                if(light.lightDirection){
                    ImGui::Text("Direcao da luz = %s",
                                vectorText(*light.lightDirection).c_str());
                }
                if(light.theta){
                    ImGui::Text("Theta do cone = %.7g graus; atenuacao = %.7g",
                                *light.theta,light.attenuation);
                }
                ImGui::Text("Vetor em direcao a luz = %s; distancia = %.7g",
                            vectorText(light.toLight).c_str(),light.distance);
                ImGui::Text("Raio de sombra: origem = %s; direcao L = %s",
                            vectorText(light.shadowRay.origin).c_str(),vectorText(light.shadowRay.direction).c_str());
                if(light.type==LightType::Directional){
                    ImGui::Text("Intervalo de teste: tMin = epsilon = %.7g; tMax = infinito",
                                trace.epsilon);
                }else{
                    ImGui::Text("Intervalo de teste: tMin = epsilon = %.7g; tMax = distancia - epsilon = %.7g",
                                trace.epsilon,light.distance-trace.epsilon);
                }

                if(ImGui::TreeNode("Interseccoes do raio de sombra")){
                    for(const auto& step:light.shadowSteps){
                        ImGui::PushID(static_cast<int>(step.objectIndex));
                        const std::string objectLabel="Objeto "+std::to_string(step.objectIndex+1)+
                            ": "+step.objectDescription;
                        if(ImGui::TreeNode(objectLabel.c_str())){
                            ImGui::Text("tMin = %.7g, tMax = %.7g",step.tMin,step.tMax);
                            if(!step.intersects){
                                ImGui::Text("Sem interseccao valida no segmento ate a luz.");
                            }else if(step.ignoredSource){
                                ImGui::Text("Atingiu a propria superficie de origem; ignorada.");
                                showHitDetails(step.hit);
                            }else{
                                ImGui::Text("Bloqueador da luz.");
                                showHitDetails(step.hit);
                            }
                            if(ImGui::TreeNode("Calculos internos da primitiva")){
                                for(const auto& detail:step.calculationDetails){
                                    ImGui::TextWrapped("%s",detail.c_str());
                                }
                                ImGui::TreePop();
                            }
                            ImGui::TreePop();
                        }
                        ImGui::PopID();
                    }
                    ImGui::TreePop();
                }
                if(light.type==LightType::Spot&&!light.inSpotlight){
                    ImGui::Text("O ponto esta fora do cone da luz Spot.");
                    ImGui::Text("Contribuicao direta: difusa = (0, 0, 0), especular = (0, 0, 0)");
                }else if(!light.active){
                    ImGui::Text("A posicao da luz coincide com o ponto sombreado.");
                    ImGui::Text("Contribuicao direta: difusa = (0, 0, 0), especular = (0, 0, 0)");
                }else if(light.inShadow){
                    ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),
                                       "Resultado do teste de sombra: BLOQUEADO");
                    ImGui::Text("Contribuicao direta: difusa = (0, 0, 0), especular = (0, 0, 0)");
                }else{
                    ImGui::TextColored(ImVec4(0.40f,0.88f,0.58f,1.f),
                                       "Resultado do teste de sombra: SEM BLOQUEIO");
                    ImGui::Separator();
                    ImGui::Text("Difusa: N dot L = %.7g; max(0, N dot L) = %.7g",
                                light.normalDotLight,light.diffuseFactor);
                    ImGui::Text("Kd/albedo * intensidade * atenuacao * fator difuso = %s",
                                colorText(light.diffuse).c_str());
                    ImGui::Text("R = normalize(2 * (N dot L) * N - L) = %s",
                                vectorText(light.reflection).c_str());
                    ImGui::Text("max(0, R dot V) = %.7g; fator especular = pow(valor, shininess) = %.7g",
                                light.reflectionDotView,light.specularFactor);
                    ImGui::Text("Ks * intensidade * atenuacao * fator especular = %s",
                                colorText(light.specular).c_str());
                    ImGui::Text("Contribuicao da luz = difusa + especular = %s",
                                colorText(light.contribution).c_str());
                }
                ImGui::TreePop();
            }
            ImGui::PopID();
        }
        ImGui::TreePop();
    }
    ImGui::Text("Soma antes do clamp = %s",colorText(trace.accumulated).c_str());
    ImGui::Text("Cor final clamp[0,1] = %s",colorText(trace.result).c_str());
}
}

void Display::show(Framebuffer& framebuffer,const Callbacks& callbacks,
                   const char* title,int displayWidth,int displayHeight)
{
    if(!glfwInit()){
        throw std::runtime_error("Could not initialize GLFW.");
    }

    glfwWindowHint(GLFW_RESIZABLE,GLFW_FALSE);
    const int windowWidth=static_cast<int>(displayWidth*displayScale+sidePanelWidth);
    const int windowHeight=static_cast<int>(displayHeight*displayScale+toolbarHeight);
    Framebuffer previewFramebuffer(
        std::max(1.0f, framebuffer.width()/5.0f),
        std::max(1.0f, framebuffer.height()/5.0f));
    GLFWwindow* window=glfwCreateWindow(windowWidth,windowHeight,title,nullptr,nullptr);
    if(window==nullptr){
        glfwTerminate();
        throw std::runtime_error("Could not create GLFW window.");
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    int windowFramebufferWidth;
    int windowFramebufferHeight;
    int logicalWindowWidth;
    int logicalWindowHeight;
    glfwGetFramebufferSize(window,&windowFramebufferWidth,&windowFramebufferHeight);
    glfwGetWindowSize(window,&logicalWindowWidth,&logicalWindowHeight);
    glViewport(0,0,windowFramebufferWidth,windowFramebufferHeight);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glClearColor(0.f,0.f,0.f,1.f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0,windowFramebufferWidth,windowFramebufferHeight,0.0,-1.0,1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui::GetIO().FontGlobalScale=interfaceScale;
    ImGui::GetStyle().ScaleAllSizes(interfaceScale);
    ImGui::GetStyle().FrameRounding=6.f;
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg]=ImVec4(0.055f,0.075f,0.11f,0.98f);
    ImGui::GetStyle().Colors[ImGuiCol_ChildBg]=ImVec4(0.035f,0.05f,0.08f,0.72f);
    ImGui::GetStyle().Colors[ImGuiCol_FrameBg]=ImVec4(0.11f,0.15f,0.21f,1.f);
    ImGui::GetStyle().Colors[ImGuiCol_FrameBgHovered]=ImVec4(0.15f,0.23f,0.31f,1.f);
    ImGui::GetStyle().Colors[ImGuiCol_Button]=ImVec4(0.13f,0.32f,0.43f,1.f);
    ImGui::GetStyle().Colors[ImGuiCol_ButtonHovered]=ImVec4(0.18f,0.46f,0.59f,1.f);
    ImGui::GetStyle().Colors[ImGuiCol_Separator]=ImVec4(0.22f,0.37f,0.48f,0.8f);
    ImGui::GetStyle().Colors[ImGuiCol_Header]=ImVec4(0.12f,0.28f,0.38f,0.85f);
    ImGui::GetStyle().Colors[ImGuiCol_HeaderHovered]=ImVec4(0.16f,0.40f,0.53f,0.9f);
    if(!ImGui_ImplGlfw_InitForOpenGL(window,true)){
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        throw std::runtime_error("Could not initialize ImGui GLFW backend.");
    }
    if(!ImGui_ImplOpenGL2_Init()){
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        throw std::runtime_error("Could not initialize ImGui OpenGL2 backend.");
    }

    bool closeRequested=false;
    bool openClosePrompt=false;
    glfwSetWindowUserPointer(window,&closeRequested);
    glfwSetWindowCloseCallback(window,handleWindowClose);

    float origin[3]={0.f,0.f,0.f};
    float lookAt[3]={0.f,0.f,-1.f};
    float cameraEye[3]={0.f,0.f,0.f};
    float cameraAtPoint[3]={0.f,0.f,-1.f};
    float cameraUpPoint[3]={0.f,1.f,0.f};
    float camerafocalLength=50.f;
    float ambientLightColor[3]={0.1f,0.1f,0.1f};
    float cameraWindowXmin=-0.5f;
    float cameraWindowXmax=0.5f;
    float cameraWindowYmin=-0.5f;
    float cameraWindowYmax=0.5f;
    int cameraProjection=0;
    float cameraAlpha=45.f;
    float cameraTheta=45.f;
    Display::AddObjectType addObjectType=Display::AddObjectType::Sphere;
    float addObjectPosition[3]={0.f,0.f,0.f};
    float addObjectAxis[3]={0.f,1.f,0.f};
    float addObjectSize[3]={1.f,1.f,1.f};
    float addObjectRadius=1.f;
    float addObjectHeight=2.f;
    bool addObjectClosed=true;
    float materialKa[3]={0.1f,0.1f,0.1f};
    float materialKd[3]={0.7f,0.7f,0.7f};
    float materialKs[3]={1.f,1.f,1.f};
    float materialShininess=32.f;
    std::string addObjectError;
    bool hasTrace=false;
    bool openSave=false;
    bool openCamera=false;
    bool openLight=false;
    bool openCalculator=false;
    bool openAddObject=false;
    bool waitingForRemovalSelection=false;
    bool waitingForCopySelection=false;
    bool openRemoveConfirmation=false;
    bool openCopyDialog=false;
    bool copyCalculatorContents=false;
    bool draggingCamera=false;
    bool previewActive=false;
    bool previousLeftButtonDown=false;
    bool previousEscapeDown=false;
    double previousCursorX=0.0;
    double previousCursorY=0.0;
    float translation[3]={0.f,0.f,0.f};
    float scale[3]={1.f,1.f,1.f};
    float shear[3]={0.f,0.f,0.f};
    float rotation[3]={0.f,0.f,0.f};
    float transformMaterialKa[3]={0.1f,0.1f,0.1f};
    float transformMaterialKd[3]={0.7f,0.7f,0.7f};
    float transformMaterialKs[3]={1.f,1.f,1.f};
    float transformMaterialShininess=32.f;
    float axisStart[3]={0.f,0.f,0.f};
    float axisEnd[3]={0.f,1.f,0.f};
    float axisDegrees=0.f;
    float mirrorPoint[3]={0.f,0.f,0.f};
    float mirrorNormal[3]={0.f,1.f,0.f};
    bool useMirror=false;
    int rotationMode=0;
    bool showArbitraryAxis=true;
    std::string transformError;
    std::string materialError;
    std::string inputError;
    std::string cameraError;
    std::string lightError;
    std::string saveError;
    std::string removeError;
    std::string copyError;
    float copyTranslation[3]={0.f,0.f,0.f};
    char savePath[1024]={};
    std::snprintf(savePath,sizeof(savePath),"%s",callbacks.defaultSavePath.c_str());
    Renderer::IntersectionTrace trace;

    while(!glfwWindowShouldClose(window)){
        if(closeRequested){
            closeRequested=false;
            openClosePrompt=true;
            saveError.clear();
        }
        glfwGetFramebufferSize(window,&windowFramebufferWidth,&windowFramebufferHeight);
        glfwGetWindowSize(window,&logicalWindowWidth,&logicalWindowHeight);
        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        double cursorX=0.0;
        double cursorY=0.0;
        glfwGetCursorPos(window,&cursorX,&cursorY);
        const bool rightButtonDown=glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
        const bool leftButtonDown=glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
        const float imageLogicalWidth=logicalWindowWidth-sidePanelWidth;
        const bool cursorOverImage=cursorX>=0.0&&cursorX<imageLogicalWidth&&
            cursorY>=toolbarHeight&&cursorY<logicalWindowHeight;
        // quando o mouse foi capturado pela GUI
        const bool mouseCaptured=ImGui::GetIO().WantCaptureMouse;

        // parte do picking
        // botao esquerdo pressionado e ja soltou o botao esquerdo, sem arrastar a camera, cursor sobre a imagem e mouse nao capturado
        if(leftButtonDown&&!previousLeftButtonDown&&!rightButtonDown&&
           cursorOverImage&&!mouseCaptured){
            const int pixelX=static_cast<int>(
                cursorX*framebuffer.width()/imageLogicalWidth);
            const int pixelY=static_cast<int>(
                (cursorY-toolbarHeight)*framebuffer.height()/
                (logicalWindowHeight-toolbarHeight));
            callbacks.pickObject(pixelX,pixelY,framebuffer.width(),framebuffer.height());
            if(waitingForRemovalSelection&&callbacks.hasSelection()){
                waitingForRemovalSelection=false;
                removeError.clear();
                openRemoveConfirmation=true;
            }else if(waitingForCopySelection&&callbacks.hasSelection()){
                waitingForCopySelection=false;
                copyError.clear();
                copyTranslation[0]=copyTranslation[1]=copyTranslation[2]=0.f;
                openCopyDialog=true;
            }
            std::fill_n(translation,3,0.f);
            std::fill_n(scale,3,1.f);
            std::fill_n(rotation,3,0.f);
            axisDegrees=0.f;
            useMirror=false;
            transformError.clear();
            callbacks.render(framebuffer);
            previewActive=false;
        }
        previousLeftButtonDown=leftButtonDown;

        // soltou o botão direito do mouse
        if(!rightButtonDown){
            if(draggingCamera&&previewActive){
                callbacks.render(framebuffer);
                previewActive=false;
            }
            draggingCamera=false;
        }
        // botao direito pressionado
        else if(!draggingCamera){
            // começou a arrastar a camera
            if(cursorOverImage&&!mouseCaptured){
                draggingCamera=true;
                previousCursorX=cursorX;
                previousCursorY=cursorY;
            }
        }
        // continua arrastando a camera
        else if(cursorOverImage&&!mouseCaptured){
            const double deltaX=cursorX-previousCursorX;
            const double deltaY=cursorY-previousCursorY;
            if(deltaX!=0.0||deltaY!=0.0){
                constexpr float radiansPerPixel=0.005f;
                callbacks.orbitCamera(static_cast<float>(deltaX*radiansPerPixel),
                                      static_cast<float>(deltaY*radiansPerPixel),
                                      previewFramebuffer);
                // modo preview, menor resolucao
                previewActive=true;
            }
            previousCursorX=cursorX;
            previousCursorY=cursorY;
        }else{
            previousCursorX=cursorX;
            previousCursorY=cursorY;
        }

        Framebuffer& displayedFramebuffer=previewActive?previewFramebuffer:framebuffer;
        glViewport(0,0,windowFramebufferWidth,windowFramebufferHeight);
        glClear(GL_COLOR_BUFFER_BIT);

        const float framebufferScaleY=static_cast<float>(windowFramebufferHeight)/logicalWindowHeight;
        const float imageWidth=imageLogicalWidth*
            static_cast<float>(windowFramebufferWidth)/logicalWindowWidth;
        const float scaleX=imageWidth/displayedFramebuffer.width();
        const float imageHeight=windowFramebufferHeight-toolbarHeight*framebufferScaleY;
        const float scaleY=imageHeight/displayedFramebuffer.height();
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0,windowFramebufferWidth,windowFramebufferHeight,0.0,-1.0,1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glRasterPos2i(0,static_cast<int>(toolbarHeight*framebufferScaleY));
        glPixelZoom(scaleX,-scaleY);
        glDrawPixels(displayedFramebuffer.width(),displayedFramebuffer.height(),GL_RGB,GL_UNSIGNED_BYTE,
                     displayedFramebuffer.data());
        glPixelZoom(1.f,1.f);

        if(ImGui::BeginMainMenuBar()){
            if(ImGui::BeginMenu("ADICIONAR")){
                bool selectedType=false;
                if(ImGui::MenuItem("Esfera")){
                    addObjectType=Display::AddObjectType::Sphere;
                    selectedType=true;
                }
                if(ImGui::MenuItem("Cilindro")){
                    addObjectType=Display::AddObjectType::Cylinder;
                    selectedType=true;
                }
                if(ImGui::MenuItem("Cone")){
                    addObjectType=Display::AddObjectType::Cone;
                    selectedType=true;
                }
                if(ImGui::MenuItem("Mesh (cubo)")){
                    addObjectType=Display::AddObjectType::Mesh;
                    selectedType=true;
                }
                if(selectedType){
                    std::fill_n(addObjectPosition,3,0.f);
                    addObjectAxis[0]=0.f;
                    addObjectAxis[1]=1.f;
                    addObjectAxis[2]=0.f;
                    std::fill_n(addObjectSize,3,1.f);
                    addObjectRadius=1.f;
                    addObjectHeight=2.f;
                    addObjectClosed=true;
                    materialKa[0]=materialKa[1]=materialKa[2]=0.1f;
                    materialKd[0]=materialKd[1]=materialKd[2]=0.7f;
                    materialKs[0]=materialKs[1]=materialKs[2]=1.f;
                    materialShininess=32.f;
                    addObjectError.clear();
                    openAddObject=true;
                }
                ImGui::EndMenu();
            }
            ImGui::SameLine();
            if(ImGui::Button("REMOVER")){
                removeError.clear();
                waitingForCopySelection=false;
                if(callbacks.hasSelection()){
                    waitingForRemovalSelection=false;
                    openRemoveConfirmation=true;
                }else{
                    waitingForRemovalSelection=true;
                }
            }
            ImGui::SameLine();
            if(ImGui::Button("COPIAR")){
                copyError.clear();
                waitingForRemovalSelection=false;
                if(callbacks.hasSelection()){
                    waitingForCopySelection=false;
                    copyTranslation[0]=copyTranslation[1]=copyTranslation[2]=0.f;
                    openCopyDialog=true;
                }else{
                    waitingForCopySelection=true;
                }
            }
            if(waitingForRemovalSelection||waitingForCopySelection){
                ImGui::SameLine();
                ImGui::TextUnformatted("Clique em um objeto da cena");
            }
            if(ImGui::Button("SALVAR")){
                saveError.clear();
                openSave=true;
            }
            if(ImGui::BeginMenu("CONFIG")){
                if(ImGui::MenuItem("CAMERA")){
                    const CameraPose pose=callbacks.cameraPose();
                    cameraEye[0]=pose.eye.x;
                    cameraEye[1]=pose.eye.y;
                    cameraEye[2]=pose.eye.z;
                    cameraAtPoint[0]=pose.atPoint.x;
                    cameraAtPoint[1]=pose.atPoint.y;
                    cameraAtPoint[2]=pose.atPoint.z;
                    cameraUpPoint[0]=pose.upPoint.x;
                    cameraUpPoint[1]=pose.upPoint.y;
                    cameraUpPoint[2]=pose.upPoint.z;
                    camerafocalLength=pose.focalLength;
                    cameraWindowXmin=pose.windowCenter.x-pose.windowWidth*0.5f;
                    cameraWindowXmax=pose.windowCenter.x+pose.windowWidth*0.5f;
                    cameraWindowYmin=pose.windowCenter.y-pose.windowHeight*0.5f;
                    cameraWindowYmax=pose.windowCenter.y+pose.windowHeight*0.5f;
                    cameraProjection=pose.projection==Camera::Projection::Parallel?1:0;
                    cameraAlpha=pose.alpha;
                    cameraTheta=pose.theta;
                    cameraError.clear();
                    openCamera=true;
                }
                if(ImGui::MenuItem("LIGHT")){
                    const Color ambient=callbacks.ambientLight();
                    ambientLightColor[0]=ambient.r;
                    ambientLightColor[1]=ambient.g;
                    ambientLightColor[2]=ambient.b;
                    lightError.clear();
                    openLight=true;
                }
                ImGui::EndMenu();
            }
            if(ImGui::Button("RAYCAST")){
                openCalculator=true;
            }
            ImGui::EndMainMenuBar();
        }
        if(openAddObject){
            ImGui::OpenPopup("Adicionar objeto");
            openAddObject=false;
        }
        if(openSave){
            ImGui::OpenPopup("Salvar cena");
            openSave=false;
        }
        if(openCamera){
            ImGui::OpenPopup("Camera");
            openCamera=false;
        }
        if(openLight){
            ImGui::OpenPopup("Luz ambiente");
            openLight=false;
        }
        if(openCalculator){
            ImGui::OpenPopup("Calculadora de interseccao");
            openCalculator=false;
        }
        if(openClosePrompt){
            ImGui::OpenPopup("Salvar antes de sair?");
            openClosePrompt=false;
        }
        if(openRemoveConfirmation){
            ImGui::OpenPopup("Confirmar remocao");
            openRemoveConfirmation=false;
        }
        if(openCopyDialog){
            ImGui::OpenPopup("Copiar objeto");
            openCopyDialog=false;
        }

        ImGui::SetNextWindowSize(ImVec2(620.f,0.f),ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal("Adicionar objeto",nullptr,ImGuiWindowFlags_NoSavedSettings)){
            if(addObjectType==Display::AddObjectType::Sphere){
                ImGui::InputFloat3("Centro",addObjectPosition,"%.3f");
                ImGui::InputFloat("Raio",&addObjectRadius,0.1f,1.f,"%.3f");
            }else if(addObjectType==Display::AddObjectType::Cylinder||
                     addObjectType==Display::AddObjectType::Cone){
                ImGui::InputFloat3("Centro da base",addObjectPosition,"%.3f");
                ImGui::InputFloat3("Eixo",addObjectAxis,"%.3f");
                ImGui::InputFloat("Raio",&addObjectRadius,0.1f,1.f,"%.3f");
                ImGui::InputFloat("Altura",&addObjectHeight,0.1f,1.f,"%.3f");
                ImGui::Checkbox(addObjectType==Display::AddObjectType::Cylinder?
                                    "Incluir tampas":"Incluir base",
                                &addObjectClosed);
            }else{
                ImGui::InputFloat3("Posicao",addObjectPosition,"%.3f");
                ImGui::InputFloat3("Dimensoes",addObjectSize,"%.3f");
            }

            ImGui::SeparatorText("Material");
            ImGui::InputFloat3("Ka-ambiente",materialKa,"%.3f");
            ImGui::InputFloat3("Kd-difuso",materialKd,"%.3f");
            ImGui::InputFloat3("Ks-especular",materialKs,"%.3f");
            ImGui::InputFloat("Shininess",&materialShininess,1.f,5.f,"%.2f");
            if(!addObjectError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   addObjectError.c_str());
            }
            if(ImGui::Button("ADICIONAR")){
                const Display::AddObjectRequest request{
                    addObjectType,
                    Vector3(addObjectPosition[0],addObjectPosition[1],addObjectPosition[2]),
                    Vector3(addObjectAxis[0],addObjectAxis[1],addObjectAxis[2]),
                    Vector3(addObjectSize[0],addObjectSize[1],addObjectSize[2]),
                    addObjectRadius,
                    addObjectHeight,
                    addObjectClosed,
                    Material(
                        Color(materialKa[0],materialKa[1],materialKa[2]),
                        Color(materialKd[0],materialKd[1],materialKd[2]),
                        Color(materialKs[0],materialKs[1],materialKs[2]),
                        materialShininess)
                };
                addObjectError=callbacks.addObject(request);
                if(addObjectError.empty()){
                    callbacks.render(framebuffer);
                    previewActive=false;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if(ImGui::Button("CANCELAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowSize(ImVec2(300.f,0.f),ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal(
               "Luz ambiente",nullptr,
               ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings)){
            ImGui::InputFloat("R",&ambientLightColor[0],0.1f,1.f,"%.3f");
            ImGui::InputFloat("G",&ambientLightColor[1],0.1f,1.f,"%.3f");
            ImGui::InputFloat("B",&ambientLightColor[2],0.1f,1.f,"%.3f");
            if(!lightError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   lightError.c_str());
            }
            if(ImGui::Button("APLICAR")){
                lightError=callbacks.setAmbientLight({
                    ambientLightColor[0],
                    ambientLightColor[1],
                    ambientLightColor[2]
                });
                if(lightError.empty()){
                    callbacks.render(framebuffer);
                    previewActive=false;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if(ImGui::Button("CANCELAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowSize(ImVec2(620.f,0.f),ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal("Confirmar remocao",nullptr,
                                  ImGuiWindowFlags_NoSavedSettings)){
            ImGui::TextWrapped("Deseja mesmo remover o objeto selecionado?");
            if(!removeError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   removeError.c_str());
            }
            if(ImGui::Button("REMOVER")){
                removeError=callbacks.removeSelectedObject();
                if(removeError.empty()){
                    callbacks.render(framebuffer);
                    previewActive=false;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if(ImGui::Button("CANCELAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowSize(ImVec2(620.f,0.f),ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal("Copiar objeto",nullptr,
                                  ImGuiWindowFlags_NoSavedSettings)){
            ImGui::TextWrapped("Informe a translacao da copia em relacao ao objeto original.");
            ImGui::InputFloat3("Translacao",copyTranslation,"%.3f");
            if(!copyError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   copyError.c_str());
            }
            if(ImGui::Button("COPIAR")){
                copyError=callbacks.copySelectedObject(
                    Vector3(copyTranslation[0],copyTranslation[1],copyTranslation[2]));
                if(copyError.empty()){
                    callbacks.render(framebuffer);
                    previewActive=false;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if(ImGui::Button("CANCELAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowSize(ImVec2(620.f,0.f),ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal("Salvar cena",nullptr,ImGuiWindowFlags_NoSavedSettings)){
            ImGui::InputText("Arquivo",savePath,sizeof(savePath));
            ImGui::TextWrapped("A extensao .txt sera adicionada automaticamente se necessario.");
            if(!saveError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   saveError.c_str());
            }
            if(ImGui::Button("SALVAR")){
                saveError=callbacks.saveScene(savePath);
                if(saveError.empty())ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if(ImGui::Button("CANCELAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowSize(ImVec2(620.f,0.f),ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal("Salvar antes de sair?",nullptr,
                                  ImGuiWindowFlags_NoSavedSettings)){
            ImGui::TextWrapped("Deseja salvar a cena antes de fechar a aplicacao?");
            ImGui::InputText("Arquivo",savePath,sizeof(savePath));
            ImGui::TextWrapped("A extensao .txt sera adicionada automaticamente se necessario.");
            if(!saveError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   saveError.c_str());
            }
            if(ImGui::Button("SALVAR")){
                saveError=callbacks.saveScene(savePath);
                if(saveError.empty()){
                    ImGui::CloseCurrentPopup();
                    glfwSetWindowShouldClose(window,GLFW_TRUE);
                }
            }
            ImGui::SameLine();
            if(ImGui::Button("SAIR SEM SALVAR")){
                ImGui::CloseCurrentPopup();
                glfwSetWindowShouldClose(window,GLFW_TRUE);
            }
            ImGui::SameLine();
            if(ImGui::Button("CANCELAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowSize(ImVec2(620.f,0.f),ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal("Camera",nullptr,ImGuiWindowFlags_NoSavedSettings)){
            ImGui::InputFloat3("Eye",cameraEye,"%.3f");
            ImGui::InputFloat3("At point",cameraAtPoint,"%.3f");
            ImGui::InputFloat3("Up point",cameraUpPoint,"%.3f");
            ImGui::InputFloat("Distancia focal",&camerafocalLength,
                              0.1f,1.f,"%.2f");
            ImGui::SeparatorText("Janela");
            ImGui::InputFloat("Xmin",&cameraWindowXmin,0.1f,1.f,"%.3f");
            ImGui::InputFloat("Xmax",&cameraWindowXmax,0.1f,1.f,"%.3f");
            ImGui::InputFloat("Ymin",&cameraWindowYmin,0.1f,1.f,"%.3f");
            ImGui::InputFloat("Ymax",&cameraWindowYmax,0.1f,1.f,"%.3f");
            ImGui::SeparatorText("PROJECOES");
            static const char* projectionOptions[]={"Perspectiva","Paralela"};
            ImGui::Combo("Tipo",&cameraProjection,projectionOptions,2);
            if(cameraProjection==1){
                ImGui::InputFloat("Alfa (graus)",&cameraAlpha,1.f,5.f,"%.1f");
                ImGui::TextWrapped(
                    "Alfa orienta o desvio dos raios no plano da janela: 0 graus segue o eixo horizontal; 90 graus, o vertical.");
                ImGui::InputFloat("Theta (graus)",&cameraTheta,1.f,5.f,"%.1f");
                ImGui::TextWrapped(
                    "Theta e a inclinacao dos raios em relacao ao plano da janela. 90 graus corresponde a projecao ortogonal; use um valor maior que 0 e ate 90.");
            }
            if(!cameraError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   cameraError.c_str());
            }
            if(ImGui::Button("APLICAR")){
                const float windowWidth=cameraWindowXmax-cameraWindowXmin;
                const float windowHeight=cameraWindowYmax-cameraWindowYmin;
                const Vector3 windowCenter(
                    (cameraWindowXmin+cameraWindowXmax)*0.5f,
                    (cameraWindowYmin+cameraWindowYmax)*0.5f,
                    0.f);
                const CameraPose pose{
                    {cameraEye[0],cameraEye[1],cameraEye[2]},
                    {cameraAtPoint[0],cameraAtPoint[1],cameraAtPoint[2]},
                    {cameraUpPoint[0],cameraUpPoint[1],cameraUpPoint[2]},
                    camerafocalLength,
                    windowCenter,
                    windowWidth,
                    windowHeight,
                    cameraProjection==1?
                        Camera::Projection::Parallel:
                        Camera::Projection::Perspective,
                    cameraAlpha,
                    cameraTheta
                };
                cameraError=callbacks.setCameraPose(pose);
                if(cameraError.empty()){
                    callbacks.render(framebuffer);
                    previewActive=false;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if(ImGui::Button("CANCELAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SetNextWindowPos(
            ImVec2(imageLogicalWidth,toolbarHeight),ImGuiCond_Always);
        ImGui::SetNextWindowSize(
            ImVec2(sidePanelWidth,logicalWindowHeight-toolbarHeight),
            ImGuiCond_Always);
        if(ImGui::Begin("Transformacoes",nullptr,
                        ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|
                        ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse|
                        ImGuiWindowFlags_NoSavedSettings)){
            sectionHeading("TRANSFORMACAO",ImVec4(0.48f,0.82f,1.f,1.f));
            const bool hasSelection=callbacks.hasSelection();
            if(!hasSelection){
                transformError.clear();
                ImGui::TextWrapped("Selecione um objeto com o botao esquerdo para transforma-lo.");
            }

            vectorControls("Deslocamento",translation);
            ImGui::Spacing();
            vectorControls("Escala",scale);
            ImGui::Spacing();
            vectorControls("Cisalhamento XYZ (graus, apenas malhas)",shear);
            ImGui::TextWrapped(
                "A escala permitida pode depender do tipo de primitiva.");
            ImGui::Spacing();
            ImGui::Checkbox("Espelhar",&useMirror);
            if(useMirror){
                vectorControls("Ponto do plano",mirrorPoint);
                vectorControls("Normal do plano",mirrorNormal);
            }
            ImGui::Spacing();
            ImGui::TextUnformatted("Rotacao");
            const char* rotationModes[]={"Eixos XYZ / Eixo local","Eixo arbitrario"};
            ImGui::SetNextItemWidth(-1.f);
            if(ImGui::Combo("##rotationMode",&rotationMode,rotationModes,2)){
                if(rotationMode==1)showArbitraryAxis=true;
            }
            if(rotationMode==0){
                vectorControls("Angulos (graus)",rotation);
            }else{
                vectorControls("Inicio do eixo",axisStart);
                vectorControls("Fim do eixo",axisEnd);
                ImGui::InputFloat("Angulo (graus)",&axisDegrees,0.f,0.f,"%.3f");
                ImGui::Checkbox("Mostrar eixo",&showArbitraryAxis);
            }

            ImGui::Spacing();
            if(!hasSelection)ImGui::BeginDisabled();
            if(ImGui::Button("APLICAR",ImVec2(-1.f,0.f))){
                const TransformRequest request{
                    {translation[0],translation[1],translation[2]},
                    {scale[0],scale[1],scale[2]},
                    {rotation[0],rotation[1],rotation[2]},
                    rotationMode==1,
                    {axisStart[0],axisStart[1],axisStart[2]},
                    {axisEnd[0],axisEnd[1],axisEnd[2]},
                    axisDegrees,
                    {shear[0],shear[1],shear[2]},
                    useMirror,
                    {mirrorPoint[0],mirrorPoint[1],mirrorPoint[2]},
                    {mirrorNormal[0],mirrorNormal[1],mirrorNormal[2]}
                };
                transformError=callbacks.applyTransform(request);
                if(transformError.empty()){
                    if(request.useArbitraryAxis)showArbitraryAxis=false;
                    useMirror=false;
                    std::fill_n(translation,3,0.f);
                    std::fill_n(scale,3,1.f);
                    std::fill_n(shear,3,0.f);
                    std::fill_n(rotation,3,0.f);
                    axisDegrees=0.f;
                    callbacks.render(framebuffer);
                    previewActive=false;
                }
            }
            if(!hasSelection)ImGui::EndDisabled();
            if(!transformError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   transformError.c_str());
            }

            ImGui::Spacing();
            sectionHeading("MATERIAL",ImVec4(1.f,0.72f,0.35f,1.f));
            ImGui::BeginDisabled(!hasSelection);
            if(ImGui::InputFloat3("Ka-ambiente",transformMaterialKa,"%.3f"))
                materialError.clear();
            if(ImGui::InputFloat3("Kd-difuso",transformMaterialKd,"%.3f"))
                materialError.clear();
            if(ImGui::InputFloat3("Ks-especular",transformMaterialKs,"%.3f"))
                materialError.clear();
            if(ImGui::InputFloat("Shininess",&transformMaterialShininess,1.f,5.f,"%.2f"))
                materialError.clear();
            if(ImGui::Button("MUDAR MATERIAL",ImVec2(-1.f,0.f))){
                materialError=callbacks.changeSelectedMaterial(
                    Color(transformMaterialKa[0],transformMaterialKa[1],
                          transformMaterialKa[2]),
                    Color(transformMaterialKd[0],transformMaterialKd[1],
                          transformMaterialKd[2]),
                    Color(transformMaterialKs[0],transformMaterialKs[1],
                          transformMaterialKs[2]),
                    transformMaterialShininess);
                if(materialError.empty()){
                    callbacks.render(framebuffer);
                    previewActive=false;
                }
            }
            ImGui::EndDisabled();
            if(!materialError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.38f,0.35f,1.f),"%s",
                                   materialError.c_str());
            }
        }
        ImGui::End();

        const ImGuiIO& io=ImGui::GetIO();
        ImGui::SetNextWindowSize(
            ImVec2(std::max(320.f,io.DisplaySize.x-24.f),std::max(280.f,io.DisplaySize.y-24.f)),
            ImGuiCond_Appearing);
        if(ImGui::BeginPopupModal("Calculadora de interseccao",nullptr,ImGuiWindowFlags_NoSavedSettings)){
            if(copyCalculatorContents){
                ImGui::LogToClipboard(99);
                copyCalculatorContents=false;
            }
            if(ImGui::Button("COPIAR")){
                copyCalculatorContents=true;
            }
            sectionHeading("CALCULADORA DE INTERSECCAO",ImVec4(0.48f,0.82f,1.f,1.f));
            ImGui::TextWrapped("Informe a origem P0 e o ponto LookAt. O raio e construido como "
                               "R(t) = P0 + t * D, com D = normalize(LookAt - P0).");
            sectionHeading("Raio de entrada",ImVec4(0.65f,0.78f,0.9f,1.f));
            ImGui::InputFloat3("P0",origin,"%.5f");
            ImGui::InputFloat3("LookAt",lookAt,"%.5f");
            if(ImGui::Button("CALCULAR INTERSECCAO")){
                const Vector3 p0(origin[0],origin[1],origin[2]);
                const Vector3 target(lookAt[0],lookAt[1],lookAt[2]);
                const Vector3 direction=target-p0;
                if(direction.length()<=1e-8f){
                    inputError="P0 e LookAt devem ser pontos diferentes.";
                    hasTrace=false;
                }else{
                    inputError.clear();
                    trace=callbacks.traceClosestHit(Ray(p0,direction));
                    hasTrace=true;
                }
            }
            if(!inputError.empty()){
                ImGui::TextColored(ImVec4(1.f,0.35f,0.3f,1.f),"%s",inputError.c_str());
            }

            if(hasTrace){
                sectionHeading("Raio calculado",ImVec4(0.45f,0.78f,1.f,1.f));
                ImGui::Text("P0 = %s",vectorText(trace.ray.origin).c_str());
                ImGui::Text("D = normalize(LookAt - P0) = %s",vectorText(trace.ray.direction).c_str());
                ImGui::Text("Comprimento de D = %.6f",trace.ray.direction.length());
                ImGui::Text("Intervalo inicial de busca: tMin = %.7g, tMax = +infinito",1e-4f);

                if(trace.found){
                    ImGui::TextColored(ImVec4(0.43f,0.9f,0.62f,1.f),
                                       "INTERSECCAO MAIS PROXIMA");
                    ImGui::TextWrapped("%s",trace.closestHit.object->debugDescription().c_str());
                    showHitDetails(trace.closestHit);
                    sectionHeading("Modelo de Phong no ponto",ImVec4(1.f,0.72f,0.35f,1.f));
                    showPhongDetails(callbacks.tracePhong(trace.ray,trace.closestHit));
                }else{
                    ImGui::TextColored(ImVec4(1.f,0.62f,0.4f,1.f),
                                       "Nenhum objeto foi intersectado pelo raio.");
                }

                sectionHeading("Etapas de interseccao",ImVec4(0.62f,0.72f,1.f,1.f));
                ImGui::Text("%zu objetos testados pelo closestHit",trace.steps.size());
                if(ImGui::BeginChild("intersection steps",ImVec2(0.f,io.DisplaySize.y*0.32f),true)){
                    for(const auto& step:trace.steps){
                        ImGui::PushID(static_cast<int>(step.objectIndex));
                        const std::string titleText=std::string("Objeto ")+
                            std::to_string(step.objectIndex+1)+": "+step.objectDescription+
                            (step.becomesClosest?"  [mais proximo ate aqui]":"");
                        if(ImGui::TreeNode(titleText.c_str())){
                            ImGui::Text("Teste: intersect(R, tMin, tMax)");
                            ImGui::Text("tMin = %.7g, tMax = %.7g",step.tMin,step.tMax);
                            ImGui::Text("Resultado: %s",step.intersects?"intersectou dentro do intervalo":"sem interseccao valida");
                            if(step.intersects){
                                showHitDetails(step.hit);
                            }
                            if(ImGui::TreeNode("Calculos internos da primitiva")){
                                for(const auto& detail:step.calculationDetails){
                                    ImGui::TextWrapped("%s",detail.c_str());
                                }
                                ImGui::TreePop();
                            }
                            if(std::isfinite(step.closestAfter)){
                                ImGui::Text("Menor t acumulado apos este teste = %.7g",step.closestAfter);
                            }else{
                                ImGui::Text("Menor t acumulado apos este teste = +infinito");
                            }
                            ImGui::TreePop();
                        }
                        ImGui::PopID();
                    }
                }
                ImGui::EndChild();
            }

            if(ImGui::Button("FECHAR")){
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        const Vector3 axisDirection=Vector3(
            axisEnd[0]-axisStart[0],
            axisEnd[1]-axisStart[1],
            axisEnd[2]-axisStart[2]);
        if(showArbitraryAxis&&rotationMode==1&&callbacks.hasSelection()&&
           axisDirection.length()>1e-8f){
            constexpr float displayAxisHalfLength=1000.f;
            const Vector3 axisCenter(axisStart[0],axisStart[1],axisStart[2]);
            const Vector3 axisOffset=axisDirection.normalized()*displayAxisHalfLength;
            Vector3 visibleAxisStart=axisCenter-axisOffset;
            Vector3 visibleAxisEnd=axisCenter+axisOffset;
            
            // projetar os pontos do eixo arbitrario para coordenadas de tela
            // valores dos pixels na tela sao armazenados em startX,startY,endX,endY
            float startX,startY,endX,endY;
            bool projected=callbacks.projectPoint(
                               visibleAxisStart,startX,startY)&&
                           callbacks.projectPoint(
                               visibleAxisEnd,endX,endY);
            if(!projected){
                visibleAxisStart=axisCenter;
                visibleAxisEnd=axisCenter+axisOffset;
                projected=callbacks.projectPoint(
                              visibleAxisStart,startX,startY)&&
                          callbacks.projectPoint(
                              visibleAxisEnd,endX,endY);
            }
            if(!projected){
                visibleAxisEnd=axisCenter-axisOffset;
                projected=callbacks.projectPoint(
                              visibleAxisStart,startX,startY)&&
                          callbacks.projectPoint(
                              visibleAxisEnd,endX,endY);
            }
            if(projected){
                glEnable(GL_SCISSOR_TEST);
                glScissor(0,0,static_cast<int>(imageWidth),
                          windowFramebufferHeight-static_cast<int>(toolbarHeight*framebufferScaleY));
                glColor3f(0.1f,1.f,0.2f);
                glLineWidth(3.f);
                glBegin(GL_LINES);
                glVertex2f(startX*imageWidth/framebuffer.width(),
                           toolbarHeight*framebufferScaleY+
                               startY*imageHeight/framebuffer.height());
                glVertex2f(endX*imageWidth/framebuffer.width(),
                           toolbarHeight*framebufferScaleY+
                               endY*imageHeight/framebuffer.height());
                glEnd();
                glLineWidth(1.f);
                glDisable(GL_SCISSOR_TEST);
            }
        }

        ImGui::Render();
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

        const bool escapeDown=glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS;
        if(escapeDown&&!previousEscapeDown&&!io.WantCaptureKeyboard){
            if(callbacks.deselectObject()){
                callbacks.render(framebuffer);
                previewActive=false;
            }else{
                closeRequested=true;
            }
        }
        previousEscapeDown=escapeDown;
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
}
