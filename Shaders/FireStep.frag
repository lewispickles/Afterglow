#version 410 core

// Pixel Fire: the classic demo-scene fire. Heat rises from the spectrum, cooling as it goes.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPrevious;

void main()
{
    ivec2 size  = ivec2 (uResolution);
    ivec2 pixel = ivec2 (gl_FragCoord.xy);
    vec3  noise = random3 (vec2 (pixel) + fract (uTime) * 517.0);

    if (pixel.y < 3)
    {
        // Mirrored, with the bass in the middle.
        float level = spectrumAt (pow (abs (vUv.x * 2.0 - 1.0), 1.3) * 0.9);
        fragColour = vec4 (vec3 (pow (level, 1.5) * (0.55 + 0.75 * noise.x) + 0.25 * uBeat * level), 1.0);
        return;
    }

    float heat = 0.0;
    int drift = int (floor (noise.y * 3.0)) - 1;

    for (int x = -1; x <= 1; ++x)
        heat += texelFetch (uPrevious, ivec2 (clamp (pixel.x + x + drift, 0, size.x - 1), pixel.y - 2), 0).r;

    heat += texelFetch (uPrevious, ivec2 (pixel.x, pixel.y - 3), 0).r;
    fragColour = vec4 (vec3 (max (heat / 4.0 - 0.004 - 0.016 * noise.z, 0.0)), 1.0);
}
