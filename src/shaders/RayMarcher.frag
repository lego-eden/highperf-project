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

layout (location = 0) in vec2 inCoord;
layout (location = 0) out vec4 outColor;

const float POS_INF = uintBitsToFloat(0x7F800000u);

const int STEP_COUNT = 32;

float distanceSquared(vec4 a, vec4 b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return (dx * dx) + (dy * dy) + (dz * dz);
}

void main() {
    vec2 ndc = inCoord * 2.0 - 1.0;
    vec4 viewPos = camera.proj_inv * vec4(ndc, 0.5, 1.0);
    viewPos /= viewPos.w;  // <<<< den jäveln igen

    vec4 rayOrigin = vec4(camera.view_inv[3].xyz, 1.0);
    vec3 rayDir = normalize((camera.view_inv * vec4(viewPos.xyz, 0.0)).xyz);

    vec3 particleColor = vec3(0.2, 0.2, 0.8);   // Per Particle in future?

    vec4 rayPos = rayOrigin;
    float minDistance = POS_INF;
    vec3 totalColor = vec3(0.0);

    int pCount = particles.length();
    for (int i = 0; i < STEP_COUNT; i++) {

        float stepDistSquared = POS_INF;

        for (int j = 0; j < pCount; j++) {
            vec4 pPos = particles[j].position;
            float distSquared = distanceSquared(rayPos, pPos);

            totalColor += particleColor * exp(-distSquared) * 0.06;

            stepDistSquared = min(stepDistSquared, distSquared);
        }

        float stepDist = sqrt(stepDistSquared);

        minDistance = min(minDistance, stepDist);
        rayPos.xyz += rayDir * stepDist;
    }

    outColor = vec4(totalColor, 1.0);
    return;
}
