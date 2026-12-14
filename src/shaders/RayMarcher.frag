#version 460

struct Particle {
    vec4 position; // xyz = center, w = radius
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
const float EULER = 2.71828182845904523536;

const int step_count = 64;

void main() {
    vec2 ndc = inCoord * 2.0 - 1.0;
    vec4 viewPos = camera.proj_inv * vec4(ndc, 0.5, 1.0);
    viewPos /= viewPos.w;  // <<<< den jäveln igen

    vec3 rayOrigin = camera.view_inv[3].xyz;
    vec3 rayDir = normalize((camera.view_inv * vec4(viewPos.xyz, 0.0)).xyz);

    vec3 rayPos = rayOrigin;

    float closest = POS_INF;

    for (int i = 0; i < step_count; i++) {

        for (int j = 0; j < particles.length(); j++) {

            vec4 particle = particles[j].position;
            float dist = length(rayPos - particle.xyz) - particle.w;

            if (dist <= 0.001) {
                outColor = vec4(vec3(1.0), 1.0);
                return;
            }

            closest = min(closest, dist);
        }
        rayPos += rayDir * closest;
    }

    outColor = vec4(vec3(pow(EULER, -closest)), 1.0);
    return;
}
