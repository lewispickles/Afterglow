#version 410 core

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uFrom;
uniform sampler2D uTo;
uniform float uFade;

void main()
{
    // The old picture drifts towards you as the new one settles into place.
    float t = smoothstep (0.0, 1.0, uFade);
    vec3 from = texture (uFrom, 0.5 + (vUv - 0.5) * (1.0 - 0.10 * t)).rgb;
    vec3 to   = texture (uTo,   0.5 + (vUv - 0.5) * (1.0 + 0.06 * (1.0 - t))).rgb;
    fragColour = vec4 (mix (from, to, t), 1.0);
}
