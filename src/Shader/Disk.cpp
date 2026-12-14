# include <Shader/Disk.h>


Disk::Disk(SceneObject* so, float rad):Primitive(so), r(rad){}


// 计算射线与圆盘的交点
bool Disk::Intersect(Ray ray, Intersection & isec) const
{   
    // 将射线转到局部坐标系下
    Ray r = p_mSceneObj->GetWorldToObject() * ray;
    
    // 平行则返回false
    if (fabs(r.d.z) < 1e-6)
    {
        return false;
    }

    float t = -r.o.z/r.d.z;

    if (t < r.mint || t > r.maxt)
    {
        return false;
    }
    
    Vec3f p = r.o + t * r.d;


    // 判断落点是否在半径内
    if (glm::dot(p, p) > this->r*this->r)
    {
        return false;
    }
    
    isec.Pos = p_mSceneObj->GetObjectToWorld() * Vec4f(p, 1);
    isec.Norm = p_mSceneObj->GetObjectToWorld() * Vec4f(0, 0, 1, 0);
    isec.t = t;

    return true;
}