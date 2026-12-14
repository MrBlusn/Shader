#include <Loader/SceneLoader.h>
#include <Loader/tinyxml2.h>
#include <Shader/Disk.h>
#include <Shader/Light.h>
#include <Shader/Material.h>
#include <Shader/Sphere.h>
#include <Shader/Triangle.h>

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

namespace {

bool ReadVec3(const tinyxml2::XMLElement& element,
              const char* name, Vec3f& value)
{
    const char* text = element.Attribute(name);
    if (!text) {
        return false;
    }

    std::istringstream input(text);
    char extra;
    return (input >> value.x >> value.y >> value.z)
        && !(input >> extra)
        && std::isfinite(value.x)
        && std::isfinite(value.y)
        && std::isfinite(value.z);
}

bool ReadFloat(const tinyxml2::XMLElement& element,
               const char* name, float& value)
{
    return element.QueryFloatAttribute(name, &value) == tinyxml2::XML_SUCCESS
        && std::isfinite(value);
}

// 读取颜色/光强：三个分量都必须存在且非负（负的 radiance 没有物理意义）
bool ReadColor(const tinyxml2::XMLElement& element,
               const char* name, Color& value)
{
    Vec3f parsed;
    if (!ReadVec3(element, name, parsed)) {
        return false;
    }

    if (parsed.x < 0.0f || parsed.y < 0.0f || parsed.z < 0.0f) {
        return false;
    }

    value = parsed;
    return true;
}

// 读取方向：不能是零向量，否则 normalize 会得到 NaN
bool ReadDirection(const tinyxml2::XMLElement& element, Vec3f& value)
{
    return ReadVec3(element, "direction", value)
        && glm::length(value) > 1e-6f;
}

// 读取衰减系数 a b c：非负，且不能全为 0
// 否则 1/(aR² + bR + c) 会除零
bool ReadAttenuation(const tinyxml2::XMLElement& element, Vec3f& value)
{
    if (!ReadVec3(element, "attenuation", value)) {
        return false;
    }

    if (value.x < 0.0f || value.y < 0.0f || value.z < 0.0f) {
        return false;
    }

    return !(value.x == 0.0f && value.y == 0.0f && value.z == 0.0f);
}

// 解析 <lights> 下的所有光源并挂到场景上。
// 成功返回 true；失败时把原因写进 error，由调用方统一报错。
bool LoadLights(const tinyxml2::XMLElement& lights, Scene& scene,
                std::string& error)
{
    for (const auto* node = lights.FirstChildElement();
         node; node = node->NextSiblingElement()) {
        const std::string_view type = node->Name();

        if (type == "directional") {
            // <directional direction="0 -1 0" radiance="1 1 1" />
            // direction 是光的传播方向，平行光没有位置，也不随距离衰减
            Vec3f direction;
            Color radiance;

            if (!ReadDirection(*node, direction)
                || !ReadColor(*node, "radiance", radiance)) {
                error = "Invalid <directional> light: "
                        "need direction and radiance";
                return false;
            }

            scene.createSceneLight<DirectLight>(direction, radiance);
        } else if (type == "point") {
            // <point position="0 2.6 3.9" intensity="50 50 50" attenuation="1 0 0" />
            // intensity 是光强（RGB），attenuation 可省略，默认 (1,0,0) 即平方反比衰减
            Vec3f position;
            Color intensity;
            Vec3f attenuation(1.0f, 0.0f, 0.0f);

            if (!ReadVec3(*node, "position", position)
                || !ReadColor(*node, "intensity", intensity)) {
                error = "Invalid <point> light: need position and intensity";
                return false;
            }

            if (node->Attribute("attenuation")
                && !ReadAttenuation(*node, attenuation)) {
                error = "Invalid <point> light: attenuation must be "
                        "3 non-negative numbers, not all zero";
                return false;
            }

            scene.createSceneLight<PointLight>(position, intensity, attenuation);
        } else if (type == "spot") {
            // <spot position="0 2.6 3.9" direction="0 -1 0" intensity="80 80 80"
            //       attenuation="1 0 0" innerAngleDegrees="20" outerAngleDegrees="30" />
            // 角度用度表示，和 camera 的 fovDegrees、object 的 rotationDegrees 保持一致
            Vec3f position, direction;
            Color intensity;
            Vec3f attenuation(1.0f, 0.0f, 0.0f);
            float innerDegrees = 0.0f;
            float outerDegrees = 0.0f;

            if (!ReadVec3(*node, "position", position)
                || !ReadDirection(*node, direction)
                || !ReadColor(*node, "intensity", intensity)
                || !ReadFloat(*node, "innerAngleDegrees", innerDegrees)
                || !ReadFloat(*node, "outerAngleDegrees", outerDegrees)) {
                error = "Invalid <spot> light: need position, direction, "
                        "intensity, innerAngleDegrees and outerAngleDegrees";
                return false;
            }

            if (node->Attribute("attenuation")
                && !ReadAttenuation(*node, attenuation)) {
                error = "Invalid <spot> light: attenuation must be "
                        "3 non-negative numbers, not all zero";
                return false;
            }

            // 内锥必须比外锥小，并且都在 [0, 90) 度内，
            // 否则 (cosInner - cosOuter) 会为 0 或变号
            if (!(innerDegrees >= 0.0f
                  && innerDegrees < outerDegrees
                  && outerDegrees < 90.0f)) {
                error = "Invalid <spot> light: need "
                        "0 <= innerAngleDegrees < outerAngleDegrees < 90";
                return false;
            }

            scene.createSceneLight<SpotLight>(
                position, direction, intensity, attenuation,
                glm::radians(innerDegrees), glm::radians(outerDegrees));
        } else {
            error = "Unknown light type <" + std::string(type) + ">";
            return false;
        }
    }

    return true;
}

// 解析 <materials> 下的材质库。
// 统一写成 <material id="..." type="..."/>：id/type 是公共属性，
// 以后新增材质类型只需要在下面加一个 type 分支。
// 材质统一交给 Scene 持有（createSceneMaterial 负责 new，~Scene 负责 delete），
// 加载器后面用 Scene::getMaterial(id) 按名字取用。
bool LoadMaterials(const tinyxml2::XMLElement& materials, Scene& scene,
                   std::string& error)
{
    for (const auto* node = materials.FirstChildElement();
         node; node = node->NextSiblingElement()) {
        // 注释不会走到这里，能进来的一定是元素
        if (std::string_view(node->Name()) != "material") {
            error = "Unexpected <" + std::string(node->Name())
                  + "> inside <materials>";
            return false;
        }

        // ---- 公共属性：每个材质都必须有唯一的 id 和 type ----
        const char* id = node->Attribute("id");
        if (!id || *id == '\0') {
            error = "Material is missing an id";
            return false;
        }

        const char* type = node->Attribute("type");
        if (!type || *type == '\0') {
            error = "Material <" + std::string(id) + "> is missing a type";
            return false;
        }

        // id 必须唯一；重复说明场景写错了，直接报错而不是覆盖
        if (scene.getMaterial(id)) {
            error = "Duplicate material id <" + std::string(id) + ">";
            return false;
        }

        // ---- 按 type 解析各自的参数 ----
        const std::string_view typeName(type);

        if (typeName == "lambert") {
            // <material id="red" type="lambert" albedo="0.85 0.12 0.12" />
            Color albedo;

            if (!ReadColor(*node, "albedo", albedo)) {
                error = "Invalid material <" + std::string(id)
                      + ">: lambert needs albedo";
                return false;
            }

            // albedo 是反射率，物理上不能超过 1
            if (albedo.r > 1.0f || albedo.g > 1.0f || albedo.b > 1.0f) {
                error = "Invalid material <" + std::string(id)
                      + ">: albedo must be within [0, 1]";
                return false;
            }

            // 交给 Scene 持有，后面物体用 getMaterial(id) 取
            scene.createSceneMaterial<LambertMaterial>(id, albedo);
        } else if (typeName == "conductor") {
            // 导体镜面材质：
            // <material id="mirror" type="conductor"
            //           eta="0 0 0" absorption="0 0 0" reflection="0.95 0.95 0.95" />
            //   eta        导体折射率
            //   absorption 消光系数 k
            //   reflection 反射率乘子（用户可调），取值 [0,1]
            // eta 和 k 都为 0 时菲涅尔系数恒为 1，就是理想镜面
            Color eta, absorption, reflection;

            if (!ReadColor(*node, "eta", eta)
                || !ReadColor(*node, "absorption", absorption)
                || !ReadColor(*node, "reflection", reflection)) {
                error = "Invalid material <" + std::string(id)
                      + ">: conductor needs eta, absorption and reflection";
                return false;
            }

            // reflection 是反射率乘子，物理上不能超过 1
            if (reflection.r > 1.0f || reflection.g > 1.0f
                || reflection.b > 1.0f) {
                error = "Invalid material <" + std::string(id)
                      + ">: reflection must be within [0, 1]";
                return false;
            }

            scene.createSceneMaterial<ConductorSpecularMaterial>(
                id, eta, absorption, reflection);
        } else if (typeName == "dielectric") {
            // 绝缘体折射材质：
            // <material id="glass" type="dielectric"
            //           eta="1.5" transmission="0.9 0.95 0.9" />
            //   eta          折射率（空气 1.0、水 1.33、玻璃 1.5、钻石 2.4）
            //   transmission 透射颜色（用户可调），取值 [0,1]
            float eta;
            Color transmission;

            // eta 必须为正，否则斯涅尔定律里的除法会出问题
            if (!ReadFloat(*node, "eta", eta) || !(eta > 0.0f)) {
                error = "Invalid material <" + std::string(id)
                      + ">: dielectric needs a positive eta";
                return false;
            }

            if (!ReadColor(*node, "transmission", transmission)) {
                error = "Invalid material <" + std::string(id)
                      + ">: dielectric needs transmission";
                return false;
            }

            // transmission 是透射率乘子，物理上不能超过 1
            if (transmission.r > 1.0f || transmission.g > 1.0f
                || transmission.b > 1.0f) {
                error = "Invalid material <" + std::string(id)
                      + ">: transmission must be within [0, 1]";
                return false;
            }

            scene.createSceneMaterial<DielectricSpecularMaterial>(
                id, eta, transmission);
        } else {
            error = "Unknown material type <" + std::string(type) + ">";
            return false;
        }
    }

    return true;
}

} // namespace

