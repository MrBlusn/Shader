# include <Shader/Camera.h>


Camera::Camera::Camera(/* args */)
{
}

Camera::~Camera()
{
}


void Camera::Initialize (const Vec3f & p, const Vec3f & target, const Vec3f & up, float fov, float n, float f, int W, int H) 
{
    CamPosition = p;

    // 取景变换矩阵（观察矩阵）, LH代表左手系
    Mat4 viewMat = glm::lookAtLH (p, target, up);

    // 投影变换矩阵
    Mat4 projectMat = glm::perspectiveLH_ZO (fov, (float)W/H, n, f);

    // 视口变换矩阵
    Mat4 viewPortMat = {
        W/2.0f, 0.0f, 0.0f, 0.0f,
        0.0f, -H/2.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        W/2.0f, H/2.0f, 0.0f, 1.0f
    };

    // 联合矩阵
    combineMat = viewPortMat*projectMat*viewMat;
    invCombineMat = glm::inverse(combineMat);

}


// 获取射线
Ray Camera::GetRay (float x, float y)
{
    Ray ray;
    ray.o = CamPosition;

    Vec4f p(x, y, 0, 1);
    Vec4f worldPos = invCombineMat*p;
    worldPos = worldPos/worldPos.w;

    ray.d = glm::normalize(Vec3f(worldPos) - CamPosition);

    return ray;

}