#pragma once

#include <webgpu/webgpu.hpp>
#ifdef __EMSCRIPTEN__
#  include <emscripten.h>
#endif // __EMSCRIPTEN__


struct PingPongFrame {
    wgpu::Texture texture;
    wgpu::TextureView view;
    wgpu::BindGroup diffuseBindGroup;
    wgpu::BindGroup simulateBindGroup;
};