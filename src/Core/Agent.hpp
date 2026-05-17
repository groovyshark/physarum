#pragma once

#include <cstdint>

struct alignas(16) Agent {
    float position[2];
    float angle;
};