#version 460

layout(location = 0) out vec2 outCoord;

void main() {
    outCoord = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(outCoord * 2.0 - 1.0, 0.0, 1.0);
}
