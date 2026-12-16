#version 410 core

// The last step: bloom, colour fringing, tone mapping, grain and the CRT look.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPicture;
uniform sampler2D uBloom;
uniform float uBloomScale;
uniform float uCrt;

void main()
{
    vec2 fromCentre = vUv - 0.5;
    vec2 uv = vUv;

    // A CRT's glass bulges slightly.
    uv += fromCentre * dot (fromCentre, fromCentre) * 0.10 * uCrt;

    // Red and blue spread apart towards the edges, more so on beats.
    vec2 fringe = fromCentre * dot (fromCentre, fromCentre) * (0.006 + 0.006 * uBeat + 0.006 * uCrt);
    vec3 colour = vec3 (texture (uPicture, uv + fringe).r, texture (uPicture, uv).g, texture (uPicture, uv - fringe).b);
    colour += texture (uBloom, uv).rgb * uBloomScale * 0.75;

    if (uCrt > 0.5)
    {
        // About 270 scanlines, however large the window is, but never finer than the screen can show.
        float lines = min (270.0, uResolution.y / 3.0);
        float scan  = 0.5 + 0.5 * cos (uv.y * lines * TAU);
        colour *= mix (0.55, 1.25, scan);

        // The mask of red, green and blue stripes.
        int stripe = int (gl_FragCoord.x) % 3;
        colour *= vec3 (stripe == 0 ? 1.2 : 0.9, stripe == 1 ? 1.2 : 0.9, stripe == 2 ? 1.2 : 0.9);

        colour *= 1.0 - 1.5 * pow (dot (fromCentre, fromCentre), 1.1);
        vec2 outside = step (vec2 (0.5), abs (uv - 0.5));
        colour *= 1.0 - max (outside.x, outside.y);
    }

    // Compress the highlights, then convert from linear light to what screens expect.
    colour = 1.0 - exp (-max (colour, 0.0) * 1.35);
    colour = pow (colour, vec3 (1.0 / 1.6));

    // Film grain. It also hides banding in the dark gradients.
    float grain = random1 (gl_FragCoord.xy + fract (uTime * 7.13) * 911.0) - 0.5;
    fragColour = vec4 (colour + grain * 0.018, 1.0);
}
