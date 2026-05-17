#include "Window.hpp"

#include <glfw3webgpu.h>
#include <spdlog/spdlog.h>

Window::~Window() {
    terminate();
}

bool Window::init(uint32_t width, uint32_t height, const std::string& title) {
    if (!glfwInit()) {
        spdlog::error("Window::init: Failed to initialize GLFW");
        return false;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    _window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!_window) {
        spdlog::error("Window::init: Failed to create GLFW window");

        glfwTerminate();
        return false;
    }

    _width = width;
    _height = height;

    return true;
}

void Window::terminate() {
    if (_window) {
        glfwDestroyWindow(_window);
        _window = nullptr;
    }
    glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(_window);
}

void Window::pollEvents() {
    glfwPollEvents();
}

wgpu::Surface Window::createSurface(wgpu::Instance instance) const {
    return glfwGetWGPUSurface(instance, _window);
}