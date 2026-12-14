# include <Shader/Triangle.h>



Triangle::Triangle(SceneObject* so, Vec3f p0, Vec3f p1, Vec3f p2): Primitive(so)
{   
    // 存点
    points[0] = p_mSceneObj->GetObjectToWorld() *Vec4f(p0, 1);
    points[1] = p_mSceneObj->GetObjectToWorld() *Vec4f(p1, 1);
    points[2] = p_mSceneObj->GetObjectToWorld() *Vec4f(p2, 1);

    // 计算法线
    Vec3f e1 = points[1] - points[0];
    Vec3f e2 = points[2] - points[1];
    normal = glm::normalize(glm::cross(e1, e2));
    
}

// 计算交点
bool Triangle::Intersect (Ray ray, Intersection & isec) const
{
    float b1 = 0;
    float b2 = 0;
    float t = 0;
    
    Vec3f e1 = points[0] - points[1];
    Vec3f e2 = points[0] - points[2];
    Vec3f s = points[0] - ray.o;

    Vec3f s1 = glm::cross(e1, e2);
    Vec3f s2 = glm::cross(ray.d, s);

    float invdet = glm::dot(s1, ray.d);

    // 如果不相交
    if (fabs(invdet) < 1e-6)
    {
        return false;
    }

    b1 = glm::dot(s2, e2)/invdet;
    b2 = -glm::dot(s2, e1)/invdet;
    t = glm::dot(s1, s)/invdet;

    if (t < ray.mint || t > ray.maxt)
    {
        return false;
    }

    float b0 = 1 - b1 - b2;
    if (b0 < 0 || b1 < 0 || b2 < 0)
    {
        return false;
    }

    isec.Pos = ray.o + t * ray.d;
    isec.Norm = normal;
    isec.t = t;

    return true;
    
}

