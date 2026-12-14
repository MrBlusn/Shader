# pragma once
// 图元类

# include <Shader/common.h>
# include <Shader/Ray.h>

class SceneObject;

class Primitive
{
protected:
    // 一个图元属于哪个物体
    SceneObject* p_mSceneObj = nullptr;


public:
    Primitive(SceneObject* so): p_mSceneObj(so){};
    virtual ~Primitive() = default;

    // 相交计算
    virtual bool Intersect(Ray ray, Intersection& isec) const = 0;
};

