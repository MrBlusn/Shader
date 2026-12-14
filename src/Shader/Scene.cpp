# include <Shader/Scene.h>

Scene::~Scene() {
    // 释放场景物体
    for (auto sceneObj : sceneObjs)
    {
        delete sceneObj;
    }

    // 释放光源
    for (auto light : sceneLights)
    {
        delete light;
    }

    // 释放材质
    for (auto material : sceneMaterials)
    {
        delete material.second;
    }
    
}


// 设置获取相机
void Scene::SetCamera(Camera* cam)
{
    camera = cam;
}

// 获取场景相机
Camera* Scene::GetCamera()
{
    return camera;
}

// 添加场景物体
SceneObject* Scene::createSceneObj(Vec3f pos, Vec3f eluer, float scale)
{
    SceneObject* sobj = new SceneObject(pos, eluer, scale);
    sceneObjs.push_back(sobj);
    return sobj;
}


// 射线与场景物体相交
SceneObject* Scene::Intersect(Ray ray, Intersection& isec)
{
    SceneObject* hitObj = nullptr;

    for (auto sceneObj : sceneObjs)
    {
        if (sceneObj->Intersect(ray, isec))
        {
            ray.maxt = isec.t;
            hitObj = sceneObj;
        }
    }

    return hitObj;
}


// 查询场景材质
Material* Scene::getMaterial(const std::string & id) 
{
    if (sceneMaterials.find(id) != sceneMaterials.end())
    {
        return sceneMaterials[id];
    }

    return nullptr;
}




