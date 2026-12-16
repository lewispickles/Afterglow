#version 410 core

// Scope Ribbons: adds a soft glow behind the ribbons.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPicture;

void main()
{
    float r = length (centred (vUv));
    vec3 glow = uPalette[2] * (0.015 + 0.10 * uBass) * exp (-r * 1.6);
    fragColour = vec4 (texture (uPicture, vUv).rgb + glow, 1.0);
}
