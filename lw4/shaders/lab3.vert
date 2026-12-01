#version 450

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv; // Получаем UV

layout(location = 0) out vec3 out_world_position;
layout(location = 1) out vec3 out_world_normal;
layout(location = 2) out vec2 out_uv; // Передаем UV дальше

layout(std140, set = 0, binding = 0) uniform SceneUniforms {
    mat4 view_projection;
    mat4 light_view_projection;

    vec4 camera_position;
    vec4 ambient_color;
    vec4 directional_direction;
    vec4 directional_color;
    vec4 counts;
} scene;

layout(std140, set = 1, binding = 0) uniform ModelUniforms {
    mat4 model;
    vec4 specular_color; // Альбедо убрано
} model_uniforms;

void main() {
    vec4 world_pos = model_uniforms.model * vec4(in_position, 1.0);
    out_world_position = world_pos.xyz;

    mat3 normal_matrix = mat3(transpose(inverse(model_uniforms.model)));
    out_world_normal = normal_matrix * in_normal;

    out_uv = in_uv; // <-- Передаем
    gl_Position = scene.view_projection * world_pos;
}