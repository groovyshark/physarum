#pragma once

#include <string>

#include <webgpu/webgpu.hpp>
#ifdef __EMSCRIPTEN__
#  include <emscripten.h>
#endif // __EMSCRIPTEN__

namespace utils {
    std::string loadShaderSource(const std::string& filepath);

    wgpu::ShaderModule createShaderModule(wgpu::Device device, const std::string& source);

    WGPUTextureFormat getPreferredSurfaceFormat(wgpu::Adapter adapter, wgpu::Surface surface);
}