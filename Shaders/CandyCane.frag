#version 410 core

// Candy Cane Tunnel: spinning down an endless striped tube hung with lights.

#include "Common.glsl"
#include "Winter.glsl"

in vec2 vUv;
out vec4 fragColour;

const float STRIPES = 6.0;
const float STRINGS = 12.0; // of lights

void main()
{
    vec2  p = centred (vUv);
    p -= vec2 (0.26 * sin (uTime * 0.37), 0.18 * cos (uTime * 0.29)) * (1.0 - smoothstep (0.0, 1.8, length (p)));
    float r = max (length (p), 0.002);
    float pixel = 2.0 / uResolution.y;

    float depth = 0.62 / r;
    float along = depth + uFlow * 1.5;
    float angle = atan (p.y, p.x) / TAU;

    // The walls bulge where a beat is passing.
    float fromPulse = (r - (1.0 - uBeat) * 1.9) * 3.0;
    float pulse = exp (-fromPulse * fromPulse) * uBeat;
    float twist = angle * STRIPES + along * 0.85 + 0.35 * sin (along * 0.5) + 0.25 * pulse;

    // Broad red stripes with a thin one between, as on the real thing.
    float across = abs (fract (twist) - 0.5);
    float soft = clamp (pixel * (STRIPES / (TAU * r) + 0.53 / (r * r)) * 1.2, 0.004, 0.5);
    float broad = 1.0 - smoothstep (0.21 - soft, 0.21 + soft, across);
    float thin  = smoothstep (0.36 - soft, 0.36 + soft, across) * (1.0 - smoothstep (0.41 - soft, 0.41 + soft, across));
    float red   = max (broad, thin) * (1.0 - smoothstep (0.25, 0.5, soft)) + 0.5 * smoothstep (0.25, 0.5, soft);

    // Each ring of the tunnel is lit by one part of the spectrum.
    float ring  = along * 1.3;
    float level = mix (spectrumAt (fract (floor (ring) * 0.173) * 0.85 + 0.05), spectrumAt (fract (floor (ring + 1.0) * 0.173) * 0.85 + 0.05),
                       smoothstep (0.0, 1.0, fract (ring)));
    vec3  colour = mix (uPalette[4] * 0.60, uPalette[1] * 0.95, red) * (0.10 + 0.62 * level * level + 0.9 * pulse) * mix (1.0, 0.55, smoothstep (0.7, 2.0, r));

    // A glossy highlight that runs round the sugar coating.
    float gloss = pow (0.5 + 0.5 * cos ((angle - 0.28 + 0.03 * sin (along * 1.7)) * TAU), 26.0);
    colour += vec3 (1.0, 0.95, 0.92) * gloss * 0.35 * (0.5 + uMid);

    // Fairy lights along the walls.
    vec2  cell = vec2 (angle * STRINGS + 0.06 * sin (along * 2.0), along * 2.2);
    vec2  which = vec2 (mod (floor (cell.x), STRINGS), floor (cell.y));
    vec2  q = (fract (cell) - 0.5) * vec2 (TAU * r / STRINGS, r * r / (0.62 * 2.2));
    float chance = random1 (which + 11.0);
    float turn = mod (which.x + which.y + floor (uBeatPhase + 0.5), 3.0) < 0.5 ? 1.0 : 0.0;
    float size = 0.045 * r + pixel;
    float bulb = exp (-dot (q, q) / (size * size));
    colour += palette (0.35 + 0.65 * chance) * bulb * (1.0 + 2.4 * spectrumAt (0.1 + 0.8 * chance) + 2.0 * turn * uBeat) * smoothstep (0.08, 0.3, r);

    // It fades into a warm glow at the far end.
    colour *= smoothstep (0.02, 0.60, r);
    colour += mix (uPalette[3], vec3 (1.0, 0.75, 0.45), 0.5) * (0.22 + 0.5 * uBass + 0.5 * uBeat) * exp (-r * 6.5);

    // Snow blows towards you.
    float flake = 0.0;

    for (int layer = 0; layer < 3; ++layer)
    {
        float n = float (layer);
        float wedges = 26.0 + 17.0 * n;
        float at = (angle + 0.5) * wedges;
        vec3  rnd = random3 (vec2 (floor (at), n * 13.0 + 2.0));
        float z = fract (rnd.x - uFlow * (0.16 + 0.08 * rnd.y));
        float head = (0.06 + 0.35 * rnd.z) * (1.0 / max (z, 0.03) - 0.9);
        vec2  away = vec2 ((fract (at) - 0.5) / wedges * TAU * r, r - head);
        float wide = 0.004 + 0.016 * (1.0 - z);
        flake += exp (-dot (away, away) / (wide * wide)) * (1.0 - z);
    }

    colour += vec3 (0.80, 0.90, 1.0) * flake * 0.9;
    fragColour = vec4 (colour, 1.0);
}
