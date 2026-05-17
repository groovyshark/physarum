@vertex
fn vs_main(@builtin(vertex_index) in_vertex_index: u32) -> @builtin(position) vec4<f32> {
    // Координаты гигантского треугольника, который накроет весь экран
    var pos = array<vec2<f32>, 3>(
        vec2<f32>(-1.0, -1.0),
        vec2<f32>( 3.0, -1.0),
        vec2<f32>(-1.0,  3.0)
    );
    return vec4<f32>(pos[in_vertex_index], 0.0, 1.0);
}

@group(0) @binding(0) var trailMap: texture_2d<f32>;

@fragment
fn fs_main(@builtin(position) pos: vec4<f32>) -> @location(0) vec4<f32> {
    // pos.xy хранит текущие координаты пикселя экрана. 
    // Мы просто берем цвет из нашей текстуры-холста по тем же координатам!
    let texCoord = vec2<i32>(pos.xy);
    return textureLoad(trailMap, texCoord, 0);
}