#include "Light.h"

#include <cmath>
#include <stdexcept>

namespace{
bool finite(const Vector3& value){
    return std::isfinite(value.x)&&std::isfinite(value.y)&&std::isfinite(value.z);
}
}

Light::Light(LightType type,const Color& intensity,
             std::optional<Vector3> position,std::optional<Vector3> direction,
             std::optional<float> theta):
    type_(type),intensity_(intensity),position_(position),
    direction_(direction),theta_(theta){}

Light::Light(const Vector3& position,const Color& intensity):
    Light(LightType::Point,intensity,position,std::nullopt,std::nullopt){
    if(!finite(position))throw std::invalid_argument("A posicao da luz deve ser finita.");
}

Light Light::spot(const Vector3& position,const Vector3& direction,
                  float theta,const Color& intensity){
    if(!finite(position))
        throw std::invalid_argument("A posicao da luz Spot deve ser finita.");
    if(!finite(direction)||direction.length()<1e-8f)
        throw std::invalid_argument("A direcao da luz Spot deve ser finita e nao nula.");
    if(!std::isfinite(theta)||theta<=0.f||theta>180.f)
        throw std::invalid_argument("Theta da luz Spot deve estar entre 0 e 180 graus.");
    return Light(LightType::Spot,intensity,position,direction.normalized(),theta);
}

Light Light::directional(const Vector3& direction,const Color& intensity){
    if(!finite(direction)||direction.length()<1e-8f)
        throw std::invalid_argument("A direcao da luz direcional deve ser finita e nao nula.");
    return Light(LightType::Directional,intensity,std::nullopt,
                 direction.normalized(),std::nullopt);
}
