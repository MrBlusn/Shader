# include <Shader/Renderer.h>

Renderer::Renderer(int width, int height): viewPortWidth(width), viewPortHeight(height) {
    // 重置像素索引
    currentPixelIndex = 0;

    // 加载场景
    auto scene = LoadScene("models/cornellbox.xml", camera, width, height);
    if (!scene) {
        throw std::runtime_error("Failed to load scene");
    }

    // 将加载好的场景交给渲染器场景指针
    mScene = scene.release();

};

Renderer::~Renderer()
{
    if (mScene)
    {
        delete mScene;
    }
    
};

void Renderer::Run () {
    
    struct mfb_window *window = mfb_open_ex("my display", viewPortWidth, viewPortHeight, MFB_WF_RESIZABLE);
    if (window == NULL)
        return;

    // 记录窗口中每个像素的颜色，每个颜色用4字节表示（32位）
    buffer = (uint32_t*)malloc(viewPortWidth * viewPortHeight * 4);

    // 线程数组
    int numThreads = std::thread::hardware_concurrency();
    std::vector<std::thread> renderThreads(numThreads);

    for (size_t i = 0; i < numThreads; i++)
    {
        renderThreads[i] = std::thread(&Renderer::RenderThread, this);
        renderThreads[i].detach();
    }
    

    

    mfb_update_state state;
    do {
        // TODO: add some fancy rendering to the buffer of size 800 * 600

        state = mfb_update_ex(window, buffer, viewPortWidth, viewPortHeight);

        if (state != MFB_STATE_OK)
            break;

    } while(mfb_wait_sync(window));


    free(buffer);
    buffer = NULL;
    window = NULL;

    return;
}

// 给出单个像素应该渲染的颜色
Color Renderer::RenderPixel (size_t x, size_t y) {

    Color color = Vec3f(0, 0, 0);

    // 超采样
    for (size_t i = 0; i < N; i++)
    {
        float dx = (float)x + Random01();
        float dy = (float)y + Random01();
        Ray ray = camera.GetRay(dx, dy);

        Intersection isec;


        color += GetRadiance(ray, 0);

        
        
    }
    
    return color/(float)N;
}


// 渲染线程入口函数
void Renderer::RenderThread () {

    while (true)
    {
        size_t pixelIndex = currentPixelIndex.fetch_add(1);
        if (pixelIndex >= viewPortHeight*viewPortWidth)
        {
            break;
        }

        size_t x = pixelIndex % viewPortWidth;
        size_t y = pixelIndex / viewPortWidth;

        Color color = Renderer::RenderPixel(x, y);
        uint32_t r = (uint32_t)glm::clamp(std::round(color.r*255), 0.0f, 255.0f);
        uint32_t g = (uint32_t)glm::clamp(std::round(color.g*255), 0.0f, 255.0f);
        uint32_t b = (uint32_t)glm::clamp(std::round(color.b*255), 0.0f, 255.0f);
        
        buffer[viewPortWidth*y + x] = (r << 16) | (g << 8) | b;

        
    }
}




// 获取相机射线与交点的irradiance
Color Renderer::GetIrradiance(Ray& ray)
{
    // 找到交点
    Intersection isec;
    SceneObject* hitObj =  mScene->Intersect(ray, isec);
    if (!hitObj)
    {
        return Color(0, 0, 0);
    }
    

    Vec3f p = isec.Pos;

    // 求交点的E
    Color E(0, 0, 0);
    for (Light* light : mScene->GetLights())
    {   
        Vec3f lightPos;
        Color Li = light->GetRadiance(p, lightPos);

        // 光线遮挡排除
        Ray shadowRay;
        shadowRay.o = p;
        shadowRay.d = glm::normalize(lightPos - p);
        shadowRay.mint = 1e-3;
        shadowRay.maxt = glm::length(lightPos - p);
        Intersection tempIsec;
        if (mScene->Intersect(shadowRay, tempIsec))
        {
            continue;
        }
        

        Vec3f d = glm::normalize(lightPos - p);
        float cosTheta = glm::dot(isec.Norm, d);

        E += Li*std::max(cosTheta, 0.0f);
    }
    
    return E;

}



