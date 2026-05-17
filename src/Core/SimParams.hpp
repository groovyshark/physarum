#pragma once

struct alignas(16) SimParams {
    float moveSpeed;
    float turnSpeed;
    float sensorAngle;
    float sensorOffsetDst;

    float decayRate;
    float diffuseRate;

    float width;
    float height;
};