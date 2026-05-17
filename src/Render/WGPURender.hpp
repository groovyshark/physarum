#pragma once

#include <webgpu/webgpu.hpp>
#ifdef __EMSCRIPTEN__
#  include <emscripten.h>
#endif // __EMSCRIPTEN__

class Window;

class WGPURender {
public:
    WGPURender() = default;
    ~WGPURender();

    bool init(const Window& window);
    void terminate();

    wgpu::TextureView beginFrame(); 
    void endFrame(wgpu::TextureView targetView);

    wgpu::Device getDevice() { return _device; }
    wgpu::Queue getQueue() { return _queue; }
    wgpu::TextureFormat getSurfaceFormat() { return _surfaceFormat; }

private:
    wgpu::Instance  _instance{nullptr};
    wgpu::Surface   _surface{nullptr};
    wgpu::Device    _device{nullptr};
    wgpu::Queue     _queue{nullptr};
    
    wgpu::TextureFormat _surfaceFormat {wgpu::TextureFormat::Undefined};

    std::unique_ptr<wgpu::ErrorCallback> _errorCallbackHandle;
};