struct SimParams {
    moveSpeed: f32,
    turnSpeed: f32,
    sensorAngle: f32,
    sensorOffsetDst: f32,
    decayRate: f32,
    diffuseRate: f32,
    width: f32,
    height: f32,
}

struct Agent {
    position: vec2<f32>,
    angle: f32,
    _pad: f32,
}

@group(0) @binding(0) var<uniform> params: SimParams;
@group(0) @binding(1) var<storage, read_write> agents: array<Agent>;
@group(0) @binding(2) var trailMapRead: texture_2d<f32>; // Читаем прошлый кадр
@group(0) @binding(3) var trailMapWrite: texture_storage_2d<rgba8unorm, write>; // Пишем новый кадр

// @group(1) @binding(0) var trailMapRead: texture_2d<f32>;
// @group(1) @binding(1) var trailMapWrite: texture_storage_2d<rgba8unorm, write>;

fn random(state: u32) -> u32 {
    var x = state;
    x = x ^ (x >> 16u);
    x = x * 0x7feb352du;
    x = x ^ (x >> 15u);
    x = x * 0x846ca68bu;
    x = x ^ (x >> 16u);
    return x;
}

fn sense(agent: Agent, sensorAngleOffset: f32) -> f32 {
    let sensorAngle = agent.angle + sensorAngleOffset;
    let sensorDir = vec2<f32>(cos(sensorAngle), sin(sensorAngle));
    let sensorPos = agent.position + sensorDir * params.sensorOffsetDst;
    
    let texCoord = vec2<i32>(i32(sensorPos.x), i32(sensorPos.y));

    if (texCoord.x < 0 || texCoord.x >= i32(params.width) ||
        texCoord.y < 0 || texCoord.y >= i32(params.height)) {
        return 0.0;
    }
    
    return textureLoad(trailMapRead, texCoord, 0).r;
}

@compute @workgroup_size(16, 16)
fn diffuse(@builtin(global_invocation_id) id: vec3<u32>) {
    let texCoord = vec2<i32>(id.xy);

    if (texCoord.x < 0 || texCoord.x >= i32(params.width) ||
        texCoord.y < 0 || texCoord.y >= i32(params.height)) {
        return;
    }

    var sum = vec4<f32>(0.0);
    for (var offsetX = -1; offsetX <= 1; offsetX++) {
        for (var offsetY = -1; offsetY <= 1; offsetY++) {
            let sampleCoord = texCoord + vec2<i32>(offsetX, offsetY);
            sum += textureLoad(trailMapRead, sampleCoord, 0);
        }
    }
    
    var blurredColor = sum / 9.0;
    let decayedColor = blurredColor * params.decayRate;

    textureStore(trailMapWrite, texCoord, decayedColor);
}

@compute @workgroup_size(64)
fn simulate(@builtin(global_invocation_id) id: vec3<u32>) {
    let index = id.x;
    if (index >= arrayLength(&agents)) { return; }

    var agent = agents[index];
    var state = random(id.x + 19283u); 
    
    // 1. СЕНСОРНЫЙ ЭТАП (Нюхаем след)
    let weightForward = sense(agent, 0.0);
    let weightLeft    = sense(agent, params.sensorAngle);
    let weightRight   = sense(agent, -params.sensorAngle);
    
    let randomSteerStrength = f32(random(state)) / 4294967295.0;

    // 2. ЛОГИКА ПОВОРОТА (Джефф Джонс)
    if (weightForward > weightLeft && weightForward > weightRight) {
        // Впереди вкуснее всего - идем прямо (не меняем угол)
    } else if (weightForward < weightLeft && weightForward < weightRight) {
        // Слева и справа одинаково вкусно - выбираем случайно
        if (randomSteerStrength > 0.5) {
            agent.angle += params.turnSpeed;
        } else {
            agent.angle -= params.turnSpeed;
        }
    } else if (weightRight > weightLeft) {
        // Справа вкуснее
        agent.angle -= params.turnSpeed;
    } else if (weightLeft > weightRight) {
        // Слева вкуснее
        agent.angle += params.turnSpeed;
    }

    // 3. ЭТАП ДВИЖЕНИЯ
    let direction = vec2<f32>(cos(agent.angle), sin(agent.angle));
    var newPos = agent.position + direction * params.moveSpeed;

    // 4. УМНАЯ ГРАНИЦА (Больше никаких смертей в углах)
    if (newPos.x < 0.0 || newPos.x >= params.width || newPos.y < 0.0 || newPos.y >= params.height) {
        // Если врезались, просто крутимся на месте!
        state = random(state);
        agent.angle = (f32(state) / 4294967295.0) * 6.2831853;
        // Не обновляем позицию, чтобы не прилипнуть к стене
        newPos = agent.position; 
    }

    agent.position = newPos;
    agents[index] = agent;

    let texCoord = vec2<i32>(i32(newPos.x), i32(newPos.y));
    textureStore(trailMapWrite, texCoord, vec4<f32>(1.0, 1.0, 1.0, 1.0)); 
}