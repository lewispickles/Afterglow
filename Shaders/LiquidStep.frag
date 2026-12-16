#version 410 core

// Liquid Feedback: stirs, zooms and fades the last frame.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPrevious;
uniform float uSteps;

void main()
{
    vec2  p = centred (vUv);
    float r = length (p);

    // Zoom out from the centre on the bass, with a slow turn that changes direction.
    float zoom = 0.006 + 0.016 * uBass + 0.022 * uBeat;
    float turn = 0.012 * sin (uTime * 0.17) + 0.010 * uMid * sin (uTime * 0.41 + r * 2.5);
    p = rotation (turn * uSteps) * p * (1.0 - zoom * uSteps * (0.55 + 0.45 * r));

    // Stir it with overlapping waves.
    vec2 stir = vec2 (sin (p.y * 4.3 + uFlow * 0.9) + 0.5 * sin (p.y * 9.1 - uFlow * 1.3 + p.x * 3.0),
                      cos (p.x * 4.7 - uFlow * 0.8) + 0.5 * cos (p.x * 8.3 + uFlow * 1.1 - p.y * 4.0));
    p += stir * 0.0030 * (0.6 + 1.6 * uMid) * uSteps;

    vec3 colour = texture (uPrevious, uncentred (p)).rgb;

    // Let the colours drift as they age, then fade.
    colour = mix (colour, colour.brg, 0.010 * uSteps);
    colour *= pow (0.972, uSteps);
    fragColour = vec4 (max (colour - 0.0004 * uSteps, 0.0), 1.0);
}
