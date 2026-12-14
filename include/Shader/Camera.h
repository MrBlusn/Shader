# pragma once
// 摄像机类
# include <Shader/common.h>
# include <Shader/Ray.h>

class Camera
{
private:
    // 摄像机位置
    Vec3f CamPosition;

    // 联合变换矩阵，MVP
    Mat4 combineMat;
    // 联合变换矩阵逆矩阵
    Mat4 invCombineMat;


public:
    Camera(/* args */);
    ~Camera();

    // 相机初始化
    void Initialize (const Vec3f & p, const Vec3f & target, const Vec3f & up,
                        float fov, float n, float f, int W, int H);

    // 获取射线
    Ray GetRay (float x, float y);
};


