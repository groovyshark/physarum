#pragma once

#include <vector>
#include <random>

#include <webgpu/webgpu.hpp>
#ifdef __EMSCRIPTEN__
#  include <emscripten.h>
#endif // __EMSCRIPTEN__

#include "PingPongFrame.hpp"

class Simulation {
public:
    Simulation() = default;
    ~Simulation();

    bool init(wgpu::Device device, uint32_t agentCount, uint32_t width, uint32_t height);
    
    void update(wgpu::CommandEncoder encoder);

    int getFrameIndex() const { return _frameIndex; }
    wgpu::TextureView getTrailMapView(int index) const { return _frames[index].view; }

private:
    void initBuffers();
    void initPipeline();

private:
    wgpu::Device _device{nullptr};
    uint32_t _agentCount{0};
    
    wgpu::Buffer _agentBuffer{nullptr};
    wgpu::Buffer _paramsBuffer{nullptr};

    wgpu::ComputePipeline _computePipeline{nullptr};
    wgpu::ComputePipeline _diffusePipeline{nullptr};

    std::array<PingPongFrame, 2> _frames;

    int _frameIndex{0};
    uint32_t _width{0}, _height{0};
};