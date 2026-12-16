#version 410 core

// Halves the size of a picture. The overlapping samples stop small lights from flickering.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPicture;

void main()
{
    vec2 texel = 1.0 / vec2 (textureSize (uPicture, 0));
    vec3 sum = texture (uPicture, vUv).rgb * 4.0;

    for (int i = 0; i < 4; ++i)
        sum += texture (uPicture, vUv + texel * vec2 ((i & 1) * 2 - 1, (i & 2) - 1)).rgb;

    // The limit stops one extremely bright pixel from flooding the screen.
    fragColour = vec4 (min (sum / 8.0, vec3 (20.0)), 1.0);
}
