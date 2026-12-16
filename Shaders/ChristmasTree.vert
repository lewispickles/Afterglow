#version 410 core

// Christmas Tree: every needle, light, bauble and snowflake is a point of light.

#include "Common.glsl"

const int NUM_POINTS = 16000; // must match VisualMode.cpp
const int STAR = 260, BAUBLES = 110, GARLAND = 2200, FLOOR = 3200, SNOW = 1600; // the rest are needles

const float BOTTOM = -0.72, HEIGHT = 1.42;

out vec3 vColour;

// How wide the tree is, from 0 at the bottom to 1 at the top. It has tiers of branches.
float treeRadius (float h)
{
    return (1.0 - h) * 0.62 * (0.80 + 0.34 * (1.0 - fract (h * 6.0))) + 0.012;
}

void main()
{
    int   i = gl_VertexID;
    vec3  rnd = random3 (vec2 (float (i % 251) + 0.5, float (i / 251) * 1.7 + 3.0));
    vec3  p;
    float size, light = 1.0;
    float turn = uFlow * 0.28;

    if (i < STAR)
    {
        // A five-pointed star that faces the camera and flares on the beat.
        float a = TAU * float (i) / float (STAR);
        float point = abs (fract (a / TAU * 5.0) * 2.0 - 1.0);
        float r = mix (0.042, 0.115, point) * (1.0 + 0.45 * uBeat) * sqrt (rnd.x);
        p = vec3 (sin (a) * r, BOTTOM + HEIGHT + 0.07 + cos (a) * r, 0.0);
        p.xz = rotation (-uTime * 0.15) * p.xz;
        size = 0.016;
        vColour = mix (uPalette[4], vec3 (1.0), 0.3);
        light = 0.35 + 1.1 * uBeat;
    }
    else if (i < STAR + BAUBLES)
    {
        // Each bauble swells with its own part of the spectrum.
        float n = float (i - STAR);
        float h = 0.04 + 0.86 * n / float (BAUBLES);
        float a = n * 2.39996 + turn;
        float level = spectrumAt (fract (n * 0.7549) * 0.9 + 0.04);
        p = vec3 (cos (a), 0.0, sin (a)) * treeRadius (h) * 1.04;
        p.y = BOTTOM + h * HEIGHT;
        size = 0.030 + 0.045 * level;
        vColour = palette (0.45 + 0.50 * fract (n * 0.5698));
        light = 0.35 + 1.5 * level * level;
    }
    else if (i < STAR + BAUBLES + GARLAND)
    {
        // A string of lights spirals up the tree, with pulses running along it.
        float h = float (i - STAR - BAUBLES) / float (GARLAND);
        float a = h * TAU * 8.0 + turn;
        p = vec3 (cos (a), 0.0, sin (a)) * treeRadius (h) * 1.08;
        p.y = BOTTOM + h * HEIGHT * 0.98 + 0.012 * (rnd.x - 0.5);
        float pulse = pow (0.5 + 0.5 * cos (TAU * (h * 5.0 - uBeatPhase * 0.5)), 10.0);
        float level = spectrumAt (0.04 + h * 0.9);
        size = 0.009 + 0.010 * pulse;
        vColour = paletteLoop (0.5 + h * 2.5 - uFlow * 0.07);
        light = 0.22 + 1.2 * level * level + 1.1 * pulse;
    }
    else if (i < STAR + BAUBLES + GARLAND + FLOOR)
    {
        // Light swirls across the snow beneath, pushed outwards by the bass.
        float r = 0.30 + 1.75 * sqrt (rnd.x);
        float a = rnd.y * TAU + turn * 1.6 / r;
        float ripple = exp (-abs (r - 0.3 - (1.0 - uBeat) * 1.5) * 7.0) * uBeat;
        p = vec3 (cos (a) * r, BOTTOM - 0.03 + 0.05 * ripple + 0.02 * rnd.z * uBass, sin (a) * r);
        size = 0.007 + 0.005 * rnd.z;
        vColour = mix (uPalette[4], palette (0.2 + 0.6 * rnd.z), 0.55);
        light = (0.10 + 0.22 * uBass + 1.3 * ripple) * exp (-r * 0.55);
    }
    else if (i < STAR + BAUBLES + GARLAND + FLOOR + SNOW)
    {
        float fall = fract (rnd.y - uTime * (0.045 + 0.03 * rnd.z));
        p = vec3 ((rnd.x - 0.5) * 4.6 + 0.07 * sin (uTime + rnd.z * 40.0), BOTTOM + fall * 2.3, (fract (rnd.z * 57.0) - 0.5) * 3.2);
        size = 0.010 + 0.010 * rnd.z;
        vColour = vec3 (0.70, 0.85, 1.0);
        light = 0.40 * smoothstep (0.0, 0.1, fall);
    }
    else
    {
        // Needles, denser towards the tips of the branches.
        float h = 1.0 - sqrt (rnd.x);
        float a = rnd.y * TAU + turn;
        float out_ = pow (rnd.z, 0.35);
        p = vec3 (cos (a), 0.0, sin (a)) * treeRadius (h) * out_;
        p.y = BOTTOM + h * HEIGHT - 0.05 * out_ * (1.0 - h);
        size = 0.0085;
        vColour = mix (uPalette[1], uPalette[2], 0.12 * rnd.y);
        light = (0.16 + 0.34 * spectrumAt (0.04 + h * 0.9) + 0.10 * uBeat) * out_;
    }

    // A camera that drifts slowly from side to side.
    p.xz = rotation (uTime * 0.15) * p.xz;
    p.yz = rotation (0.14 + 0.05 * sin (uTime * 0.19)) * p.yz;
    float depth = p.z + 2.75;

    if (depth < 0.25)
    {
        gl_Position = vec4 (2.0, 2.0, 2.0, 1.0); // off screen
        gl_PointSize = 1.0;
        vColour = vec3 (0.0);
        return;
    }

    gl_Position = vec4 ((p.xy + vec2 (0.0, -0.02)) * vec2 (uResolution.y / uResolution.x, 1.0) * 2.75 / depth, 0.0, 1.0);

    // Points smaller than this would flicker, so they are dimmed instead of shrunk.
    float pixels = uResolution.y * size * 2.75 / depth;
    gl_PointSize = max (pixels, 2.0);

    // Dim the far side, so that the near side stands out.
    vColour *= light * min (1.0, pixels * pixels / 4.0) * mix (1.0, 0.25, smoothstep (2.4, 3.4, depth));
}
