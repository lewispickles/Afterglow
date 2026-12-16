#version 410 core

// Neon Tunnel: flying through a tube whose panels light up with the spectrum.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

const float SPOKES = 24.0;

void main()
{
    vec2  p = centred (vUv);
    p -= vec2 (0.30 * sin (uTime * 0.31), 0.20 * cos (uTime * 0.43)) * (1.0 - smoothstep (0.0, 1.8, length (p)));
    float r = max (length (p), 0.002);
    float pixel = 2.0 / uResolution.y;

    // Distance along the tunnel, and angle around it with a twist.
    float depth  = 0.55 / r;
    float along  = depth * 1.6 + uFlow * 2.2;
    float around = fract (atan (p.y, p.x) / TAU + 0.035 * sin (depth * 0.6 + uTime * 0.3) + uTime * 0.012) * SPOKES;

    vec2 panel = floor (vec2 (around, along));
    vec2 within = fract (vec2 (around, along)) - 0.5;

    // Mirror the spectrum, so that bass is at the bottom and treble at the top.
    float position = abs (fract (panel.x / SPOKES + 0.25) * 2.0 - 1.0);
    float level = spectrumAt (position * 0.92 + 0.03);
    float flicker = random1 (panel + 7.0);
    float lit = smoothstep (0.25, 1.0, level * (0.55 + 0.6 * flicker)) * step (0.30, flicker);

    // Keep the neon lines crisp near the edge and stop them shimmering far away.
    float ringPixel  = pixel * 1.6 * 0.55 / (r * r);
    float spokePixel = pixel * SPOKES / (TAU * r);
    float ring  = exp (-max (0.5 - abs (within.y), 0.0) / (0.022 + ringPixel)) * min (1.0, 0.45 / (ringPixel + 0.001));
    float spoke = exp (-max (0.5 - abs (within.x), 0.0) / (0.020 + spokePixel)) * min (1.0, 0.45 / (spokePixel + 0.001));
    float fog = smoothstep (0.03, 0.75, r);

    // A pulse of light runs down the tunnel on each beat.
    float pulse = exp (-abs (r - (1.0 - uBeat) * 1.8) * 4.0) * uBeat;

    vec3 colour = paletteLoop (panel.y * 0.035 + uBeatPhase * 0.05) * ring * (0.55 + 1.1 * uBass);
    colour += palette (0.25 + 0.5 * position) * spoke * (0.30 + 0.5 * uMid);
    colour += palette (0.2 + 0.75 * level) * lit * 0.9 * smoothstep (0.5, 0.38, max (abs (within.x), abs (within.y)));
    colour *= fog * (1.0 + 2.0 * pulse);
    colour += uPalette[3] * (0.08 + 0.55 * uBass + 0.5 * uBeat) * exp (-r * 7.0);

    fragColour = vec4 (colour, 1.0);
}
