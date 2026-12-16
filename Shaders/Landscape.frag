#version 410 core

// Spectrum Landscape: flying over mountains made from the last few seconds of music.
// The bass forms the ridge in the middle and the treble falls away to both sides.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uHistory; // a row for each moment, newest first
uniform float uScroll;      // how far the rows have moved towards the next one

const float ROWS = 64.0;    // must match SpectrumLandscape.h
const float ROW_SPACING = 0.12;
const float HALF_WIDTH = 3.2;
const float COLUMNS = 24.0; // on each side
const float PEAK = 1.05;
const float FAR = ROWS * ROW_SPACING;

float heightAt (vec2 p)
{
    float band  = abs (p.x) / HALF_WIDTH;
    float row   = p.y / ROW_SPACING - uScroll;
    float level = texture (uHistory, vec2 (0.02 + band * 0.94, (row + 0.5) / ROWS)).r;
    return PEAK * level * level * smoothstep (1.0, 0.75, band);
}

void main()
{
    vec2  p = centred (vUv);
    float pixel = 2.0 / uResolution.y;

    vec3 eye = vec3 (0.75 * sin (uTime * 0.17), 1.55 + 0.12 * sin (uTime * 0.23), -1.5);
    vec3 ray = normalize (vec3 (p.x, p.y - 0.42, 1.75));
    ray.xz = rotation (0.16 * sin (uTime * 0.17)) * ray.xz;

    // The sky: a glow on the horizon, and stars.
    float up = abs (ray.y);
    vec3 colour = uPalette[1] * 0.12 * exp (-up * 5.0) + uPalette[3] * (0.05 + 0.13 * uBeat) * exp (-up * 22.0);
    vec2 grid = vUv * uResolution / (uResolution.y / 160.0);
    vec2 within = fract (grid) - 0.5;
    float star = step (0.988, random1 (floor (grid))) * exp (-dot (within, within) * 30.0);
    colour += star * (0.25 + 0.5 * uTreble) * smoothstep (0.0, 0.25, ray.y);

    // The mountains only fill a thin slab, so look for them just where the ray crosses it.
    if (ray.y < 0.0)
    {
        float t   = (PEAK - eye.y) / ray.y;
        float end = min (-eye.y / ray.y, (FAR - eye.z) / ray.z);
        float previous = t;
        bool hit = false;

        // Take longer steps while high above the ground, and short ones close to it.
        for (int i = 0; i < 200 && t < end; ++i)
        {
            vec3 q = eye + ray * t;
            float above = q.y - heightAt (q.xz);
            hit = above <= 0.001;

            if (hit)
                break;

            previous = t;
            t += max (above * 0.25, 0.004 * t);
        }

        // The flat ground at the bottom of the slab.
        if (! hit && -eye.y / ray.y <= end)
        {
            hit = true;
            t = end;
        }

        if (hit)
        {
            for (int i = 0; i < 6; ++i)
            {
                float middle = 0.5 * (previous + t);
                vec3 q = eye + ray * middle;

                if (q.y <= heightAt (q.xz)) t = middle;
                else                        previous = middle;
            }

            vec3  q = eye + ray * t;
            float h = heightAt (q.xz) / PEAK;
            float row = q.z / ROW_SPACING - uScroll;

            // Keep the lines about a pixel and a half wide, and dim them where they crowd together.
            float across = pixel * t * 0.9;
            float along  = across / clamp (-ray.y * 1.6, 0.12, 1.0);
            float columnSpacing = HALF_WIDTH / COLUMNS;
            float toRow    = abs (fract (row + 0.5) - 0.5) * ROW_SPACING;
            float toColumn = abs (fract (q.x / columnSpacing + 0.5) - 0.5) * columnSpacing;
            float lines = exp (-toRow * toRow / (along * along)) * min (1.0, 0.030 / along)
                        + exp (-toColumn * toColumn / (across * across)) * min (1.0, 0.030 / across) * 0.55;

            float fog   = exp (-max (q.z, 0.0) * 0.20) * smoothstep (FAR, FAR * 0.7, q.z);
            float side  = smoothstep (HALF_WIDTH * 1.6, HALF_WIDTH * 0.8, abs (q.x));
            float front = exp (-abs (q.z) * 2.5);
            vec3  tint  = palette (0.12 + h);

            vec3 land = tint * lines * (0.22 + 1.5 * h + 0.6 * front * uBeat) + tint * h * h * (0.03 + 0.07 * front) + uPalette[0] * 0.015;
            colour = mix (colour, land * side, fog);
        }
    }

    fragColour = vec4 (colour, 1.0);
}
