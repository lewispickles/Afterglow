#version 410 core

// Spectrum bars with falling peak caps on a reflective floor.

in vec2 vUv;
out vec4 fragColour;

#include "Common.glsl"

uniform float uCaps[64];
uniform float uSegmented;       // 1 for LED segments, 0 for solid bars

const int   BANDS      = 64;
const float FLOOR_Y    = 0.24;  // where the bars stand, as a fraction of the height
const float MAX_HEIGHT = 0.66;
const float MARGIN     = 0.05;  // empty space at each side, as a fraction of the width
const float SEGMENTS   = 30.0;

vec3 barColour (float height, float x)
{
    return palette (height * 0.85 + x * 0.12);
}

// Distance in pixels to a box, negative inside.
float boxDistance (vec2 p, vec2 centre, vec2 halfSize)
{
    vec2 d = abs (p - centre) - halfSize;
    return length (max (d, 0.0)) + min (max (d.x, d.y), 0.0);
}

// The light at a point above the floor. y is in pixels, measured up from the floor.
// softness is the width of the bars' edges in pixels.
vec3 bars (float x, float y, float softness)
{
    float left     = MARGIN * uResolution.x;
    float slot     = (uResolution.x - 2.0 * left) / float (BANDS);
    float halfBar  = slot * 0.36;
    float full     = MAX_HEIGHT * uResolution.y;
    float glowSize = uResolution.y * 0.02;
    int   nearest  = int (floor ((x - left) / slot));
    vec3  light    = vec3 (0.0);

    for (int i = max (nearest - 4, 0); i <= min (nearest + 4, BANDS - 1); ++i)
    {
        float across  = float (i) / float (BANDS - 1);
        float level   = texelFetch (uSpectrum, ivec2 (i, 0), 0).r;
        float top     = max (level * full, 2.0);
        float centreX = left + (float (i) + 0.5) * slot;

        float d    = boxDistance (vec2 (x, y), vec2 (centreX, top * 0.5), vec2 (halfBar, top * 0.5));
        float fill = 1.0 - smoothstep (-softness, softness, d);

        if (uSegmented > 0.5)
        {
            // Light whole segments, with a dark gap between each.
            float segment  = full / SEGMENTS;
            float within   = fract (y / segment) * segment;
            float gap      = max (segment * 0.22, 1.5);
            float lit      = step (floor (y / segment) * segment, top - segment * 0.5);
            float body     = smoothstep (0.0, softness, within) * (1.0 - smoothstep (segment - gap - softness, segment - gap, within));
            float inColumn = 1.0 - smoothstep (halfBar - softness, halfBar + softness, abs (x - centreX));
            fill = inColumn * body * lit * step (0.0, y);
        }

        vec3 colour = barColour (clamp (y / full, 0.0, 1.0), across);
        light += colour * fill * (0.95 + 0.45 * uBeat);

        // Neon glow around each bar, stronger for louder ones.
        light += barColour (level * 0.8, across) * exp (-max (d, 0.0) / glowSize) * level * level * (0.09 + 0.09 * uBeat);

        float cap = uCaps[i] * full + uResolution.y * 0.012;
        float capDistance = boxDistance (vec2 (x, y), vec2 (centreX, cap), vec2 (halfBar, max (uResolution.y * 0.0022, 1.0)));
        light += mix (vec3 (1.0), barColour (uCaps[i], across), 0.35)
                    * (1.0 - smoothstep (-softness, softness, capDistance)) * smoothstep (0.01, 0.05, uCaps[i]);
    }

    return light;
}

void main()
{
    vec2  pixel  = vUv * uResolution;
    float y      = pixel.y - FLOOR_Y * uResolution.y;
    float centre = abs (vUv.x - 0.5) * 2.0;

    // A dark backdrop that breathes with the bass.
    vec3 colour = uPalette[2] * mix (0.008, 0.035, vUv.y);
    colour += uPalette[2] * 0.22 * uBass * exp (-abs (y) / (uResolution.y * 0.25)) * (1.0 - 0.6 * centre);

    if (y >= 0.0)
    {
        colour += bars (pixel.x, y, 0.75);
    }
    else
    {
        // The floor mirrors the bars, rippling and blurring with distance.
        float depth  = -y / (FLOOR_Y * uResolution.y);
        float ripple = sin (depth * 38.0 - uTime * 2.2) * uResolution.x * 0.0012 * depth * (1.0 + 2.0 * uBass);
        float blur   = 1.0 + depth * uResolution.y * 0.008;
        vec3  mirror = bars (pixel.x + ripple, -y * 1.5, blur);
        colour = colour * 0.5 + mirror * 0.42 * pow (1.0 - depth, 1.8);
    }

    // The edge of the floor.
    colour += uPalette[1] * 0.8 * exp (-abs (y) / 1.5) * (0.35 + 0.65 * uBeat) * (1.0 - centre * centre);

    fragColour = vec4 (colour, 1.0);
}
