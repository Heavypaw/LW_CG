#version 450

layout(location = 0) in vec3 in_world_position;
layout(location = 1) in vec3 in_world_normal;
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec4 out_color;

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
    vec4 specular_color;
} model_uniforms;

layout(set = 1, binding = 1) uniform sampler2D tex_sampler;
layout(set = 1, binding = 2) uniform sampler2DShadow shadow_sampler;

struct PointLight {
    vec4 position;
    vec4 color;
    vec4 params;
};

struct SpotLight {
    vec4 position;
    vec4 direction;
    vec4 color;
    vec4 params;
};

layout(std430, set = 0, binding = 1) readonly buffer PointLightsBuffer {
    PointLight point_lights[];
};

layout(std430, set = 0, binding = 2) readonly buffer SpotLightsBuffer {
    SpotLight spot_lights[];
};

vec3 blinn_phong(
    vec3 N,
    vec3 L,
    vec3 V,
    vec3 intensity,
    vec3 albedo,
    vec3 spec_color,
    float shininess
) {
    float NdotL = max(dot(N, L), 0.0);

    vec3 H = normalize(L + V);
    float NdotH = max(dot(N, H), 0.0);

    float spec = pow(NdotH, shininess);

    return intensity * (albedo * NdotL + spec_color * spec);
}


// Возвращает 1.0, если точка освещена, и 0.0, если находится в тени.
// Сравнение глубины выполняется аппаратно через sampler2DShadow.
float calculate_shadow(vec3 world_position) {
    vec4 light_clip =
        scene.light_view_projection * vec4(world_position, 1.0);

    if (light_clip.w <= 0.0) {
        return 1.0;
    }

    vec3 light_ndc = light_clip.xyz / light_clip.w;
    vec2 shadow_uv = light_ndc.xy * 0.5 + 0.5;

    // За пределами карты теней считаем точку освещённой.
    if (light_ndc.z <= 0.0 || light_ndc.z >= 1.0 ||
        any(lessThan(shadow_uv, vec2(0.0))) ||
        any(greaterThan(shadow_uv, vec2(1.0)))) {
        return 1.0;
    }

    // Небольшой bias в пространстве глубины дополнительно снижает acne.
    float reference_depth = light_ndc.z - 0.0005;
    const float shadow_map_size = 2048.0;
    vec2 texel_size = vec2(1.0 / shadow_map_size);

    // Простая PCF-фильтрация 3x3 смягчает края тени.
    float visibility = 0.0;

    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            vec2 offset = vec2(float(x), float(y)) * texel_size;
            visibility += texture(
                shadow_sampler,
                vec3(shadow_uv + offset, reference_depth)
            );
        }
    }

    return visibility / 9.0;
}

void main() {
    vec3 N = normalize(in_world_normal);
    vec3 V = normalize(scene.camera_position.xyz - in_world_position);

    vec3 albedo = texture(tex_sampler, in_uv).rgb;

    vec3 spec_color = model_uniforms.specular_color.rgb;
    float shininess = model_uniforms.specular_color.w;

    // Ambient
    vec3 result = scene.ambient_color.rgb * albedo;

    // Directional Light
    {
        vec3 L = normalize(-scene.directional_direction.xyz);

        vec3 intensity =
            scene.directional_color.rgb * scene.directional_color.w;

        vec3 directional_contribution = blinn_phong(
            N, L, V, intensity,
            albedo, spec_color, shininess
        );

        float shadow_visibility = calculate_shadow(in_world_position);
        result += directional_contribution * shadow_visibility;
    }

    // Point Lights
    int point_count = int(scene.counts.x);

    for (int i = 0; i < point_count; ++i) {
        vec3 to_light =
            point_lights[i].position.xyz - in_world_position;

        float d = length(to_light);
        vec3 L = to_light / max(d, 1e-4);

        float atten =
            point_lights[i].color.w / (d * d + 1.0);

        if (d > point_lights[i].params.x) {
            atten = 0.0;
        }

        result += blinn_phong(
            N, L, V,
            point_lights[i].color.rgb * atten,
            albedo, spec_color, shininess
        );
    }

    // Spot Lights
    int spot_count = int(scene.counts.y);

    for (int i = 0; i < spot_count; ++i) {
        vec3 to_light =
            spot_lights[i].position.xyz - in_world_position;

        float d = length(to_light);
        vec3 L = to_light / max(d, 1e-4);

        vec3 spot_dir =
            normalize(spot_lights[i].direction.xyz);

        float cos_inner = max(
            spot_lights[i].params.y,
            spot_lights[i].params.z
        );

        float cos_outer = min(
            spot_lights[i].params.y,
            spot_lights[i].params.z
        );

        float cos_angle = dot(-L, spot_dir);

        float denom = max(cos_inner - cos_outer, 1e-4);

        float spot_factor = clamp(
            (cos_angle - cos_outer) / denom,
            0.0, 1.0
        );

        float atten =
            spot_lights[i].color.w / (d * d + 1.0);

        if (d > spot_lights[i].params.x) {
            atten = 0.0;
        }

        result += blinn_phong(
            N, L, V,
            spot_lights[i].color.rgb * atten * spot_factor,
            albedo, spec_color, shininess
        );
    }

    out_color = vec4(result, 1.0);
}
