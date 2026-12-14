# include <Shader/SceneObject.h>

SceneObject::SceneObject(Vec3f pos, Vec3f eluer, float scale)
{
    objectToWorldMat = GetWorldTransformMat(pos, eluer, scale);
    worldToObjectMat = glm::inverse(objectToWorldMat);
}

SceneObject::~SceneObject()
{
    for (auto primitive : mPrimitives)
    {
        delete primitive;
    }
}


// 物体与射线交点计算
bool SceneObject::Intersect(Ray ray, Intersection& isec) const
{   
    bool bHit = false;
    for (auto primitive : mPrimitives)
    {
        if (primitive->Intersect(ray, isec))
        {
            ray.maxt = isec.t;
            bHit = true;
        }
    }

    return bHit;
    
}

// 添加图元
void SceneObject::AddPrimitives (Primitive* p)
{
    mPrimitives.push_back(p);
}




