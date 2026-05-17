#include "App.hpp"

#include <spdlog/spdlog.h>

#include "Utils/Utils.hpp"

namespace {
    constexpr uint32_t AGENT_COUNT = 100000;
}

bool App::init() {
    if (!_window.init(1920, 1080, "Physarum")) {
        spdlog::error("App::init: Failed to initialize window");
        return false;
    }

    if (!_wgpuRender.init(_window)) {
        spdlog::error("App::init: Failed to initialize WGPURender");
        return false;
    }

    if (!_simulation.init(_wgpuRender.getDevice(), AGENT_COUNT, _window.getWidth(), _window.getHeight())) {
        spdlog::error("App::init: Failed to initialize simulation");
        return false;
    }

    if (!_trailRenderer.init(
        _wgpuRender.getDevice(), 
        _wgpuRender.getSurfaceFormat(), 
        _simulation.getTrailMapView(0), 
        _simulation.getTrailMapView(1))) 
    {
        spdlog::error("App::init: Failed to initialize trail renderer");
        return false;
    }

    return true;
}

void App::run() {
    while (!_window.shouldClose()) {
        update();
        draw();
    }
}

void App::update() {
    _window.pollEvents();
    // Здесь позже будет логика обновления (таймеры, инпут)
}

void App::draw() {
    wgpu::TextureView targetView = _wgpuRender.beginFrame();
    if (!targetView) return;

    wgpu::CommandEncoderDescriptor encoderDesc {};
    encoderDesc.label = "Main Command Encoder";
    wgpu::CommandEncoder encoder = _wgpuRender.getDevice().createCommandEncoder(encoderDesc);

    _simulation.update(encoder);

    wgpu::RenderPassColorAttachment renderPassColorAttachment {};
    renderPassColorAttachment.view = targetView;
    renderPassColorAttachment.resolveTarget = nullptr;
    renderPassColorAttachment.loadOp = wgpu::LoadOp::Clear;
    renderPassColorAttachment.storeOp = wgpu::StoreOp::Store;
    renderPassColorAttachment.clearValue = wgpu::Color{ 0.1, 0.1, 0.1, 1.0 }; 
#ifndef WEBGPU_BACKEND_WGPU
    renderPassColorAttachment.depthSlice = WGPU_DEPTH_SLICE_UNDEFINED;
#endif 

    wgpu::RenderPassDescriptor renderPassDesc {};
    renderPassDesc.colorAttachmentCount = 1;
    renderPassDesc.colorAttachments = &renderPassColorAttachment;
    renderPassDesc.depthStencilAttachment = nullptr;
    renderPassDesc.timestampWrites = nullptr;

    wgpu::RenderPassEncoder renderPass = encoder.beginRenderPass(renderPassDesc);

    _trailRenderer.draw(renderPass, _simulation.getFrameIndex());

    renderPass.end();
    renderPass.release();

    wgpu::CommandBufferDescriptor cmdBufferDescriptor {};
    cmdBufferDescriptor.label = "Main Command Buffer";
    wgpu::CommandBuffer command = encoder.finish(cmdBufferDescriptor);
    encoder.release();

    _wgpuRender.getQueue().submit(1, &command);
    command.release();

    _wgpuRender.endFrame(targetView);
}