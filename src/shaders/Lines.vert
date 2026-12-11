#version 460

struct LineVertex {
    vec4 position;
    vec4 color;
};

layout(set = 0, binding = 0) uniform CameraUniformDynamic {
    mat4 view;
    mat4 view_inv;
    mat4 proj;
    mat4 proj_inv;
} camera;

layout(std430, set = 1, binding = 0) readonly buffer Lines {
    LineVertex vertices[];
};

layout(location = 0) out vec4 outColor;

void main()
{
    LineVertex v = vertices[gl_VertexIndex];
    gl_Position = camera.proj * camera.view * vec4(v.position.xyz, 1.0);
    outColor = v.color;
}