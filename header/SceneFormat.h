#pragma once

#include "Color.h"
#include "Material.h"
#include "Vector3.h"
#include <ostream>

inline void writeSceneVector(std::ostream& output,const Vector3& value){
    output<<value.x<<' '<<value.y<<' '<<value.z<<'\n';
}

inline void writeSceneColor(std::ostream& output,const Color& value){
    output<<value.r<<' '<<value.g<<' '<<value.b<<'\n';
}

inline void writeSceneMaterial(std::ostream& output,const Material& material){
    writeSceneColor(output,material.ka);
    writeSceneColor(output,material.kd);
    writeSceneColor(output,material.ks);
    output<<material.shininess<<'\n';
}