std::unique_ptr<Scene> LoadScene(
    const char* path, Camera& camera, int width, int height)
{
    auto fail = [path](const char* message) -> std::unique_ptr<Scene> {
        std::cerr << path << ": " << message << '\n';
        return nullptr;
    };

    tinyxml2::XMLDocument doc;
    if (doc.LoadFile(path) != tinyxml2::XML_SUCCESS) {
        return fail(doc.ErrorStr());
    }

    const auto* root = doc.RootElement();
    if (!root || std::string_view(root->Name()) != "scene") {
        return fail("Expected <scene> as the root element");
    }

    const auto* cameraNode = root->FirstChildElement("camera");
    Vec3f position, target, up;
    float fovDegrees, nearPlane, farPlane;

    if (!cameraNode
        || !ReadVec3(*cameraNode, "position", position)
        || !ReadVec3(*cameraNode, "target", target)
        || !ReadVec3(*cameraNode, "up", up)
        || !ReadFloat(*cameraNode, "fovDegrees", fovDegrees)
        || !ReadFloat(*cameraNode, "near", nearPlane)
        || !ReadFloat(*cameraNode, "far", farPlane)) {
        return fail("Missing or invalid camera attributes");
    }

    if (width <= 0 || height <= 0
        || fovDegrees <= 0.0f || fovDegrees >= 180.0f
        || nearPlane <= 0.0f || farPlane <= nearPlane
        || glm::length(glm::cross(target - position, up)) == 0.0f) {
        return fail("Invalid camera or viewport");
    }

    // 场景容器先建出来：下面材质、物体都要挂到它上面
    auto scene = std::make_unique<Scene>();

    // ---- 材质（可选） ----
    // 必须在物体之前解析：物体用 material="id" 按名字引用材质
    const auto* materialsNode = root->FirstChildElement("materials");
    if (materialsNode) {
        std::string error;
        if (!LoadMaterials(*materialsNode, *scene, error)) {
            return fail(error.c_str());
        }
    }

    // 内建默认材质：物体没写 material= 时用它，保证渲染器永远不会拿到空指针。
    // 如果场景自己定义了 id="default"，就尊重场景里的那一份，不覆盖。
    if (!scene->getMaterial("default")) {
        scene->createSceneMaterial<LambertMaterial>("default", Color(0.8f));
    }

    const auto* objects = root->FirstChildElement("objects");
    if (!objects) {
        return fail("Expected <objects>");
    }

    for (const auto* node = objects->FirstChildElement("object");
         node; node = node->NextSiblingElement("object")) {
        Vec3f objectPosition, rotationDegrees;
        float scale;

        if (!ReadVec3(*node, "position", objectPosition)
            || !ReadVec3(*node, "rotationDegrees", rotationDegrees)
            || !ReadFloat(*node, "scale", scale)
            || scale <= 0.0f) {
            return fail("Missing or invalid object transform");
        }

        auto* object = scene->createSceneObj(
            objectPosition, glm::radians(rotationDegrees), scale);

        // 材质：写了 material="id" 就按名字取，没写就用内建默认材质。
        // 两种情况都会 set，渲染器那边不会再遇到空指针。
        Material* material = scene->getMaterial("default");
        if (const char* materialId = node->Attribute("material")) {
            material = scene->getMaterial(materialId);
            if (!material) {
                std::string error = "Unknown material id <"
                    + std::string(materialId) + ">";
                return fail(error.c_str());
            }
        }
        object->setObjMaterial(material);

        for (const auto* primitive = node->FirstChildElement();
             primitive; primitive = primitive->NextSiblingElement()) {
            const std::string_view type = primitive->Name();

            if (type == "triangle") {
                Vec3f p0, p1, p2;
                if (!ReadVec3(*primitive, "p0", p0)
                    || !ReadVec3(*primitive, "p1", p1)
                    || !ReadVec3(*primitive, "p2", p2)
                    || glm::length(glm::cross(p1 - p0, p2 - p0)) == 0.0f) {
                    return fail("Invalid triangle vertices");
                }
                object->CreatePrimitive<Triangle>(p0, p1, p2);
            } else if (type == "sphere" || type == "disk") {
                float radius;
                if (!ReadFloat(*primitive, "radius", radius) || radius <= 0.0f) {
                    return fail("Expected a positive radius");
                }

                if (type == "sphere") {
                    object->CreatePrimitive<Sphere>(radius);
                } else {
                    object->CreatePrimitive<Disk>(radius);
                }
            } else {
                return fail("Unknown primitive type");
            }
        }
    }

    // ---- 光源（可选） ----
    // <lights> 是 <objects> 的兄弟节点，里面可以放多个
    // <directional> / <point> / <spot>；整块不写就当作无光源场景
    const auto* lightsNode = root->FirstChildElement("lights");
    if (lightsNode) {
        std::string error;
        if (!LoadLights(*lightsNode, *scene, error)) {
            return fail(error.c_str());
        }
    }

    camera.Initialize(position, target, up, glm::radians(fovDegrees),
                      nearPlane, farPlane, width, height);
    scene->SetCamera(&camera);
    return scene;
}