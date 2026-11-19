#version 440

// Standard Qt Quick ShaderEffect vertex stage: pass the texture coordinate
// through and transform by the item's matrix.

layout(location = 0) in vec4 qt_Vertex;
layout(location = 1) in vec2 qt_MultiTexCoord0;
layout(location = 0) out vec2 qt_TexCoord0;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;
    float p0;
    float p1;
    float p2;
    float p3;
    int effectType;
    vec2 sourceSize;
} ubuf;

void main()
{
    qt_TexCoord0 = qt_MultiTexCoord0;
    gl_Position = ubuf.qt_Matrix * qt_Vertex;
}
