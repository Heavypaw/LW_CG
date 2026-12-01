#version 450

layout(location = 0) in vec3 in_world_position;
layout(location = 1) in vec3 in_world_normal;
layout(location = 2) in vec2 in_uv; // Получаем UV
layout(location = 0) out vec4 out_color;

layout(std140, set = 0, binding = 0) uniform SceneUniforms {
    mat4 view_projection;
    vec4 camera_position;
    vec4 ambient_color;
    vec4 directional_direction;
    vec4 directional_color;
    vec4 counts;
} scene;

layout(std140, set = 1, binding = 0) uniform ModelUniforms {
    mat4 model;
    vec4 specular_color;
} model_uniforms;

// <-- НОВОЕ: Объявляем сэмплер для текстуры
layout(set = 1, binding = 1) uniform sampler2D tex_sampler;

struct PointLight { vec4 position; vec4 color; vec4 params; };
struct SpotLight { vec4 position; vec4 direction; vec4 color; vec4 params; };
layout(std430, set = 0, binding = 1) buffer PointLightsBuffer { PointLight point_lights[]; };
layout(std430, set = 0, binding = 2) buffer SpotLightsBuffer { SpotLight spot_lights[]; };

vec3 blinn_phong(vec3 N, vec3 L, vec3 V, vec3 intensity, vec3 albedo, vec3 spec_color, float shininess) {
    float NdotL = max(dot(N, L), 0.0);
    vec3 H = normalize(L + V);
    float NdotH = max(dot(N, H), 0.0);
    float spec = pow(NdotH, shininess);
    return intensity * (albedo * NdotL + spec_color * spec);
}

void main() {
    vec3 N = normalize(in_world_normal);
    vec3 V = normalize(scene.camera_position.xyz - in_world_position);
    
    // <-- НОВОЕ: Берем альбедо из текстуры
    vec3 albedo = texture(tex_sampler, in_uv).rgb; 
    
    vec3 spec_color = model_uniforms.specular_color.rgb;
    float shininess = model_uniforms.specular_color.w;

    vec3 result = scene.ambient_color.rgb * albedo; // Используем цвет из текстуры

    // (Далее идет расчет света Directional, Point, Spot без изменений, он использует переменную albedo)
    // ... (код света Directional)
    // ... (код света Point)
    // ... (код света Spot)
    
    out_color = vec4(result, 1.0);
}