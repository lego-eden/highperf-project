#version 460

layout (set = 0, binding = 0) uniform CameraUniformDynamic {
    mat4 view;
    mat4 view_inv;
    mat4 proj;
    mat4 proj_inv;
} camera;

layout (set = 1, binding = 0, r32ui) readonly uniform uimage3D densityR;
layout (set = 1, binding = 1, r32ui) readonly uniform uimage3D densityG;
layout (set = 1, binding = 2, r32ui) readonly uniform uimage3D densityB;

layout (push_constant) uniform RenderPushConstant {
    float cubeSize;
    float gain;
    uint stepCount;
} pushConstant;

layout (location = 0) in vec2 inCoord;
layout (location = 0) out vec4 outColor;
//
// const int STEP_COUNT = 256;

bool intersectCube(vec3 rayOrigin, vec3 rayDir, float halfCube, out float tNear, out float tFar) {
    vec3 t0 = (- vec3(halfCube) - rayOrigin) / rayDir;
    vec3 t1 = (vec3(halfCube) - rayOrigin) / rayDir;

    vec3 tMin = min(t0, t1);
    vec3 tMax = max(t0, t1);

    tNear = max(max(tMin.x, tMin.y), tMin.z);
    tFar = min(min(tMax.x, tMax.y), tMax.z);

    return tFar > max(tNear, 0.0);
}

void main() {
    vec2 ndc = inCoord * 2.0 - 1.0;
    vec4 viewPos = camera.proj_inv * vec4(ndc, 0.5, 1.0);
    viewPos /= viewPos.w;  // <<<< den jäveln igen

    vec3 rayOrigin = camera.view_inv[3].xyz;
    vec3 rayDir = normalize((camera.view_inv * vec4(viewPos.xyz, 0.0)).xyz);

    float halfCube = 0.5 * pushConstant.cubeSize;

    float tNear, tFar;  // parameterize the ray
    if (!intersectCube(rayOrigin, rayDir, halfCube, tNear, tFar)) {  // get where ray go in and out of cube
        outColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    float tStart = max(tNear, 0.0); // if inside cube
    float stepSize = (tFar - tStart) / float(pushConstant.stepCount);   // divide ray by step count

    ivec3 dims = imageSize(densityR);
    vec3 rayPos = rayOrigin + rayDir * (tStart + 0.5 * stepSize);

    vec3 totalColor = vec3(0.0);

    for (int i = 0; i < pushConstant.stepCount; i++) {
        vec3 uvw = (rayPos / pushConstant.cubeSize) + 0.5;  // in voxel texture space
        ivec3 cell = clamp(ivec3(uvw * vec3(dims)), ivec3(0), dims - 1);    // voxel cell world space

        vec3 rgb = vec3(
        imageLoad(densityR, cell).r,
        imageLoad(densityG, cell).r,
        imageLoad(densityB, cell).r);

        totalColor += rgb * stepSize * pushConstant.gain;
        rayPos += rayDir * stepSize;
    }

    // normalize colors
    float peak = max(max(totalColor.r, totalColor.g), totalColor.b);
    if (peak > 0.0) {
        totalColor *= (1.0 - exp(-peak)) / peak;
    }
    outColor = vec4(totalColor, 1.0);
}
