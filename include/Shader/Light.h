# pragma once
// 光源类
# include <Shader/common.h>

class Light
{
private:
    /* data */
public:
    Light() = default;
    virtual ~Light() = default;

    virtual Color GetRadiance(const Vec3f & pos, Vec3f & lightPos) const = 0;
};

// 平行光
class DirectLight : public Light
{
private:
    // 平行光方向
    Vec3f Direction;

    // 平行光的L，radiance
    Color Radiance;

public:
    DirectLight(const Vec3f & dir, const Color & Rad): Direction(glm::normalize(dir)), Radiance(Rad){};


    // 获取平行光的L
    Color GetRadiance(const Vec3f & pos, Vec3f & lightPos) const override;
};


// 点光源
class PointLight : public Light
{
private:
    // 点光源位置
    Vec3f Position;

    // 光强，intensity
    Color Intensity;

    // 衰减系数，A，B，C，AR2 + BR + C
    Vec3f Attenumation;



public:
    PointLight(const Vec3f & pos, const Color & inte, const Vec3f & att): 
    Position(pos), Intensity(inte), Attenumation(att){};

    // 获取点光源的L
    Color GetRadiance(const Vec3f & pos, Vec3f & lightPos) const override;

};

// 聚光灯
class SpotLight : public Light
{
private:
    // 光源位置
    Vec3f Position;

    // 光源方向
    Vec3f Direction;

    // 光强
    Color Intensity;

    // 衰减系数，A，B，C，AR2 + BR + C
    Vec3f Attenumation;

    // 内锥角，单位为弧度
    float cosInnerAngle;
    // 外锥角
    float cosOuterAngle;

    


public:
    SpotLight(const Vec3f & pos, const Vec3f & dir, const Color & inte, const Vec3f & att, float innerAng, float outerAng):
    Position(pos), Direction(glm::normalize(dir)), Intensity(inte), Attenumation(att), cosInnerAngle(glm::cos(innerAng)), cosOuterAngle(glm::cos(outerAng)){};

    // 获取聚光灯的L
    Color GetRadiance(const Vec3f & pos, Vec3f & lightPos) const override;

};








