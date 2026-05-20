#version 460

layout (location=0) in vec3 normal;
layout (location=1) in vec4 tangent;
layout (location=2) in vec3 color;
layout (location=3) in vec2 texcoord0;
layout (location=4) in vec2 texcoord1;

layout(set = 2, binding = 0) uniform sampler2D albedo_tex;
layout(set = 2, binding = 1) uniform sampler2D normal_tex;

layout(std140, set = 3, binding = 0) uniform UniformBlock {
    float normal_scale;
};

layout (location=0) out vec4 out_color;

const vec3 light_position = vec3(10.0, 8.0, -3.0);
const vec3 sunlight_color = vec3(1.0);
const vec3 ambient_color = vec3(0.1);

vec3 brdf(vec3 albedo, vec3 norm) {
    vec3 world_light_vector = normalize(light_position);
    vec3 sunlight = sunlight_color*clamp(dot(world_light_vector, norm), 0.0, 1.0);

    vec3 ambient = ambient_color;

    vec3 result = albedo;
    result *= ambient + sunlight;

    return result;
}

void main() {

    vec4 albedo_data = texture(albedo_tex, texcoord0);
    vec3 albedo = albedo_data.rgb;
    float transparency = albedo_data.a;

    vec3 normal_data = texture(normal_tex, texcoord0).rgb;
    normal_data = normal_data*2.0 - 1.0;
    normal_data.xy *= normal_scale;
    vec3 t = normalize(tangent.xyz);
    vec3 n = normalize(normal);
    vec3 b = cross(t, n)*tangent.w;
    mat3 tbn = mat3(t, b, n);
    vec3 calculated_normal = normalize(tbn*normal_data);

    vec3 final_color = brdf(albedo, calculated_normal);
    out_color = vec4(final_color, 1.0);

    //out_color = vec4(n*0.5 + 0.5, 1.0);
    //out_color = albedo_data;
    //out_color = vec4(t*0.5 + 0.5, 1.0);
    //out_color = vec4(calculated_normal*0.5 + 0.5, 1.0);
}