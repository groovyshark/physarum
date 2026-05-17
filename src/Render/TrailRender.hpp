#pragma once

#include <webgpu/webgpu.hpp>
#ifdef __EMSCRIPTEN__
#  include <emscripten.h>
#endif // __EMSCRIPTEN__

class TrailRenderer {
public:
    TrailRenderer() = default;
    ~TrailRenderer() = default;

    bool init(wgpu::Device device, wgpu::TextureFormat format, 
              wgpu::TextureView view0, wgpu::TextureView view1);
              
    void draw(wgpu::RenderPassEncoder& pass, int frameIndex);

private:
    wgpu::RenderPipeline _pipeline{nullptr};
    
    std::array<wgpu::BindGroup, 2> _bindGroups;
};