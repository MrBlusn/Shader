# include <Shader/Material.h>


// 兰伯特材质的brdf
Color LambertMaterial::BRDF(const Vec3f & wo, const Vec3f & wi) const
{
    return Albedo*INV_PI;
}


// 导体镜面材质的brdf
Color ConductorSpecularMaterial::BRDF(const Vec3f & wo, const Vec3f & wi) const
{
    if (fabs(wo.x + wi.x) < 1e-4 && fabs(wo.y + wi.y) < 1e-4 && fabs(wo.z - wi.z) < 1e-4)
    {
        float cosTheta = wo.z;
        Color k = AbsorptionCoef;
        Color r1 = ((Eta*Eta + k*k)*cosTheta*cosTheta - 2.0f*Eta*cosTheta + 1.0f)/
                    ((Eta*Eta + k*k)*cosTheta*cosTheta + 2.0f*Eta*cosTheta + 1.0f);
        
        Color r2 = ((Eta*Eta + k*k) - 2.0f*Eta*cosTheta + cosTheta*cosTheta)/
                    ((Eta*Eta + k*k) + 2.0f*Eta*cosTheta + cosTheta*cosTheta);

        // 菲尼尔系数
        Color Fr = (r1 + r2)*0.5f;

        return Fr*ReflectionColor / std::max((float)fabs(cosTheta), 1e-4f);
    }

    return Color(0, 0, 0);
}

// 绝缘体镜面材质的brdf
Color DielectricSpecularMaterial::BRDF(const Vec3f & wo, const Vec3f & wi) const
{   
    float eta_i;
    float eta_t;
    float cos_i = fabs(wi.z);
    if (wi.z > 0)
    {
        eta_i = 1.0f;
        eta_t = Eta;
    }
    else
    {
        eta_i = Eta;
        eta_t = 1.0f;
    }

    Vec3f wt;
    float Fr = 1.0f;
    if (ComputeRefractVector(wi, wt, eta_i, eta_t))
    {
        float cos_t = fabs(wt.z);
        Fr = Fresnel(eta_i, eta_t, cos_i, cos_t);
    }
    

    return Color(Fr) / std::max((float)fabs(wi.z), (float)1e-4);
}

// 求绝缘体镜面材质的菲尼尔系数
float DielectricSpecularMaterial::Fresnel(float eta_i, float eta_t, float cos_i, float cos_t)
{
    float r1 = (eta_t*cos_i - eta_i*cos_t) / (eta_t*cos_i + eta_i*cos_t);
    float r2 = (eta_i*cos_i - eta_t*cos_t) / (eta_i*cos_i + eta_t*cos_t);

    return 0.5f*(r1*r1 + r2*r2);
}

// 求绝缘体镜面材质的btdf
Color DielectricSpecularMaterial::BTDF(const Vec3f & wo, const Vec3f & wi) const
{
    float eta_i;
    float eta_t;
    float cos_i = fabs(wi.z);
    float cos_t = fabs(wo.z);
    if (wi.z > 0)
    {
        eta_i = 1.0f;
        eta_t = Eta;
    }
    else
    {
        eta_i = Eta;
        eta_t = 1.0f;
    }


    float Fr = Fresnel(eta_i, eta_t, cos_i, cos_t);

    return TransmissionColor*(1.0f - Fr)*eta_t*eta_t/ (eta_i*eta_i* std::max(cos_i, (float)1e-4));
}


bool DielectricSpecularMaterial::SampleWt(const Vec3f & wi, Vec3f & wo) const
{
    float eta_i;
    float eta_t;
    if (wi.z > 0)
    {
        eta_i = 1.0f;
        eta_t = Eta;
    }
    else
    {
        eta_i = Eta;
        eta_t = 1.0f;
    }

    return ComputeRefractVector(wi, wo, eta_i, eta_t);
}