#include "WGPURender.hpp"

#include <spdlog/spdlog.h>

#include "Window/Window.hpp"
#include "Utils/Utils.hpp"

WGPURender::~WGPURender() {
    terminate();
}

bool WGPURender::init(const Window& window) {
    _instance = wgpuCreateInstance(nullptr);
    if (!_instance) {
        spdlog::error("WGPURender::init: Failed to create WebGPU instance");
        return false;
    }

    _surface = window.createSurface(_instance);
    if (!_surface) {
        spdlog::error("WGPURender::init: Failed to create surface");
        return false;
    }

    wgpu::RequestAdapterOptions adapterOpts {};
    adapterOpts.compatibleSurface = _surface;
    wgpu::Adapter adapter = _instance.requestAdapter(adapterOpts);
    if (!adapter) {
        spdlog::error("WGPURender::init: Failed to request adapter");
        return false;
    }
    
    wgpu::DeviceDescriptor deviceDesc {};
    deviceDesc.label = "Physarum Device";
    deviceDesc.requiredFeatureCount = 0;
    deviceDesc.requiredLimits = nullptr;
    deviceDesc.defaultQueue.nextInChain = nullptr;
    deviceDesc.defaultQueue.label = "Physarum Default Queue";
    deviceDesc.deviceLostCallback = [](WGPUDeviceLostReason reason, char const* message, void* /* pUserData */) {
        spdlog::warn("Device lost: reason {} ({})", static_cast<uint32_t>(reason), message ? message : "no message");
    };

    _device = adapter.requestDevice(deviceDesc);
     if (!_device) {
        spdlog::error("WGPURender::init: Failed to request device");
        return false;
    }
    
    _errorCallbackHandle = _device.setUncapturedErrorCallback([](wgpu::ErrorType type, char const* message) {
        spdlog::warn("Uncaptured device error: type {} ({})", static_cast<uint32_t>(type), message ? message : "no message");
    });

    _queue = _device.getQueue();

    wgpu::SurfaceConfiguration config {};
    config.width = window.getWidth();
    config.height = window.getHeight();
    config.usage = wgpu::TextureUsage::RenderAttachment;
    
    _surfaceFormat = utils::getPreferredSurfaceFormat(adapter, _surface);
    config.format = _surfaceFormat;
    config.viewFormatCount = 0;
    config.viewFormats = nullptr;
    config.device = _device;
    config.presentMode = wgpu::PresentMode::Fifo;
    config.alphaMode = wgpu::CompositeAlphaMode::Auto;

    _surface.configure(config);
    adapter.release();
    
    return true;
}

void WGPURender::terminate() {
    if (_surface) {
        _surface.unconfigure();
    }
    if (_queue) {
        _queue.release();
        _queue = nullptr;
    }
    if (_device) {
        _device.release();
        _device = nullptr;
    }
    if (_surface) {
        _surface.release();
        _surface = nullptr;
    }
    if (_instance) {
        _instance.release();
        _instance = nullptr;
    }
}

wgpu::TextureView WGPURender::beginFrame() {
    wgpu::SurfaceTexture surfaceTexture;

    _surface.getCurrentTexture(&surfaceTexture);
    if (surfaceTexture.status != wgpu::SurfaceGetCurrentTextureStatus::Success) {
        return nullptr;
    }

    wgpu::Texture texture = surfaceTexture.texture;

    wgpu::TextureViewDescriptor viewDescriptor;
    viewDescriptor.label = "Surface texture view";
    viewDescriptor.format = texture.getFormat();
    viewDescriptor.dimension = wgpu::TextureViewDimension::_2D;
    viewDescriptor.baseMipLevel = 0;
    viewDescriptor.mipLevelCount = 1;
    viewDescriptor.baseArrayLayer = 0;
    viewDescriptor.arrayLayerCount = 1;
    viewDescriptor.aspect = wgpu::TextureAspect::All;

    wgpu::TextureView targetView = texture.createView(viewDescriptor);

#ifndef WEBGPU_BACKEND_WGPU
    if (surfaceTexture.texture) {
        wgpuTextureRelease(surfaceTexture.texture);
    }
#endif

    return targetView;
}

void WGPURender::endFrame(wgpu::TextureView targetView) {
    targetView.release();

#ifndef __EMSCRIPTEN__
    _surface.present();
#endif

#if defined(WEBGPU_BACKEND_DAWN)
    _device.tick(); 
#elif defined(WEBGPU_BACKEND_WGPU)
    _device.poll(false);
#endif
}