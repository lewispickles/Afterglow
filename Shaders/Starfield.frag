#version 410 core

// Warp Starfield: stars streak past, faster when the music is louder.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

const int LAYERS = 6;

void main()
{
    vec2  p = centred (vUv) - vec2 (0.16 * sin (uTime * 0.21), 0.10 * sin (uTime * 0.27));
    float r = max (length (p), 1.0e-4);
    float angle = atan (p.y, p.x) / TAU + 0.5;
    float pixel = 2.0 / uResolution.y;
    float stretch = 0.015 + 0.10 * uBass + 0.10 * uBeat;
    vec3  colour = vec3 (0.0);

    for (int layer = 0; layer < LAYERS; ++layer)
    {
        // Slice the screen into wedges, with one star in each.
        float wedges = 46.0 + 31.0 * float (layer);
        float turned = fract (angle + uFlow * 0.004 * float (layer - 2));
        float cell   = floor (turned * wedges);
        vec3  rnd    = random3 (vec2 (cell, float (layer) * 17.0 + 3.0));

        // Depth runs from 1 (far) to 0 (here). The tail is where the star was a moment ago.
        float z    = fract (rnd.x - uFlow * (0.16 + 0.10 * rnd.y));
        float base = 0.05 + 0.45 * rnd.z;
        float head = base * (1.0 / max (z, 0.02) - 0.85);
        float tail = base * (1.0 / (z + stretch * (0.3 + z)) - 0.85);

        float across = (fract (turned * wedges) - 0.5 - (rnd.y - 0.5) * 0.6) / wedges * TAU * r;
        float width  = pixel * (0.6 + 2.2 * (1.0 - z));
        float along  = smoothstep (tail - width, head, r) * (1.0 - smoothstep (head, head + width * 2.0, r));
        float light  = exp (-across * across / (width * width)) * along * (1.0 - z) * smoothstep (1.0, 0.85, z);

        vec3 tint = mix (vec3 (1.0), palette (0.3 + 0.7 * rnd.y), 0.55);
        colour += tint * light * (1.6 + 1.4 * uTreble + uBeat);
    }

    // A nebula that glows with the music.
    float cloud = 0.5 + 0.5 * sin (p.x * 2.3 + sin (p.y * 3.1 + uTime * 0.15) * 1.4 + uTime * 0.1);
    colour += mix (uPalette[0], uPalette[2], cloud) * (0.03 + 0.10 * uMid) * exp (-r * 0.9);
    colour += uPalette[3] * (0.03 + 0.28 * uBeat) * exp (-r * 5.0);

    fragColour = vec4 (colour, 1.0);
}
