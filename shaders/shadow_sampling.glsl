#include "shadow_uniforms.glsl"
layout(set = 0, binding = 3) uniform sampler2DArrayShadow shadowMaps;

int shadowCascade() {
    float depth = -(shadows.view * vec4(inWorldPosition, 1.0)).z;
    if (depth < shadows.splitDepths.w || depth > shadows.splitDepths.z) return -1;
    return depth <= shadows.splitDepths.x ? 0 : (depth <= shadows.splitDepths.y ? 1 : 2);
}

float filteredShadowVisibility(vec2 uv, int cascade, float depth) {
    vec2 mapSize = vec2(textureSize(shadowMaps, 0).xy);
    // Pair adjacent tent weights into four bilinear comparison lookups.
    // Each axis has weights (1-f, 2-f, 1+f, f), summing to four.
    vec2 texelPosition = uv * mapSize - 0.5;
    vec2 base = floor(texelPosition);
    vec2 fraction = fract(texelPosition);
    vec2 lowWeight = 3.0 - 2.0 * fraction;
    vec2 highWeight = 1.0 + 2.0 * fraction;
    vec2 lowUv = (base - 1.0 + (2.0 - fraction) / lowWeight + 0.5) / mapSize;
    vec2 highUv = (base + 1.0 + fraction / highWeight + 0.5) / mapSize;
    // Explicit gradients avoid derivatives across cascade/coverage branches.
    float visibility = lowWeight.x * lowWeight.y * textureGrad(shadowMaps,
        vec4(lowUv, float(cascade), depth), vec2(0.0), vec2(0.0));
    visibility += highWeight.x * lowWeight.y * textureGrad(shadowMaps,
        vec4(highUv.x, lowUv.y, float(cascade), depth), vec2(0.0), vec2(0.0));
    visibility += lowWeight.x * highWeight.y * textureGrad(shadowMaps,
        vec4(lowUv.x, highUv.y, float(cascade), depth), vec2(0.0), vec2(0.0));
    visibility += highWeight.x * highWeight.y * textureGrad(shadowMaps,
        vec4(highUv, float(cascade), depth), vec2(0.0), vec2(0.0));
    return visibility / 16.0;
}

float worldLightVisibility() {
    if (shadows.options.x < 0.5) return 1.0;
    int cascade = shadowCascade();
    if (cascade < 0) return 1.0;
    vec4 projected = shadows.lightViewProjection[cascade] * vec4(inWorldPosition, 1.0);
    vec3 coordinate = projected.xyz / projected.w;
    vec2 uv = coordinate.xy * 0.5 + 0.5;
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0))) ||
        coordinate.z < 0.0 || coordinate.z > 1.0) return 1.0;
    // Bias follows geometric normals, so normal maps do not move shadow edges.
    vec3 normal = normalize(inWorldNormal);
    vec3 lightDirection = normalize(-lighting.lights[0].positionOrDirection.xyz);
    float slope = 1.0 - abs(dot(normal, lightDirection));
    float bias = shadows.options.z * (1.0 + 2.0 * slope);
    float visibility = filteredShadowVisibility(uv, cascade, coordinate.z - bias);
    return mix(1.0, visibility, shadows.options.y);
}

vec3 showCascade(vec3 color) {
    if (shadows.options.x < 0.5 || shadows.options.w < 0.5) return color;
    int cascade = shadowCascade();
    if (cascade < 0) return color;
    const vec3 colors[3] = vec3[3](vec3(1.0,0.15,0.15), vec3(0.15,1.0,0.15), vec3(0.15,0.3,1.0));
    return mix(color, colors[cascade], 0.35);
}
