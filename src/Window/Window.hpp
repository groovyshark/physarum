#pragma once

#include <string>

#include <webgpu/webgpu.hpp>
#include <GLFW/glfw3.h>

class Window {
public:
    Window() = default;
    ~Window();

    bool init(uint32_t width, uint32_t height, const std::string& title);
    void terminate();
    
    bool shouldClose() const;
    void pollEvents();

    wgpu::Surface createSurface(wgpu::Instance instance) const;

    uint32_t getWidth() const { return _width; }
    uint32_t getHeight() const { return _height; }

private:
    GLFWwindow* _window = nullptr;

    uint32_t _width = 0;
    uint32_t _height = 0;
};