// 获取光沿相机射线返回的radiance
Color Renderer::GetRadiance(Ray& ray, size_t depth)
{   
    // 超过递归深度，直接返回
    if (depth > maxDepth)
    {
        return Color(0, 0, 0);
    }
    
    // 轮盘赌
    static const float survivalProbility = 0.7;         // 生存系数
    float rewardFactor = 1.0f;
    if (depth >= minDepth)
    {
        float K = Random01();
        if (K > survivalProbility)
        {
            return Color(0, 0, 0);
        }
        rewardFactor = 1/survivalProbility;
    }
    


   // 找到交点
    Intersection isec;
    SceneObject* hitObj =  mScene->Intersect(ray, isec);
    if (!hitObj)
    {
        return Color(0, 0, 0);
    }
    Material* hitMaterial = hitObj->getObjMaterial();
    
    // 交点p
    Vec3f p = isec.Pos;

    // 将wo换到局部坐标系下
    Mat3 localToWorldMat = MakeCoordinateSystem(isec.Norm);
    Mat3 worldToLocalMat = glm::transpose(localToWorldMat);
    Vec3f wo = worldToLocalMat*(-ray.d);

    // 直接光照
    Color Lo(0, 0, 0);
    if (!hitMaterial->IsSpecular())                 // 是否镜面材质
    {
        for (Light* light : mScene->GetLights())
        {   
        Vec3f lightPos;
        Color Li = light->GetRadiance(p, lightPos);

        // 光线遮挡排除
        Ray shadowRay;
        shadowRay.o = p;
        shadowRay.d = glm::normalize(lightPos - p);
        shadowRay.mint = 1e-3;
        shadowRay.maxt = glm::length(lightPos - p);
        Intersection tempIsec;
        if (mScene->Intersect(shadowRay, tempIsec))
            {
                continue;
            }
        

        float cosTheta = glm::dot(isec.Norm, shadowRay.d);

        Vec3f wi = worldToLocalMat*shadowRay.d;
        Color brdf = hitObj->getObjMaterial()->BRDF(wo, wi);

        Lo += brdf*Li*std::max(cosTheta, 0.0f);
        }
    }
    

    // 间接光照
    if (hitMaterial->IsSpecular())
    {   
        // 反射
        Vec3f wi(-wo.x, -wo.y, wo.z);
        Color brdf = hitMaterial->BRDF(wo, wi);

        Ray r;
        r.d = localToWorldMat*wi;
        r.o = p;
        r.mint = 1e-4;
        Color L = GetRadiance(r, depth + 1);

        Lo += brdf*L*(float)fabs(wo.z);


        // 折射
        {   
            Vec3f wi;
            if (hitMaterial->SampleWt(wo, wi))
            {   
                Color btdf = hitMaterial->BTDF(wi, wo);
                Ray r;
                r.d = localToWorldMat*wi;
                r.o = p;
                r.mint = 1e-4;
                Color Li = GetRadiance(r, depth + 1);
                Lo += btdf*Li*(float)fabs(wo.z);
            }
        }
        
        
    }
    else
    // 采用蒙特卡洛积分
    {
        int N = 2;                         // 采样数
        Color sum(0, 0, 0);                 // 间接光Lo之和

        for (size_t i = 0; i < N; i++)
        {
            float phi = Random(0.0f, 2*PI);
            float theta = Random(0.0f, PI/2);

            // 求wi
            float x = sinf(theta)*cosf(phi);
            float y = sinf(theta)*sinf(phi);
            float z = cosf(theta);

            Vec3f wi(x, y, z);


            // 得brdf
            Color brdf = hitObj->getObjMaterial()->BRDF(wo, wi);

            // 间接光L
            Ray r;
            r.d = localToWorldMat*wi;
            r.o = p;
            r.mint = 1e-4;
            Color L = GetRadiance(r, depth + 1);
            
            // 求和
            sum += 1.0f/N*PI*PI*brdf*L*cosf(theta)*sinf(theta);

        }
        
        Lo += sum;
    }

    
    
    return Lo*rewardFactor;
}
