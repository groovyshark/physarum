#pragma once

#include "Window/Window.hpp"

#include "Render/WGPURender.hpp"
#include "Render/TrailRender.hpp"

#include "Core/Simulation.hpp"

class App {
public:
    App() = default;
    ~App() = default;

    bool init();
    void run();

private:
    void update();
    void draw();

private:
    Window _window;
    WGPURender _wgpuRender;

    Simulation _simulation;
    TrailRenderer _trailRenderer;
};