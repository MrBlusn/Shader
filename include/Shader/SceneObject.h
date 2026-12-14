# pragma once
// 场景物体类

# include <Shader/common.h>
# include <Shader/Primitive.h>
# include <Shader/Material.h>

class SceneObject
{
private:
    // 物体是由多个图元构成的
    std::vector<Primitive*> mPrimitives;
    // 物体的世界变换矩阵及其逆矩阵
    Mat4 objectToWorldMat;
    Mat4 worldToObjectMat;

    // 物体材质
    Material* objMaterial = nullptr;




public:
    SceneObject(Vec3f pos, Vec3f eluer, float scale);
    ~SceneObject();

    // 获取世界变换矩阵及其逆矩阵
    Mat4 GetObjectToWorld() {return objectToWorldMat;};
    Mat4 GetWorldToObject() {return worldToObjectMat;};

    // 添加图元
    void AddPrimitives (Primitive* p);

    // 创建图元直接加入
    template<typename T, typename...Args>
    T* CreatePrimitive(Args&&...args)
    {   
        T* p = new T(this, std::forward<Args>(args)...);
        mPrimitives.push_back(p);
        return p;
    }

    // 物体与射线交点计算
    virtual bool Intersect(Ray ray, Intersection& isec) const;

    // 设置物体材质，获取物体材质
    void setObjMaterial(Material* m) { objMaterial = m; };

    Material* getObjMaterial() const { return objMaterial; };

};

