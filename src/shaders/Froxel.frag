#version 460

layout(set = 0, binding = 0, r32ui) readonly uniform uimage3D densityField;

layout(location = 0) in vec2 inCoord;
layout(location = 0) out vec4 outColor;

void main() {

    vec3 particleColor = vec3(0.2, 0.2, 0.8);  // Per Particle in future?

    vec3 totalColor = vec3(0.0);

    ivec3 imageDims = imageSize(densityField);
    ivec2 xy = clamp(ivec2(inCoord * vec2(imageDims.xy)), ivec2(0), imageDims.xy - 1);

    for (int z = 0; z < imageDims.z; z++) {
        float density = float(imageLoad(densityField, ivec3(xy, z)));

        if (density <= 0.0) continue;

        totalColor += vec3(density * 100);
    }

    totalColor = 1.0 - exp(-totalColor);
    outColor = vec4(totalColor, 1.0);
}