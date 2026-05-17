#include "Simulation.hpp"

#include <vector>
#include <array>

#include <spdlog/spdlog.h>

#include "Agent.hpp"
#include "SimParams.hpp"
#include "Utils/Utils.hpp"

namespace {
    constexpr uint32_t COMPUTE_WORKGROUP_SIZE = 64;
    constexpr uint32_t DIFFUSE_WORKGROUP_SIZE = 16;
}

Simulation::~Simulation() {
    if (_agentBuffer) {
        _agentBuffer.release();
    }
    if (_paramsBuffer) {
        _paramsBuffer.release();
    }
    if (_computePipeline) {
        _computePipeline.release();
    }
    if (_diffusePipeline) {
        _diffusePipeline.release();
    }
}

bool Simulation::init(wgpu::Device device, uint32_t agentCount, uint32_t width, uint32_t height) {
    _device = device;
    _agentCount = agentCount;
    _width = width;
    _height = height;

    initBuffers();
    initPipeline();

    return true;
}

void Simulation::update(wgpu::CommandEncoder encoder) {
    wgpu::ComputePassDescriptor computePassDesc {};
    computePassDesc.label = "Compute Pass";

    wgpu::ComputePassEncoder computePass = encoder.beginComputePass(computePassDesc);

    auto& currentFrame = _frames[_frameIndex % 2];

    computePass.setPipeline(_diffusePipeline);
    computePass.setBindGroup(0, currentFrame.diffuseBindGroup, 0, nullptr);

    uint32_t groupCountX = (_width + DIFFUSE_WORKGROUP_SIZE - 1) / DIFFUSE_WORKGROUP_SIZE;
    uint32_t groupCountY = (_height + DIFFUSE_WORKGROUP_SIZE - 1) / DIFFUSE_WORKGROUP_SIZE;
    computePass.dispatchWorkgroups(groupCountX, groupCountY, 1);

    computePass.setPipeline(_computePipeline);
    computePass.setBindGroup(0, currentFrame.simulateBindGroup, 0, nullptr);

    uint32_t agentGroups = (_agentCount + COMPUTE_WORKGROUP_SIZE - 1) / COMPUTE_WORKGROUP_SIZE;
    computePass.dispatchWorkgroups(agentGroups, 1, 1);

    computePass.end();
    computePass.release();

    ++_frameIndex;
}

void Simulation::initBuffers() {
    std::vector<Agent> initialAgents(_agentCount);

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> distRadius(0.0f, _height * 0.4f); // Радиус спавна
    std::uniform_real_distribution<float> distAngle(0.0f, 3.14159f * 2.0f);

    float centerX = _width / 2.0f;
    float centerY = _height / 2.0f;

    for (auto& agent : initialAgents) {
        float r = distRadius(rng);
        float theta = distAngle(rng);
        
        // Распределяем в круге
        agent.position[0] = centerX + r * std::cos(theta);
        agent.position[1] = centerY + r * std::sin(theta);
        
        // Заставляем их смотреть от центра (либо внутрь, как тебе больше нравится)
        agent.angle = theta; // Смотрят наружу
    }

    wgpu::BufferDescriptor agentBufDesc {};
    agentBufDesc.label = "Agent Buffer";
    agentBufDesc.size = initialAgents.size() * sizeof(Agent);
    agentBufDesc.usage = wgpu::BufferUsage::Storage | wgpu::BufferUsage::CopyDst;

    _agentBuffer = _device.createBuffer(agentBufDesc);

    _device.getQueue().writeBuffer(_agentBuffer, 0, initialAgents.data(), agentBufDesc.size);

    SimParams params = {
        1.0f,          // moveSpeed 
        0.4f,          // turnSpeed 
        0.35f,         // sensorAngle
        15.0f,         // sensorOffsetDst
        0.95f,         // decayRate
        3.0f,          // diffuseRate
        static_cast<float>(_width),  // width
        static_cast<float>(_height)  // height
    };

    wgpu::BufferDescriptor paramsBufDesc = {};
    paramsBufDesc.label = "Simulation Params Buffer";
    paramsBufDesc.size = sizeof(SimParams);
    paramsBufDesc.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;

    _paramsBuffer = _device.createBuffer(paramsBufDesc);

    wgpu::TextureDescriptor texDesc {};
    texDesc.label = "Trail Map Texture";
    texDesc.dimension = wgpu::TextureDimension::_2D;
    texDesc.size = { _width, _height, 1 };
    texDesc.format = wgpu::TextureFormat::RGBA8Unorm;
    texDesc.mipLevelCount = 1;
    texDesc.sampleCount = 1;
    texDesc.usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding;
    
    int framesSize = static_cast<int>(_frames.size());
    for (int i = 0; i < framesSize; ++i) {
        texDesc.label = (std::string("Trail Map ") + std::to_string(i)).c_str();
        _frames[i].texture = _device.createTexture(texDesc);
        
        wgpu::TextureViewDescriptor viewDesc = {};
        viewDesc.label = std::format("Trail Map View {}", i).c_str();
        viewDesc.format = texDesc.format;
        viewDesc.dimension = wgpu::TextureViewDimension::_2D;
        viewDesc.baseMipLevel = 0;
        viewDesc.mipLevelCount = 1;
        viewDesc.baseArrayLayer = 0;
        viewDesc.arrayLayerCount = 1;
        viewDesc.aspect = wgpu::TextureAspect::All;

        _frames[i].view = _frames[i].texture.createView(viewDesc);
    }

    _device.getQueue().writeBuffer(_paramsBuffer, 0, &params, paramsBufDesc.size);
}

