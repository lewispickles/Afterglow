#version 410 core

// Doubles the size of a picture smoothly.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPicture;

void main()
{
    vec2 texel = 1.0 / vec2 (textureSize (uPicture, 0));
    vec3 sum = vec3 (0.0);

    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
            sum += texture (uPicture, vUv + texel * vec2 (x, y)).rgb * float ((2 - abs (x)) * (2 - abs (y)));

    fragColour = vec4 (sum / 16.0, 1.0);
}
