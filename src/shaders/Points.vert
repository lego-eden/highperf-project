#version 460

struct Particle {
    vec4 position;
    vec4 velocity;
};

layout(set = 0, binding = 0) uniform CameraUniformDynamic {
    mat4 view;
    mat4 view_inv;
    mat4 proj;
    mat4 proj_inv;
} camera;

layout(std430, set = 1, binding = 0) readonly buffer Particles {
    Particle particles[];
};

layout(push_constant) uniform RenderPushConstant {
    float pointSize;
    uint particleCount;
    uint readBuf;
} pushConstant;

layout(location = 0) out vec3 outColor;

void main() {
    uint idx = pushConstant.readBuf * pushConstant.particleCount + uint(gl_VertexIndex);
    Particle p = particles[idx];

    vec4 viewPos = camera.view * vec4(p.position.xyz, 1.0);

    gl_Position = camera.proj * viewPos;
    gl_PointSize = pushConstant.pointSize / max(-viewPos.z, 0.1);

    outColor = vec3(1.0);
}