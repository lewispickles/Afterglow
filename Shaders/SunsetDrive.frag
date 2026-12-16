#version 410 core

// Sunset Drive: a neon grid rushing towards a striped sun, with mountains from the spectrum.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

const float HORIZON = -0.16;
const vec2  SUN = vec2 (0.0, HORIZON + 0.40);
const float LANES = 2.2;

// The sun, with gaps that slide down and widen towards the bottom.
vec3 sun (vec2 p, float radius, float pixel)
{
    vec2  q = p - SUN;
    float height = q.y / radius; // -1 at the bottom, 1 at the top
    float edge = smoothstep (pixel, -pixel, length (q) - radius);
    float gap  = clamp (0.10 - height * 0.42, 0.0, 0.8);
    float stripe = abs (fract (height * 5.0 + uFlow * 0.25) - 0.5) * 2.0;
    float soft = pixel * 10.0 / radius;
    float solid = height > 0.25 ? 1.0 : smoothstep (gap - soft, gap + soft, stripe);
    return mix (uPalette[3], uPalette[4], smoothstep (-0.6, 0.8, height)) * edge * solid * (0.75 + 0.55 * uBass);
}

// Jagged, and taller away from the sun. Each part moves with its own part of the spectrum.
float ridge (float x, float seed)
{
    float shape = 0.0, size = 0.55, scale = 3.1;

    for (int i = 0; i < 4; ++i)
    {
        float at = x * scale + seed * float (i + 1);
        shape += size * mix (random1 (vec2 (floor (at), seed)), random1 (vec2 (floor (at) + 1.0, seed)), fract (at));
        size *= 0.5;
        scale *= 2.1;
    }

    float level = spectrumAt (clamp (abs (x) * 0.48, 0.02, 0.95));
    return shape * smoothstep (0.18, 1.3, abs (x)) * (0.16 + 0.52 * level);
}

void main()
{
    vec2  p = centred (vUv);
    float pixel = 2.0 / uResolution.y;
    float radius = 0.43 + 0.035 * uBass + 0.02 * uBeat;
    vec3  colour;

    if (p.y > HORIZON)
    {
        float up = p.y - HORIZON;
        colour = mix (uPalette[2] * 0.22, uPalette[0] * 0.03, smoothstep (0.0, 0.9, up));

        vec2  within = fract (p * 75.0) - 0.5;
        float chance = random1 (floor (p * 75.0) + 400.0);
        float twinkle = 0.5 + 0.5 * sin (uTime * 2.0 + chance * 900.0);
        colour += step (0.985, chance) * exp (-dot (within, within) * 34.0) * twinkle * (0.5 + uTreble) * smoothstep (0.1, 0.6, up)
                * step (radius, length (p - SUN));

        colour += uPalette[3] * exp (-max (length (p - SUN) - radius, 0.0) * 5.0) * (0.16 + 0.22 * uBeat);
        colour += sun (p, radius, pixel);

        // Two ranges, the nearer one lower with a brighter outline.
        for (int i = 0; i < 2; ++i)
        {
            float near = float (i);
            float top = ridge (p.x, 3.7 + 5.0 * near) * mix (1.25, 0.8, near);
            float above = up - top;
            float exists = smoothstep (0.0, 0.03, top);
            colour = mix (colour, uPalette[1 - i] * (0.04 + 0.10 * up), smoothstep (pixel, -pixel, above) * exists);
            colour += palette (0.35 + 0.25 * near) * exp (-abs (above) / (pixel * 1.6)) * exists * (0.35 + 0.35 * near + 0.5 * uMid);
        }
    }
    else
    {
        // The further a pixel is below the horizon, the nearer the ground is.
        float down   = HORIZON - p.y;
        float depth  = 0.42 / max (down, 0.001);
        float across = p.x * depth * LANES;
        float ahead  = depth + uFlow * 2.6;

        // How much ground a pixel covers, to keep the lines smooth far away.
        float widthX = pixel * depth * LANES * 0.9 + 0.012;
        float widthZ = pixel * depth * depth * 2.1 + 0.012;
        float lineX = abs (fract (across + 0.5) - 0.5);
        float lineZ = abs (fract (ahead + 0.5) - 0.5);
        float grid = exp (-lineX * lineX / (widthX * widthX)) * min (1.0, 0.10 / widthX)
                   + exp (-lineZ * lineZ / (widthZ * widthZ)) * min (1.0, 0.10 / widthZ);

        // The tiles light up with the spectrum, bass nearest the middle.
        vec2  tile  = floor (vec2 (across, ahead));
        float level = spectrumAt (clamp (0.02 + abs (tile.x + 0.5) * 0.075, 0.0, 0.95));
        float lit   = level * level * smoothstep (0.35, 0.9, random1 (mod (tile, 512.0)));
        float fade  = exp (-depth * 0.10);

        colour = uPalette[0] * 0.03 + palette (0.45 + 0.35 * level) * lit * 0.30 * fade;
        colour += mix (uPalette[2], uPalette[1], smoothstep (0.0, 1.5, abs (p.x))) * grid * (0.55 + 0.9 * uBass + 0.9 * uBeat) * (0.25 + 0.75 * fade);

        // The sun shines on the ground, broken up by ripples.
        vec2 mirrored = vec2 (p.x + 0.02 * sin (down * 90.0 + uTime * 3.0) * (0.3 + down), HORIZON + down * 0.95);
        colour += sun (mirrored, radius, pixel * 6.0) * 0.16 * exp (-down * 1.8);
        colour += uPalette[3] * exp (-down * 22.0) * (0.22 + 0.5 * uBeat);
    }

    fragColour = vec4 (max (colour, 0.0), 1.0);
}
