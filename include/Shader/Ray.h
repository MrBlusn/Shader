# pragma once

# include <Shader/common.h>

// 射线类
struct Ray
{
    // 起点和方向
    Vec3f o;
    Vec3f d;

    // 范围
    float mint = 0;
    float maxt = FLT_MAX;

};

inline Ray operator*(Mat4 Matx, const Ray & ray)
{
    Ray res;
    res.o = Matx*Vec4f(ray.o, 1.0f);
    res.d = Matx*Vec4f(ray.d, 0.0f);
    res.mint = ray.mint;
    res.maxt = ray.maxt;

    return res;
}
