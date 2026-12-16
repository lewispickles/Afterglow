#version 410 core

// Crystal Snowflake: six arms whose branches grow with the spectrum.

#include "Common.glsl"
#include "Winter.glsl"

in vec2 vUv;
out vec4 fragColour;

// The distance to the crystal, which is about 1 across from centre to tip.
// The second value says how far out the nearest part is.
vec2 crystal (vec2 p, float seed, float detail)
{
    // Mirror everything into half of one arm.
    float angle = atan (p.y, p.x);
    float slice = TAU / 6.0;
    angle = abs (mod (angle + slice * 0.5, slice) - slice * 0.5);
    p = length (p) * vec2 (cos (angle), sin (angle));

    float reach = 0.80 + 0.16 * uBass * detail;
    float d = toLine (p, vec2 (0.0), vec2 (reach, 0.0)) - 0.011;

    for (int i = 1; i <= 7; ++i)
    {
        float n = float (i);
        float x = n * 0.115;
        float level = mix (0.45, spectrumAt (clamp (n * 0.125 - 0.06, 0.0, 1.0)), detail);
        float wide = (0.05 + 0.33 * level * (0.65 + 0.35 * sin (n * 2.1 + seed))) * (1.15 - 0.10 * n);
        vec2  tip = vec2 (x, 0.0) + wide * vec2 (0.5, 0.866);
        d = min (d, toLine (p, vec2 (x, 0.0), tip) - 0.0075);

        // A smaller branch on each of the larger ones.
        vec2 fork = mix (vec2 (x, 0.0), tip, 0.62);
        d = min (d, toLine (p, fork, fork + vec2 (wide * 0.30, 0.0)) - 0.005);
    }

    // The hexagonal plates in the middle.
    float hexagon = p.x * 0.9995 + p.y * 0.03;
    d = min (d, abs (hexagon - 0.150 - 0.03 * uBeat * detail) - 0.006);
    d = min (d, abs (hexagon - 0.072) - 0.005);
    return vec2 (d, length (p));
}

void main()
{
    vec2  p = centred (vUv);
    float pixel = 2.0 / uResolution.y;
    float r = length (p);

    vec3 colour = mix (uPalette[1] * 0.13, uPalette[0] * 0.10, smoothstep (0.0, 1.7, r));
    colour += uPalette[2] * (0.03 + 0.12 * uBass) * exp (-r * 2.2);

    // Small crystals tumble past in the background.
    for (int i = 0; i < 7; ++i)
    {
        vec3  rnd = random3 (vec2 (float (i) * 3.1 + 1.0, 8.0));
        float fall = fract (rnd.x - uTime * (0.020 + 0.018 * rnd.y));
        float edge = uResolution.x / uResolution.y;
        vec2  at = vec2 ((fract (rnd.z * 7.0 + float (i) * 0.143) * 2.0 - 1.0) * edge + 0.08 * sin (uTime * 0.5 + rnd.z * 9.0), fall * 2.8 - 1.4);
        float size = 0.12 + 0.13 * rnd.y;
        vec2  q = rotation (uTime * (rnd.z - 0.5) * 0.7 + rnd.x * 6.0) * (p - at) / size;

        if (dot (q, q) < 1.6)
        {
            float d = crystal (q, rnd.z * 9.0, 0.0).x * size;
            colour += uPalette[3] * 0.20 * smoothstep (pixel * 1.5, -pixel, d) + uPalette[2] * 0.06 * exp (-max (d, 0.0) * 60.0);
        }
    }

    // The large one turns slowly, with an echo of itself behind it.
    float turn = uFlow * 0.10;
    float size = 0.98 + 0.05 * uBeat;
    vec2  echo = crystal (rotation (-turn * 0.7 + 0.52) * p / (size * 1.22), 4.0, 1.0);
    colour += paletteLoop (echo.y * 0.6 - uFlow * 0.10) * 0.16 * exp (-max (echo.x, 0.0) * 55.0);

    vec2  main_ = crystal (rotation (turn) * p / size, 1.0, 1.0);
    float d = main_.x * size;
    float solid = smoothstep (pixel, -pixel, d);
    float shimmer = 0.5 + 0.5 * sin (main_.y * 24.0 - uBeatPhase * TAU * 0.5);
    vec3  ice = mix (uPalette[3], uPalette[4], shimmer);
    colour = mix (colour, ice * (0.75 + 0.7 * uBeat), solid);
    colour += palette (0.45 + 0.5 * shimmer) * (0.16 + 0.35 * uMid + 0.35 * uBeat) * exp (-max (d, 0.0) * 34.0);

    // Glints on the ice.
    vec2  grid = p * 60.0;
    float chance = random1 (floor (grid) + floor (uTime * 3.0) * 7.0);
    vec2  within = fract (grid) - 0.5;
    colour += step (0.965, chance) * (solid + exp (-max (d, 0.0) * 30.0) * 0.4) * exp (-abs (within.x * within.y) * 160.0) * exp (-dot (within, within) * 9.0) * (0.5 + 3.0 * uTreble);

    colour += uPalette[4] * min (snowfall (p, 4), 1.0) * 0.28;
    fragColour = vec4 (colour, 1.0);
}
