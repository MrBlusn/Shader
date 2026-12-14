# include <Shader/Light.h>

// 获取平行光的L
Color DirectLight::GetRadiance(const Vec3f & pos, Vec3f & lightPos) const 
{   
    lightPos = pos - 10000.0f*Direction;

    return Radiance;
}

// 获取点光源的L
Color PointLight::GetRadiance(const Vec3f & pos, Vec3f & lightPos) const 
{
    // 光源位置
    lightPos = Position;
    
    
    // 目标点到点光源的距离
    float R = glm::length(pos - Position);

    // 衰减系数
    float attenuation = Attenumation.x*R*R + Attenumation.y*R + Attenumation.z;
    if (attenuation < 1e-5)
    {
        return Color(1, 1, 1);
    }
    
    // 这里算出来的其实是E，irradiance，但是这里近似看作radiance了
    return Intensity/attenuation;
}


// 获取聚光灯的L
Color SpotLight::GetRadiance(const Vec3f & pos, Vec3f & lightPos) const 
{   
    lightPos = Position;

    // 目标点到点光源的距离
    float R = glm::length(pos - Position);

    // 目标点与光源夹角
    float cosTheta = glm::dot(glm::normalize(pos - Position), Direction);

    // 距离衰减系数
    float k1 = Attenumation.x*R*R + Attenumation.y*R + Attenumation.z;
    if (k1 < 1e-5)
    {
        return Color(1, 1, 1);
    }

    // 角度衰减系数
    float k2 = (cosTheta - cosOuterAngle) / (cosInnerAngle - cosOuterAngle);
    k2 = glm::clamp(k2, 0.0f, 1.0f);

    // 距离衰减和 PointLight 保持一致：除 attenuation，而不是乘
    return Intensity * k2 / k1;
}
