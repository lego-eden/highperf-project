#version 460

struct Particle {
    vec4 position; // xyz = center, w = ?
    vec4 velocity;
};

layout (set = 0, binding = 0) uniform CameraUniformDynamic {
    mat4 view;
    mat4 view_inv;
    mat4 proj;
    mat4 proj_inv;
} camera;

layout (std430, set = 1, binding = 0) readonly buffer Particles {
    Particle particles[];
};

layout (push_constant) uniform RenderPushConstant {
    uint readBuf;
} pushConstant;

layout (location = 0) in vec2 inCoord;
layout (location = 0) out vec4 outColor;

const float POS_INF = uintBitsToFloat(0x7F800000u);

const int STEP_COUNT = 32;

void main() {
    vec2 ndc = inCoord * 2.0 - 1.0;
    vec4 viewPos = camera.proj_inv * vec4(ndc, 0.5, 1.0);
    viewPos /= viewPos.w;  // <<<< den jäveln igen

    vec3 rayOrigin = camera.view_inv[3].xyz;
    vec3 rayDir = normalize((camera.view_inv * vec4(viewPos.xyz, 0.0)).xyz);

    vec3 particleColor = vec3(0.2, 0.2, 0.8);  // Per Particle in future?
    float particleSizeSquared = 0.00001;

    vec3 rayPos = rayOrigin;
    vec3 totalColor = vec3(0.0);

    int pCount = particles.length() / 2;
    int readOffset = int(pushConstant.readBuf) * pCount;

    for (int i = 0; i < STEP_COUNT; i++) {
        float stepDistSquared = POS_INF;

        for (int j = 0; j < pCount; j++) {
            vec3 pPos = particles[readOffset + j].position.xyz;
            vec3 d = rayPos - pPos;
            float distSquared = dot(d, d);

            if (distSquared <= particleSizeSquared) {
                outColor = vec4(1.0);
                return;
            }

            totalColor += particleColor * exp(-distSquared) * 0.01;

            stepDistSquared = min(stepDistSquared, distSquared);
        }

        float stepDist = max(sqrt(stepDistSquared), 0.02);
        rayPos += rayDir * stepDist;
    }

    outColor = vec4(totalColor, 1.0);
}