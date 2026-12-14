# pragma once
# include <Shader/common.h>
# include <Shader/Camera.h>
# include <MiniFB.h>
# include <cstdlib>
# include <atomic>
# include <Shader/Primitive.h>
# include <Shader/Disk.h>
# include <Shader/Sphere.h>
# include <Shader/Triangle.h>
# include <Shader/Scene.h>

#include <Loader/SceneLoader.h>
#include <stdexcept>

class Renderer
{
private:
    // 单像素采样次数
    int N = 10;
    // 间接光递归深度
    int maxDepth = 4;
    int minDepth = 2;

    // 窗口长宽
    int viewPortWidth = 800;
    int viewPortHeight = 600;

    // 窗口每个像素数据缓冲
    uint32_t* buffer = nullptr;

    // 当前渲染像素的index
    std::atomic<size_t> currentPixelIndex = 0;

    // 渲染器里要包含相机
    Camera camera;

    // 测试场景
    Scene* mScene = nullptr;

private:
    // 返回像素要渲染的颜色
    Color RenderPixel(size_t x, size_t y);

    // 获取相机射线与交点的irradiance
    Color GetIrradiance(Ray& ray);

    // 获取光沿相机射线返回的radiance
    Color GetRadiance(Ray& ray, size_t maxDepth);


    // 渲染线程要运行的函数
    void RenderThread();

public:
    Renderer(int width, int height);
    ~Renderer();
    void Run();

    
};






