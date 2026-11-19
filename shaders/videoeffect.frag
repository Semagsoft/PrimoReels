#version 440

// PrimoReels GPU video effects (monitor preview path).
// effectType ids must match VideoEffects::effectType():
//   0 None | 1 Blur | 2 Color Correction | 3 Sharpen | 4 Vignette
//   5 Glitch | 6 Sepia | 7 Grayscale | 8 Invert | 9 Film Grain | 10 Flicker
// p0..p3 carry the resolved parameter spec values in effectParamSpecs() order.
// `time` is the source-local playback clock in seconds.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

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

layout(binding = 1) uniform sampler2D source;

float hash12(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * vec3(443.897, 441.423, 437.195));
    p3 += dot(p3, p3.yzx + 19.19);
    return fract((p3.x + p3.y) * p3.z);
}

float luma(vec3 c)
{
    return dot(c, vec3(0.30, 0.59, 0.11));
}

vec3 blur(vec2 uv)
{
    const vec3 W = vec3(3.0, 2.0, 1.0);  // tent weights for -2..0
    float rad = clamp(ubuf.p0, 1.0, 5.0) * 0.75;
    vec2 step_ = rad / ubuf.sourceSize;
    vec3 acc = vec3(0.0);
    float wsum = 0.0;
    for (int j = -2; j <= 2; ++j) {
        float wj = W[abs(j)];
        for (int i = -2; i <= 2; ++i) {
            float w = wj * W[abs(i)];
            acc += texture(source, uv + vec2(float(i), float(j)) * step_).rgb * w;
            wsum += w;
        }
    }
    return acc / wsum;
}

vec3 colorCorrection(vec3 c)
{
    float contrast = clamp(ubuf.p0, 0.5, 2.0);
    float saturation = clamp(ubuf.p1, 0.0, 2.0);
    float l = luma(c);
    vec3 r = (c - 0.5) * contrast + 0.5 + (c - vec3(l)) * saturation * 0.3;
    return clamp(r, 0.0, 1.0);
}

vec3 sharpen(vec2 uv)
{
    float amount = clamp(ubuf.p0, 0.0, 2.0);
    vec2 t = 1.0 / ubuf.sourceSize;
    vec3 c = texture(source, uv).rgb;
    vec3 sum = texture(source, uv + vec2(0.0, t.y)).rgb
             + texture(source, uv - vec2(0.0, t.y)).rgb
             + texture(source, uv + vec2(t.x, 0.0)).rgb
             + texture(source, uv - vec2(t.x, 0.0)).rgb;
    return clamp(c + amount * (4.0 * c - sum), 0.0, 1.0);
}

vec3 vignette(vec2 uv, vec3 c)
{
    float amount = clamp(ubuf.p0, 0.0, 1.0);
    float midpoint = clamp(ubuf.p1, 0.0, 1.0);
    vec2 d = (uv - 0.5) * vec2(2.0);
    d.x *= ubuf.sourceSize.x / ubuf.sourceSize.y;
    float d2 = clamp(dot(d, d) * 0.5, 0.0, 1.0);
    float base = 1.0 - 0.75 * d2;
    float adjusted = 1.0 - amount * (1.0 - base);
    float factor = max(0.45, midpoint + (1.0 - midpoint) * adjusted);
    return c * factor;
}

vec3 glitch(vec2 uv)
{
    float intensity = clamp(ubuf.p0, 0.0, 1.0);
    vec2 pix = uv * ubuf.sourceSize;
    float tick = floor(max(ubuf.time, 0.0) * 4.0);
    float band = floor(pix.y / 7.0);
    float bandRand = hash12(vec2(band * 12.9898, tick * 78.233));
    float shift = 0.0;
    if (bandRand < 0.2 + intensity * 0.6) {
        shift = ((bandRand * 43758.5453) - floor(bandRand * 43758.5453) > 0.5 ? 1.0 : -1.0)
                * intensity * 12.0;
    }
    float tearRand = hash12(vec2(floor(pix.y / 13.0), tick + 7.0));
    bool tear = intensity > 0.0 && tearRand < intensity * 0.22;
    vec2 off = vec2(shift / ubuf.sourceSize.x, 0.0);
    vec3 c = texture(source, uv + off).rgb;
    // Channel split (red leads, blue lags)
    float xr = clamp(pix.x + 3.0 * intensity, 0.0, ubuf.sourceSize.x - 1.0);
    float xb = clamp(pix.x - 3.0 * intensity, 0.0, ubuf.sourceSize.x - 1.0);
    c.r = texture(source, vec2(xr / ubuf.sourceSize.x, uv.y) + off).r;
    c.b = texture(source, vec2(xb / ubuf.sourceSize.x, uv.y) + off).b;
    if (tear) {
        c.g = 1.0 - c.g;
    }
    return c;
}

vec3 sepia(vec3 c)
{
    float intensity = clamp(ubuf.p0, 0.0, 1.0);
    vec3 s = vec3(dot(c, vec3(0.393, 0.769, 0.189)),
                  dot(c, vec3(0.349, 0.686, 0.168)),
                  dot(c, vec3(0.272, 0.534, 0.131)));
    return clamp(mix(c, s, intensity), 0.0, 1.0);
}

vec3 grayscale(vec3 c)
{
    float intensity = clamp(ubuf.p0, 0.0, 1.0);
    float l = luma(c);
    return mix(c, vec3(l), intensity);
}

vec3 invert(vec3 c)
{
    float intensity = clamp(ubuf.p0, 0.0, 1.0);
    return mix(c, 1.0 - c, intensity);
}

vec3 filmGrain(vec2 uv, vec3 c)
{
    float amount = clamp(ubuf.p0, 0.0, 1.0);
    float tick = floor(max(ubuf.time, 0.0) * 12.0);
    float n = hash12(uv * ubuf.sourceSize + vec2(tick * 13.7, tick * 7.3));
    return clamp(c + (n - 0.5) * amount * 0.5, 0.0, 1.0);
}

vec3 flicker(vec3 c)
{
    float amount = clamp(ubuf.p0, 0.0, 1.0);
    float frequency = clamp(ubuf.p1, 0.5, 20.0);
    float phase = 0.5 + 0.5 * sin(6.2831853 * frequency * max(ubuf.time, 0.0) + 1.0);
    float n = phase * phase * phase;
    return clamp(c * (1.0 - amount * n), 0.0, 1.0);
}

void main()
{
    vec2 uv = qt_TexCoord0;
    vec4 c = texture(source, uv);
    int t = ubuf.effectType;

    if (t == 1) {
        fragColor = vec4(blur(uv), c.a);
    } else if (t == 2) {
        fragColor = vec4(colorCorrection(c.rgb), c.a);
    } else if (t == 3) {
        fragColor = vec4(sharpen(uv), c.a);
    } else if (t == 4) {
        fragColor = vec4(vignette(uv, c.rgb), c.a);
    } else if (t == 5) {
        fragColor = vec4(glitch(uv), c.a);
    } else if (t == 6) {
        fragColor = vec4(sepia(c.rgb), c.a);
    } else if (t == 7) {
        fragColor = vec4(grayscale(c.rgb), c.a);
    } else if (t == 8) {
        fragColor = vec4(invert(c.rgb), c.a);
    } else if (t == 9) {
        fragColor = vec4(filmGrain(uv, c.rgb), c.a);
    } else if (t == 10) {
        fragColor = vec4(flicker(c.rgb), c.a);
    } else {
        fragColor = c;
    }
    fragColor *= ubuf.qt_Opacity;
}
