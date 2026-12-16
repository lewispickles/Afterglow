#version 410 core

// Christmas Tree: the night sky and the glow on the snow behind the points.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

void main()
{
    vec2  p = centred (vUv);
    vec3  colour = mix (vec3 (0.010, 0.016, 0.045), vec3 (0.002, 0.003, 0.012), smoothstep (-0.6, 1.0, p.y));

    vec2  grid = p * 70.0;
    vec2  within = fract (grid) - 0.5;
    float chance = random1 (floor (grid) + 300.0);
    colour += step (0.988, chance) * exp (-dot (within, within) * 32.0) * (0.35 + 0.35 * sin (uTime * 1.7 + chance * 900.0)) * smoothstep (-0.4, 0.3, p.y);

    // Light from the tree.
    colour += uPalette[3] * (0.035 + 0.06 * uBass) * exp (-length (p * vec2 (1.2, 0.8)) * 1.7);
    vec2 ground = (p - vec2 (0.0, -0.78)) * vec2 (0.75, 2.6);
    colour += mix (uPalette[4], uPalette[2], 0.3) * (0.06 + 0.12 * uBass + 0.12 * uBeat) * exp (-dot (ground, ground) * 2.2);

    fragColour = vec4 (colour, 1.0);
}
