#include "Utils.hpp"

#include <fstream>
#include <sstream>

#include <spdlog/spdlog.h>

namespace utils {

std::string loadShaderSource(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        spdlog::error("loadShaderSource: Failed to open shader file: {}", path);
        return "";
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::string buffer;
    buffer.resize(size);

    if (file.read(buffer.data(), size)) {
        return buffer;
    }

    spdlog::error("loadShaderSource: Failed to read shader file: {}", path);
    return buffer;
}

wgpu::ShaderModule createShaderModule(wgpu::Device device, const std::string& source) {
    if (source.empty()) {
        spdlog::error("createShaderModule: Shader source is empty");
        return nullptr;
    }

    WGPUShaderModuleWGSLDescriptor wgslDesc {};
    wgslDesc.chain.next = nullptr;
    wgslDesc.chain.sType = WGPUSType_ShaderModuleWGSLDescriptor;
    wgslDesc.code = source.c_str();

    wgpu::ShaderModuleDescriptor descriptor {};
    descriptor.nextInChain = &wgslDesc.chain;
    descriptor.label = "Compute Shader Module";

    return device.createShaderModule(descriptor);
}

WGPUTextureFormat getPreferredSurfaceFormat(wgpu::Adapter adapter, wgpu::Surface surface) {
    wgpu::SurfaceCapabilities capabilities {};
    surface.getCapabilities(adapter, &capabilities);
    
    return capabilities.formats[0];
}

}