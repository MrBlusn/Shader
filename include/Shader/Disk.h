# pragma once
// 圆盘类 
# include <Shader/SceneObject.h>

class Disk: public Primitive
{
private:
    // 半径
    float r;


public:
    Disk(SceneObject* so, float R);
    // ~Disk();

    // 计算射线与圆盘的交点
    bool Intersect(Ray ray, Intersection & isec) const override;
};








