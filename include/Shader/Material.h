# pragma once
// 材质类

# include <Shader/common.h>

class Material
{
private:
    /* data */
public:
    // 返回BRDF
    virtual Color BRDF(const Vec3f & wo, const Vec3f & wi) const = 0;
    virtual Color BTDF(const Vec3f & wo, const Vec3f & wi) const { return Color(0); };

    virtual ~Material() = default;

    // 是否反射
    virtual bool IsSpecular() const { return false; };
    // 是否折射
    virtual bool IsRefractable() const { return false; };
    // 获取折射射线
    virtual bool SampleWt(const Vec3f & wi, Vec3f & wo) const { return false;};
};


// 罗伯特材质（理想漫反射材质）
class LambertMaterial : public Material
{
private:
    Color Albedo;

public:

    LambertMaterial(const Color & Alb): Albedo(Alb){};

    Color BRDF(const Vec3f & wo, const Vec3f & wi) const override;
};

// 导体镜面材质
class ConductorSpecularMaterial : public Material
{
private:
    Color Eta;                              // 导体折射率
    Color AbsorptionCoef;                   // 消光系数
    Color ReflectionColor;                  // 反射参数，供用户调节使用

public:
    ConductorSpecularMaterial(const Color & eta, const Color & absorb, const Color & reflect):
    Eta(eta), AbsorptionCoef(absorb), ReflectionColor(reflect){};

    Color BRDF(const Vec3f & wo, const Vec3f & wi) const override;

    // 是否反射
    bool IsSpecular() const override { return true; };

};



// 绝缘体镜面材质
class DielectricSpecularMaterial : public Material
{
private:
    // 材质的折射率
    float Eta;

    // 给用户的调节参数
    Color TransmissionColor;


public:
    DielectricSpecularMaterial(float eta, Color transmissionColor): 
    Eta(eta), TransmissionColor(transmissionColor){};

    Color BRDF(const Vec3f & wo, const Vec3f & wi) const override;    

    Color BTDF(const Vec3f & wo, const Vec3f & wi) const override;
    
    bool IsSpecular() const override { return true; };
    bool IsRefractable() const override {return true; };

    static float Fresnel (float eta_i, float eta_t, float cos_i, float cos_t);

    bool SampleWt(const Vec3f & wi, Vec3f & wo) const override;
};






