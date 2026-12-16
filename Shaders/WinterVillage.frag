#version 410 core

// Winter Village: windows light up with the spectrum under an aurora, and a sleigh crosses the moon.

#include "Common.glsl"
#include "Winter.glsl"

in vec2 vUv;
out vec4 fragColour;

const vec2 MOON = vec2 (0.78, 0.50);

float hill (float x, float seed)
{
    return 0.055 * sin (x * 1.7 + seed) + 0.030 * sin (x * 3.9 + seed * 2.3) + 0.010 * sin (x * 9.1 + seed);
}

// Curtains of light that follow the music.
vec3 aurora (vec2 p)
{
    vec3 total = vec3 (0.0);

    for (int i = 0; i < 3; ++i)
    {
        float n = float (i);
        float x = p.x + 0.22 * sin (p.x * 1.9 + uFlow * 0.22 + n * 2.1) + n * 0.4;
        float base = 0.12 + 0.17 * n + 0.10 * sin (x * 1.5 + uFlow * 0.16 + n);
        float above = p.y - base;
        float level = spectrumAt (clamp (0.08 + abs (fract (x * 0.22 + n * 0.3) * 2.0 - 1.0) * 0.8, 0.0, 1.0));
        float rays = 0.55 + 0.45 * sin (x * 21.0 + 2.5 * sin (x * 5.0 + uFlow * 0.35));
        float height = smoothstep (-0.05, 0.03, above) * exp (-max (above, 0.0) * (5.2 - 3.0 * level));
        total += mix (uPalette[1], uPalette[3], clamp (above * 2.4 + 0.15 * n, 0.0, 1.0)) * height * rays * (0.10 + 0.55 * level * level);
    }

    return total;
}

// A row of houses and trees standing on a hill.
void village (inout vec3 colour, vec2 p, float ground, float spacing, float seed, float shade, float pixel)
{
    // Look at the neighbours too, because roofs and trees overlap.
    for (float i = floor (p.x / spacing) - 1.0; i <= floor (p.x / spacing) + 1.0; ++i)
    {
        vec3  rnd = random3 (vec2 (i + 50.0, seed));
        float centre = (i + 0.5 + (rnd.x - 0.5) * 0.3) * spacing;
        float base = ground + hill (centre, seed) - 0.02;
        vec2  q = p - vec2 (centre, base);
        float scale = spacing * (0.85 + 0.3 * rnd.y);

        if (rnd.z < 0.36)
        {
            // A fir tree, in three snowy tiers.
            for (int tier = 0; tier < 3; ++tier)
            {
                float bottom = (0.10 + 0.24 * float (tier)) * scale, top = bottom + 0.40 * scale;
                float wide = (0.27 - 0.06 * float (tier)) * scale * (top - q.y) / (top - bottom);
                float inside = smoothstep (pixel, -pixel, max (abs (q.x) - wide, bottom - q.y));
                float snowy = smoothstep (0.35, 0.9, (q.y - bottom) / (top - bottom) + 0.3 * sin (q.x * 90.0 / scale * 0.2));
                colour = mix (colour, mix (vec3 (0.008, 0.035, 0.028), vec3 (0.20, 0.28, 0.42), snowy) * shade, inside);
            }

            continue;
        }

        float halfWidth = 0.31 * scale, wall = (0.36 + 0.34 * rnd.x) * scale, roof = 0.30 * scale;

        // The chimney, the walls, then the roof with snow on it.
        float chimney = max (abs (q.x - 0.18 * scale) - 0.035 * scale, max (wall - q.y, q.y - wall - 0.30 * scale));
        colour = mix (colour, vec3 (0.030, 0.020, 0.030) * shade, smoothstep (pixel, -pixel, chimney));
        float walls = max (abs (q.x) - halfWidth, max (-q.y, q.y - wall));
        colour = mix (colour, mix (vec3 (0.035, 0.026, 0.050), vec3 (0.055, 0.026, 0.028), rnd.y) * shade, smoothstep (pixel, -pixel, walls));

        // Two columns of windows on each floor. Each house has its own part of the spectrum.
        float level = spectrumAt (clamp (fract (i * 0.618 + seed * 0.1) * 0.9 + 0.04, 0.0, 1.0));
        vec2  pane = vec2 (q.x / (halfWidth * 0.86) + 1.0, q.y / (0.175 * scale) - 0.35);
        vec2  which = floor (pane);
        vec2  inPane = abs (fract (pane) - 0.5);

        if (walls < 0.0 && which.y >= 0.0 && (which.y + 1.2) * 0.175 * scale < wall && which.x >= 0.0 && which.x < 2.0)
        {
            float floors = floor (wall / (0.175 * scale) - 0.4);
            float lit = smoothstep (which.y / floors - 0.15, which.y / floors + 0.25, level * 1.15);
            float glass = smoothstep (0.30, 0.26, max (inPane.x * 1.15, inPane.y));
            float bars = smoothstep (0.015, 0.035, min (inPane.x, inPane.y));
            colour = mix (colour, mix (vec3 (0.03, 0.025, 0.05), mix (uPalette[4], vec3 (1.0, 0.42, 0.08), 0.88) * (1.0 + 0.6 * uBeat), lit) * mix (0.25, 1.0, bars), glass);
        }

        float slope = (q.y - wall) / roof + abs (q.x) / (halfWidth * 1.22) - 1.0;
        float gable = max (slope * roof * 0.75, wall - 0.012 * scale - q.y);
        vec3  snowRoof = mix (vec3 (0.13, 0.19, 0.34), vec3 (0.46, 0.56, 0.76), smoothstep (-0.5, 0.0, slope));
        colour = mix (colour, snowRoof * shade, smoothstep (pixel, -pixel, gable));

        // Smoke drifts up from the chimney.
        vec2  smoke = q - vec2 (0.18 * scale, wall + 0.30 * scale);
        float rise = smoke.y / scale;
        float drift = 0.12 * scale * rise * (1.0 + sin (rise * 5.0 - uTime * 1.1 + i));
        colour += vec3 (0.10, 0.12, 0.17) * shade * step (0.0, rise) * exp (-rise * 2.2) * exp (-pow ((smoke.x - drift) / (0.030 * scale * (1.0 + 3.0 * rise)), 2.0));
    }
}

