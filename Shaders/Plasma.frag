#version 410 core

// Demo Plasma: overlapping sine waves in banded colours, as seen in many a 1990s demo.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

void main()
{
    // Chunky pixels are part of the look.
    float size = max (floor (uResolution.y / 240.0), 1.0);
    vec2 p = centred ((floor (gl_FragCoord.xy / size) + 0.5) * size / uResolution) * 1.5;
    float t = uFlow * 0.7;

    vec2 c1 = vec2 (sin (t * 0.53), cos (t * 0.41)) * 1.1;
    vec2 c2 = vec2 (cos (t * 0.37), sin (t * 0.61)) * 1.3;

    float v = sin (p.x * 2.6 + t)
            + sin ((p.y * 2.2 + t * 0.8) + sin (p.x * 1.3 + t * 0.5))
            + sin (length (p - c1) * (4.6 + 1.5 * uBass) - t * 1.6)
            + sin (length (p - c2) * 3.4 + t * 1.1);

    // Each ring of the plasma answers to a different part of the spectrum.
    float level = spectrumAt (fract (v * 0.25 + 0.5) * 0.9);
    float shade = floor (fract (v * 0.22 + uBeatPhase * 0.06) * 32.0) / 32.0;
    float ridge = 0.5 + 0.5 * sin (v * PI * 1.5);

    vec3 colour = paletteLoop (shade) * (0.12 + 0.50 * ridge * ridge) * (0.45 + 1.1 * level + 0.35 * uBeat);
    fragColour = vec4 (colour, 1.0);
}
