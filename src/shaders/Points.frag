#version 460

layout(location = 0) in vec3 inColor;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 d = gl_PointCoord - vec2(0.5);
    float r2 = dot(d, d);
    if (r2 > 0.25) {
        discard;
    }

    const float widthFactor = 18.0;

    float alpha = exp(-r2 * widthFactor);
    outColor = vec4(inColor, alpha);
}