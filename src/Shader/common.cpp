# include <Shader/common.h>

// 打印向量
void printVector3 (const Vec3f & vec) {
    std::cout << "PrintVector3 : ( " << vec.x << " ," << vec.y << " ," << vec.z << " )" << std::endl;
}

// 平移变换矩阵
Mat4 TransformMat (const Vec3f & vec) {
    return Mat4 (
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        vec.x, vec.y, vec.z, 1
    );
}

// 旋转变换矩阵
Mat4 RotationMat (const Vec3f & eluer) {
    float cx = cosf(eluer.x);
    float sx = sinf(eluer.x);
    float cy = cosf(eluer.y);
    float sy = sinf(eluer.y);
    float cz = cosf(eluer.z);
    float sz = sinf(eluer.z);

    Mat4 rx = {
        1, 0, 0, 0,
        0, cx, sx, 0,
        0, -sx, cx, 0,
        0, 0, 0, 1
    };

    Mat4 ry = {
        cy, 0, -sy, 0,
        0, 1, 0, 0,
        sy, 0, cy, 0,
        0, 0, 0, 1
    };

    Mat4 rz = {
        cz, sz, 0, 0,
        -sz, cz, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };

    return rz*ry*rx;
}

// 缩放变换矩阵
Mat4 ScaleMat (const float & s) {
    return Mat4(
        s, 0, 0, 0,
        0, s, 0, 0,
        0, 0, s, 0,
        0, 0, 0, 1
    );
}


// 世界变换矩阵，物体局部坐标系移动到世界坐标系
Mat4 GetWorldTransformMat (const Vec3f & pos, const Vec3f & eluer, float s) {
    Mat4 T = TransformMat(pos);
    Mat4 R = RotationMat(eluer);
    Mat4 S = ScaleMat(s);

    return T*R*S;
}

// 根据一个向量建局部坐标系，并返回局部坐标系到世界坐标系的变换矩阵
Mat3 MakeCoordinateSystem (const Vec3f & z_vec)
{   
    // 零向量没法归一化，直接返回单位阵，别让 NaN 传下去
    if (glm::length(z_vec) < 1e-6f) {
        return Mat3(1.0f);
    }


    Vec3f z = glm::normalize(z_vec);
    Vec3f helper;
    float ax = std::fabs(z.x), ay = std::fabs(z.y), az = std::fabs(z.z);
    if (ax <= ay && ax <= az) {
        helper = Vec3f(1, 0, 0);
    } else if (ay <= az) {
        helper = Vec3f(0, 1, 0);
    } else {
        helper = Vec3f(0, 0, 1);
    }
    

    Vec3f x = glm::normalize(glm::cross(z, helper));
    Vec3f y = glm::normalize(glm::cross(z, x));

    return Mat3(x, y, z);
}



// 已知入射光线，根据折射定律，求折射光线。wi是单位向量，返回单位向量
bool ComputeRefractVector (const Vec3f & wi, Vec3f & wt, float eta_i, float eta_t)
{
    float cos_i = wi.z;
    float sin_i = sqrt(1.0f - cos_i*cos_i);
    float sin_t = sin_i*eta_i/eta_t;

    // 全反射
    if (sin_t >= 1.0f)
    {
        return false;
    }

    float cos_t = sqrt(1.0f - sin_t*sin_t);
    wt.x = -wi.x * sin_t / std::max((float)1e-4, sin_i);
    wt.y = -wi.y * sin_t / std::max((float)1e-4, sin_i);
    wt.z = wi.z > 0 ? -cos_t : cos_t;
    return true;
}



