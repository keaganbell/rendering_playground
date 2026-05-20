#version 460

layout (location=0) in vec3 v_position;
layout (location=1) in vec3 v_normal;
layout (location=2) in vec4 v_tangent;
layout (location=3) in vec3 v_color;
layout (location=4) in vec2 v_texcoord0;
layout (location=5) in vec2 v_texcoord1;

layout(std140, set = 1, binding = 0) uniform UniformBlock {
    mat4 model_view_matrix;
    mat4 projection_matrix;
};

layout (location=0) out vec3 normal;
layout (location=1) out vec4 tangent;
layout (location=2) out vec3 color;
layout (location=3) out vec2 texcoord0;
layout (location=4) out vec2 texcoord1;

void main() {
    gl_Position = projection_matrix*model_view_matrix*vec4(v_position, 1.0);
    normal = v_normal;
    tangent = v_tangent;
    color = v_color;
    texcoord0 = v_texcoord0;
    texcoord1 = v_texcoord1;
}