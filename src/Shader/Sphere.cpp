# include <Shader/Sphere.h>



Sphere::Sphere(SceneObject* so, float r):Primitive(so), R(r){}

Sphere::~Sphere(){}


// 射线与球体的交点计算
bool Sphere::Intersect (Ray ray, Intersection & isect) const
{
    // 将射线从世界坐标系下转到球体的局部坐标系下
    Ray r = p_mSceneObj->GetWorldToObject()*ray;

    // 计算射线与球的交点
    float A = glm::dot(r.d, r.d);
    float B = 2*glm::dot(r.o, r.d);
    float C = glm::dot(r.o, r.o) - R*R;

    float delta = B*B - 4*A*C;
    if (delta < 0)
    {
        return false;
    }

    float sqrtDelta = sqrt(delta);
    float t1 = (-B - sqrtDelta)/(2.0f*A);
    float t2 = (-B + sqrtDelta)/(2.0f*A);

    if (t1 > r.maxt || t2 < r.mint || (t1 < r.mint && t2 > r.maxt))
    {
        return false;
    }

    float t = t1;
    if (t < r.mint)
    {
       t = t2;
    }

    // 局部坐标系的交点位置，及其法线
    Vec3f p = r.o + t*r.d;
    Vec3f n = glm::normalize(p);

    // 赋值给世界坐标下的交点
    isect.Pos = p_mSceneObj->GetObjectToWorld() * Vec4f(p, 1.0f);
    isect.Norm = p_mSceneObj->GetObjectToWorld() * Vec4f(n, 0.0f);
    isect.t = t;

    return true;
    
}