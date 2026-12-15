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

vec3 massToColor(float mass) {
    float logMass = log2(mass);

    vec3 red = vec3(1.00, 0.38, 0.15); // M-type
    vec3 amber = vec3(1.00, 0.78, 0.50); // K-type
    vec3 white = vec3(1.00, 0.97, 0.92); // G/F-type
    vec3 blue = vec3(0.55, 0.75, 1.00); // B/O-type

    vec3 color = mix(red, amber, smoothstep(-3.64, -0.7, logMass));
    color = mix(color, white, smoothstep(-0.7, 0.3, logMass));
    color = mix(color, blue, smoothstep(0.3, 4.0, logMass));
    return color;
}

void main() {
    uint idx = pushConstant.readBuf * pushConstant.particleCount + uint(gl_VertexIndex);
    Particle p = particles[idx];

    vec4 viewPos = camera.view * vec4(p.position.xyz, 1.0);

    gl_Position = camera.proj * viewPos;

    float mass = p.position.w;
    float sizeScale = pow(mass, 0.35);
    gl_PointSize = clamp((pushConstant.pointSize * sizeScale) / max(-viewPos.z, 0.1), 1.0, 64.0);

    outColor = massToColor(mass);
}