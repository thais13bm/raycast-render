#pragma once

#include "Color.h"
#include "Vector3.h"
#include <optional>

enum class LightType{
    Point,
    Spot,
    Directional
};

class Light{
    LightType type_=LightType::Point;
    Color intensity_{1.f,1.f,1.f};
    std::optional<Vector3> position_{Vector3(0.f,5.f,5.f)};
    std::optional<Vector3> direction_;
    std::optional<float> theta_;

    Light(LightType,const Color&,std::optional<Vector3>,
          std::optional<Vector3>,std::optional<float>);

public:
    Light()=default;
    Light(const Vector3&,const Color&);

    static Light spot(const Vector3&,const Vector3&,float,const Color&);
    static Light directional(const Vector3&,const Color&);

    LightType type()const{return type_;}
    const Color& intensity()const{return intensity_;}
    const std::optional<Vector3>& position()const{return position_;}
    const std::optional<Vector3>& direction()const{return direction_;}
    const std::optional<float>& theta()const{return theta_;}
};
