# pragma once
// 场景类
# include <Shader/common.h>
# include <Shader/SceneObject.h>
# include <Shader/Camera.h>
# include <Shader/Ray.h>
# include <Shader/Light.h>
# include <map>

class Scene
{
private:
    // 相机
    Camera* camera;

    // 场景物体
    std::vector<SceneObject*> sceneObjs;

    // 场景光源
    std::vector<Light*> sceneLights;

    // 场景材质
    std::map<std::string, Material*> sceneMaterials;


public:
    Scene() = default;
    ~Scene();

    // 设置获取相机
    void SetCamera(Camera* cam);
    Camera* GetCamera();

    // 添加场景物体
    SceneObject* createSceneObj(Vec3f pos, Vec3f eluer, float scale);

    // 获取场景物体
    const std::vector<SceneObject*> getObjects() { return sceneObjs; };


    // 添加场景光源
    template<typename T, typename...Args>
    T* createSceneLight(Args&&...args)
    {
        T* light = new T(std::forward<Args>(args)...);
        sceneLights.push_back(light);
        return (T*)light;
    }

    // 获取场景光源
    const std::vector<Light*> & GetLights() const { return sceneLights; };

    // 射线与场景物体相交
    SceneObject* Intersect(Ray ray, Intersection& isec);

    // 创建场景材质
    template<typename T, typename...Args>
    T* createSceneMaterial(const std::string & id, Args&&...args)
    {   
        // 判断材质是否已经存在
        if (sceneMaterials.find(id) != sceneMaterials.end())
            {
                std::cerr << "Duplicate material id <" << id << ">\n";
                return nullptr;      
            }

        T* material = new T(std::forward<Args>(args)...);
        sceneMaterials.insert({id, material});
        return material;
    }

    // 查询场景材质
    Material* getMaterial(const std::string & id);

};

