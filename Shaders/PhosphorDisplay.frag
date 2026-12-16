#version 410 core

// Phosphor Scope: the tube's grid, the trace, and a small spectrum along the bottom.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPicture;

// How much a point is covered by lines spaced 1 apart, about a pixel wide.
float lines (float x)
{
    float pixel = max (fwidth (x), 1.0e-5);
    return 1.0 - smoothstep (0.5, 1.5, abs (fract (x + 0.5) - 0.5) / pixel);
}

void main()
{
    vec2 p = centred (vUv);
    float grid  = max (lines (p.x * 4.0), lines (p.y * 4.0));
    float ticks = max (lines (p.x * 20.0) * step (abs (p.y), 0.018), lines (p.y * 20.0) * step (abs (p.x), 0.018));
    float axes  = max (lines (p.x * 0.25), lines (p.y * 0.25));

    vec3 colour = uPalette[2] * (0.010 + 0.035 * exp (-dot (p, p) * 0.8));
    colour += uPalette[2] * (grid * 0.05 + ticks * 0.14 + axes * 0.08);

    float band  = vUv.x * 64.0;
    float level = texelFetch (uSpectrum, ivec2 (int (band), 0), 0).r * 0.22;
    float bar   = step (0.15, fract (band)) * step (vUv.y, level) * step (0.35, fract (vUv.y * uResolution.y / 5.0));
    colour += uPalette[1] * bar * 0.55;

    fragColour = vec4 (colour + texture (uPicture, vUv).rgb * 1.2, 1.0);
}
