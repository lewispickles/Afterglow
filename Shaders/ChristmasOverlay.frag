#version 410 core

// Christmas mode: drawn over every visual. Fairy lights along the top, snow, a snowdrift
// along the bottom, and now and then a certain sleigh.

#include "Common.glsl"
#include "Winter.glsl"

in vec2 vUv;
out vec4 fragColour; // the alpha hides what is behind
uniform float uAmount; // fades the whole thing in and out
uniform float uSnow;   // 0 for visuals that have their own

const float BULB_SPACING = 0.155;
const vec3 BULBS[5] = vec3[5] (vec3 (1.0, 0.04, 0.03), vec3 (0.04, 0.85, 0.10), vec3 (1.0, 0.50, 0.03),
                               vec3 (0.04, 0.22, 1.0), vec3 (1.0, 0.08, 0.50));

// The wire hangs in loops, and sways a little.
float wireAt (float x)
{
    float across = fract (x / 0.93 + 0.5) * 2.0 - 1.0;
    return 0.985 - 0.115 * (1.0 - across * across) * (1.0 + 0.08 * sin (uTime * 0.8 + floor (x / 0.93 + 0.5)));
}

void cover (inout vec4 colour, vec3 paint, float amount)
{
    colour = colour * (1.0 - amount) + vec4 (paint, 1.0) * amount;
}

void main()
{
    vec2  p = centred (vUv);
    float pixel = 2.0 / uResolution.y;
    vec4  colour = vec4 (0.0);

    // The sleigh crosses every 50 seconds.
    float crossing = fract (uTime / 50.0 + 0.8) * 50.0;

    if (uSnow > 0.0 && crossing < 13.0)
    {
        float edge = uResolution.x / uResolution.y + 0.6;
        vec2  at = vec2 (mix (-edge, edge, crossing / 13.0), 0.42 + 0.10 * sin (crossing * 0.8));
        vec2  flying = sleigh ((p - at) / 0.20, pixel / 0.20);
        cover (colour, vec3 (0.015, 0.012, 0.03), flying.x * uSnow);
        colour.rgb += vec3 (3.0, 0.15, 0.08) * flying.y * uSnow;

        // Stardust behind it.
        vec2  behind = p - at + vec2 (0.2, 0.03);
        vec2  grid = p * 46.0;
        float dust = exp (-abs (behind.y) * 16.0) * smoothstep (0.0, -0.1, behind.x) * exp (behind.x * 1.6);
        float twinkle = 0.5 + 0.5 * sin (uTime * 9.0 + random1 (floor (grid) + 70.0) * 60.0);
        colour.rgb += vec3 (1.0, 0.75, 0.3) * 2.2 * dust * twinkle * step (0.70, random1 (floor (grid) + 9.0))
                        * exp (-dot (fract (grid) - 0.5, fract (grid) - 0.5) * 22.0) * uSnow;
    }

    float snow = min (snowfall (p, 5), 1.0) * uSnow;
    cover (colour, vec3 (0.75, 0.86, 1.0), snow * 0.62);

    // The drift bounces gently with the bass.
    float drift = -0.955 + 0.022 * sin (p.x * 2.3 + 0.7) + 0.013 * sin (p.x * 5.9) + 0.022 * uBass;
    float inDrift = smoothstep (pixel, -pixel, p.y - drift) * uSnow;
    cover (colour, mix (vec3 (0.10, 0.17, 0.36), vec3 (0.62, 0.74, 0.95), smoothstep (-0.09, 0.0, p.y - drift)), inDrift);

    // The wire, then the bulbs. Only the nearest few bulbs can touch this pixel.
    if (p.y > 0.55)
    {
        cover (colour, vec3 (0.005, 0.02, 0.008), smoothstep (0.0065, 0.0035, abs (p.y - wireAt (p.x))));
        float nearest = round (p.x / BULB_SPACING);

        for (float i = nearest - 2.0; i <= nearest + 2.0; ++i)
        {
            vec2  at = vec2 (i * BULB_SPACING, wireAt (i * BULB_SPACING));
            vec2  q = p - at;
            vec3  tint = BULBS[int (mod (i, 5.0))];

            // Every third light takes its turn on each beat, and all follow the spectrum.
            float turn = mod (i + floor (uBeatPhase + 0.5), 3.0) < 0.5 ? 1.0 : 0.0;
            float level = 0.18 + 0.75 * spectrumAt (fract (i * 0.137) * 0.8 + 0.05) + 1.3 * turn * uBeat;

            float bulb = toBlob (q, vec2 (0.0, -0.040), vec2 (0.0155, 0.027));
            cover (colour, vec3 (0.02, 0.05, 0.025), smoothstep (pixel, -pixel, max (abs (q.x) - 0.009, abs (q.y + 0.010) - 0.011)));
            cover (colour, tint * level * 2.3 + level * level * 0.35, smoothstep (pixel, -pixel, bulb));
            colour.rgb += tint * level * 0.30 * exp (-max (bulb, 0.0) * 24.0) * smoothstep (0.55, 0.75, p.y);
        }
    }

    fragColour = colour * uAmount;
}
