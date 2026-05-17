#include "TrailRender.hpp"

#include <spdlog/spdlog.h>

#include "Utils/Utils.hpp"

bool TrailRenderer::init(wgpu::Device device, wgpu::TextureFormat format, 
                          wgpu::TextureView view0, wgpu::TextureView view1) {
    std::string renderSource = utils::loadShaderSource("shaders/render.wgsl");
    if (renderSource.empty()) {
        spdlog::error("TrailRenderer::init: Failed to load render shader source");
        return false;
    }

    wgpu::ShaderModule renderModule = utils::createShaderModule(device, renderSource);

    wgpu::RenderPipelineDescriptor pipelineDesc {};
    pipelineDesc.label = "Trail Render Pipeline";
    // pipelineDesc.layout = nullptr;
    // vertex
    pipelineDesc.vertex.module = renderModule;
    pipelineDesc.vertex.entryPoint = "vs_main";
    pipelineDesc.vertex.bufferCount = 0;
    // pipelineDesc.vertex.buffers = nullptr;
    
    // fragment
    wgpu::ColorTargetState colorTarget {};
    colorTarget.format = format;
    colorTarget.blend = nullptr;
    colorTarget.writeMask = wgpu::ColorWriteMask::All;

    wgpu::FragmentState fragmentState = {};
    fragmentState.module = renderModule;
    fragmentState.entryPoint = "fs_main";
    fragmentState.targetCount = 1;
    fragmentState.targets = &colorTarget;

    pipelineDesc.fragment = &fragmentState;
    // pipelineDesc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
    pipelineDesc.multisample.count = 1;
    pipelineDesc.multisample.mask = 0xFFFFFFFF;
    pipelineDesc.multisample.alphaToCoverageEnabled = false;

    _pipeline = device.createRenderPipeline(pipelineDesc);

    renderModule.release();

    std::array<wgpu::TextureView, 2> views { view0, view1 };

    for (size_t i = 0; i < views.size(); ++i) {
        wgpu::BindGroupEntry renderBgEntry {};
        renderBgEntry.binding = 0;
        renderBgEntry.textureView = views[i];

        wgpu::BindGroupDescriptor renderBgDesc = {};
        renderBgDesc.layout = _pipeline.getBindGroupLayout(0);
        renderBgDesc.entryCount = 1;
        renderBgDesc.entries = &renderBgEntry;

        _bindGroups[i] = device.createBindGroup(renderBgDesc);
    }

     return true;
}

void TrailRenderer::draw(wgpu::RenderPassEncoder& pass, int frameIndex) {
    pass.setPipeline(_pipeline);
    
    int currentWriteMap = frameIndex % 2;
    pass.setBindGroup(0, _bindGroups[currentWriteMap], 0, nullptr);
    
    pass.draw(3, 1, 0, 0);
}