void Simulation::initPipeline() {
    std::string shaderSource = utils::loadShaderSource("shaders/compute.wgsl");
    if (shaderSource.empty()) {
        spdlog::error("Simulation::initPipeline: Failed to load shader source");
        return;
    }

    wgpu::ShaderModule computeModule = utils::createShaderModule(_device, shaderSource);

    wgpu::ComputePipelineDescriptor pipelineDesc {};
    pipelineDesc.label = "Simulation Pipeline";
    pipelineDesc.compute.module = computeModule;

    pipelineDesc.compute.entryPoint = "simulate";
    _computePipeline = _device.createComputePipeline(pipelineDesc);

    pipelineDesc.compute.entryPoint = "diffuse";
    _diffusePipeline = _device.createComputePipeline(pipelineDesc);

    computeModule.release();

    for (int i = 0; i < 2; ++i) {
        int readIdx = i;
        int writeIdx = (i + 1) % 2;

        std::array<wgpu::BindGroupEntry, 3> diffEntries;
        diffEntries[0].binding = 0; 
        diffEntries[0].buffer = _paramsBuffer; 
        diffEntries[0].size = WGPU_WHOLE_SIZE;
        
        diffEntries[1].binding = 2; 
        diffEntries[1].textureView = _frames[readIdx].view;
        
        diffEntries[2].binding = 3; 
        diffEntries[2].textureView = _frames[writeIdx].view;

        wgpu::BindGroupDescriptor diffBgDesc = {};
        diffBgDesc.label = "Diffuse Bind Group";
        diffBgDesc.layout = _diffusePipeline.getBindGroupLayout(0);
        diffBgDesc.entryCount = diffEntries.size();
        diffBgDesc.entries = diffEntries.data();
        
        _frames[i].diffuseBindGroup = _device.createBindGroup(diffBgDesc);


        std::array<wgpu::BindGroupEntry, 4> simEntries;
        simEntries[0].binding = 0; 
        simEntries[0].buffer = _paramsBuffer; 
        simEntries[0].size = WGPU_WHOLE_SIZE;
        
        simEntries[1].binding = 1; 
        simEntries[1].buffer = _agentBuffer; 
        simEntries[1].size = WGPU_WHOLE_SIZE;

        simEntries[2].binding = 2; 
        simEntries[2].textureView = _frames[readIdx].view;
        
        simEntries[3].binding = 3; 
        simEntries[3].textureView = _frames[writeIdx].view;

        wgpu::BindGroupDescriptor simBgDesc = {};
        simBgDesc.label = "Simulate Bind Group";
        simBgDesc.layout = _computePipeline.getBindGroupLayout(0);
        simBgDesc.entryCount = simEntries.size();
        simBgDesc.entries = simEntries.data();
        
        _frames[i].simulateBindGroup = _device.createBindGroup(simBgDesc);
    }
}