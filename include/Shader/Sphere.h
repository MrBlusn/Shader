# pragma once
# include <Shader/SceneObject.h>

// 球体类
class Sphere: public Primitive
{
private:
    // 球半径
    float R = 0;



public:
    Sphere(SceneObject* so, float R);
    ~Sphere();

    // 交点计算
    bool Intersect (Ray ray, Intersection & isect) const override;

};