void main()
{
    vec2  p = centred (vUv);
    float pixel = 2.0 / uResolution.y;

    vec3 colour = mix (vec3 (0.020, 0.035, 0.095), vec3 (0.003, 0.005, 0.022), smoothstep (-0.4, 0.95, p.y));

    vec2  grid = p * 80.0;
    vec2  within = fract (grid) - 0.5;
    float chance = random1 (floor (grid) + 500.0);
    colour += step (0.985, chance) * exp (-dot (within, within) * 34.0) * (0.5 + 0.4 * sin (uTime * 2.1 + chance * 700.0));
    colour += aurora (p);

    // The moon, with a few soft craters.
    float fromMoon = length (p - MOON);
    vec2  m = (p - MOON) / 0.20;
    float craters = 0.16 * smoothstep (0.34, 0.20, length (m - vec2 (-0.3, 0.25))) + 0.13 * smoothstep (0.26, 0.14, length (m - vec2 (0.32, -0.2)))
                  + 0.10 * smoothstep (0.18, 0.08, length (m - vec2 (0.1, 0.5)));
    colour = mix (colour, vec3 (0.92, 0.90, 0.78) * (0.95 - craters), smoothstep (pixel, -pixel, fromMoon - 0.20));
    colour += vec3 (0.50, 0.55, 0.65) * (0.16 + 0.16 * uBeat) * exp (-max (fromMoon - 0.20, 0.0) * 5.0);

    // The sleigh passes in front of the moon every 30 seconds.
    float crossing = fract (uTime / 30.0 + 0.85) * 30.0;
    float edge = uResolution.x / uResolution.y + 0.4;
    vec2  at = vec2 (mix (-edge, edge, crossing / 14.0), 0.46 + 0.05 * sin (crossing * 0.9));
    vec2  flying = crossing < 14.0 ? sleigh ((p - at) / 0.115, pixel / 0.115) : vec2 (0.0);
    colour = mix (colour, vec3 (0.004, 0.004, 0.010), flying.x);
    colour += vec3 (2.6, 0.12, 0.06) * flying.y;

    // Two rows of the village, each in front of its own hill.
    for (int row = 0; row < 2; ++row)
    {
        float near = float (row);
        float seed = 2.0 + 5.0 * near;
        vec2  q = vec2 (p.x + uTime * mix (0.008, 0.018, near), p.y);
        float ground = mix (-0.33, -0.60, near);
        float below = ground + hill (q.x, seed) - q.y;

        village (colour, q, ground, mix (0.27, 0.43, near), seed, mix (0.50, 1.0, near), pixel);

        // Snow, lit by the windows just above it.
        vec3 snow = mix (vec3 (0.16, 0.24, 0.46), vec3 (0.035, 0.055, 0.14), smoothstep (0.0, 0.42, below)) * mix (0.6, 1.0, near);
        snow += vec3 (1.0, 0.45, 0.12) * (0.05 + 0.20 * uMid + 0.14 * uBeat) * exp (-max (below, 0.0) * 13.0);
        vec2 sparkle = q * 130.0;
        snow += step (0.985, random1 (floor (sparkle))) * (0.5 + 0.5 * sin (uTime * 3.0 + random1 (floor (sparkle) + 9.0) * 90.0)) * (0.12 + 0.5 * uTreble) * near;
        colour = mix (colour, snow, smoothstep (-pixel, pixel, below));
    }

    colour += vec3 (0.62, 0.74, 0.95) * min (snowfall (p, 6), 1.0) * 0.55;
    fragColour = vec4 (colour, 1.0);
}
