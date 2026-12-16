#version 410 core

// Kaleidoscope: folds space into mirrored segments, then folds it again into a fractal.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

const float SEGMENTS = 8.0;

void main()
{
    vec2  p = centred (vUv);
    float r = length (p);

    // Mirror everything into one slice.
    float slice = TAU / SEGMENTS;
    float angle = atan (p.y, p.x) + uFlow * 0.06;
    angle = abs (mod (angle, slice) - slice * 0.5);
    vec2 z = r * vec2 (cos (angle), sin (angle));

    z *= 1.15 - 0.20 * uBass + 0.25 * sin (uFlow * 0.13);
    z = rotation (uFlow * 0.05) * z + vec2 (0.25 * sin (uFlow * 0.11), 0.0);

    vec2 offset = vec2 (0.72 + 0.14 * sin (uFlow * 0.17), 0.46 + 0.12 * cos (uFlow * 0.23));
    float nearLine = 10.0, nearPoint = 10.0, total = 0.0;

    for (int i = 0; i < 7; ++i)
    {
        z = abs (z) / clamp (dot (z, z), 0.18, 1.2) - offset;
        z = rotation (0.35 + 0.15 * sin (uFlow * 0.07)) * z;
        nearLine  = min (nearLine, abs (z.x));
        nearPoint = min (nearPoint, length (z - vec2 (0.2, 0.1)));
        total += exp (-3.0 * abs (length (z) - 0.6));
    }

    float level = spectrumAt (clamp (r * 0.55, 0.02, 0.95));
    float threads = exp (-nearLine * 38.0);
    float jewels  = exp (-nearPoint * 13.0);

    vec3 colour = paletteLoop (total * 0.16 + r * 0.25 - uBeatPhase * 0.08) * threads * (0.10 + 1.0 * level);
    colour += paletteLoop (total * 0.22 + 0.45 + uBeatPhase * 0.08) * jewels * (0.35 + 1.1 * uMid + 0.8 * uBeat);
    colour += paletteLoop (r * 0.4 - uFlow * 0.08) * 0.022 * total;
    colour = max (mix (vec3 (dot (colour, vec3 (0.333))), colour, 1.5), 0.0);
    colour *= 1.0 - 0.5 * smoothstep (0.7, 1.9, r);

    fragColour = vec4 (colour, 1.0);
}
