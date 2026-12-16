#version 410 core

// Particle Storm: a faint glow behind the particles.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

void main()
{
    float r = length (centred (vUv));
    fragColour = vec4 (uPalette[1] * (0.02 + 0.10 * uBass) * exp (-r * 1.5) + uPalette[3] * 0.5 * uBeat * exp (-r * 6.0), 1.0);
}
