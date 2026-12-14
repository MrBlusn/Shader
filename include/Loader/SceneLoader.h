#pragma once

#include <Shader/Scene.h>
#include <memory>

std::unique_ptr<Scene> LoadScene(
    const char* path, Camera& camera, int width, int height);