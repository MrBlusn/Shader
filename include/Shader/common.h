# pragma once

# include <glm/glm.hpp>
# include <glm/gtc/constants.hpp>
# include <thread>
# include <chrono>
# include <iostream>
# include <glm/ext.hpp>
# include <thread>
#include <random>
#include <atomic>
#include <cstdint>



using Vec3f = glm::vec3;
using Vec3i = glm::ivec3;
using Vec4f = glm::vec4;
using Vec4i = glm::ivec4;

using Mat3 = glm::mat3;
using Mat4 = glm::mat4;


const float PI = glm::pi<float>();
const float INV_PI = 1/PI;

using Color = glm::vec3;


// 打印向量
void printVector3 (const Vec3f & vec);

// 平移变换矩阵
Mat4 TransformMat (const Vec3f & vec);

// 旋转变换矩阵
Mat4 RotationMat (const Vec3f & eluer);

// 缩放变换矩阵
Mat4 ScaleMat (const float & s);

// 世界变换矩阵
Mat4 GetWorldTransformMat (const Vec3f & pos, const Vec3f & eluer, float s);

// 根据一个向量建局部坐标系，并返回局部坐标系到世界坐标系的变换矩阵
Mat3 MakeCoordinateSystem (const Vec3f & z);

// 交点数据结构
struct Intersection
{
    // 交点位置
    Vec3f Pos;

    // 交点法线
    Vec3f Norm;

    // 射线参数t
    float t;

};


// 生成0到1的随机数
inline float Random01()
{
    // 全程序一份的计数器，用来保证每个线程拿到不同的编号
    static std::atomic<uint32_t> counter{ 0 };

    // 每个线程一份的随机引擎；第一次进入本线程时构造，之后一直复用
    static thread_local std::mt19937 engine(
        std::random_device{}() ^ (counter.fetch_add(1) * 0x9E3779B9u));

    // 每个线程一份的分布（本身无状态，放哪都行）
    static thread_local std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    return dist(engine);
}

// 生成范围内随机数
inline float Random(float a, float b)
{
    if (a - b > 1e-4)
    {
        std::cerr << "Wrong Range!" << std::endl;
        return 0.0f;
    }
    
    float x = Random01();
    return a + (b - a)*x;
}


// 已知入射光线，求折射光线
bool ComputeRefractVector (const Vec3f & wi, Vec3f & wt, float eta_i, float eta_t);



