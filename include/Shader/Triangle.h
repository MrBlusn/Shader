# pragma once
// 三角形类
# include <Shader/SceneObject.h>

class Triangle: public Primitive
{
private:
    // 三个顶点，存世界坐标系下的点
    Vec3f points[3];
    // 法线
    Vec3f normal;


public:
    Triangle(SceneObject* so, Vec3f p0, Vec3f p1, Vec3f p2);
    // ~Triangle();

    // 计算交点
    bool Intersect (Ray ray, Intersection & isec) const override;
};


