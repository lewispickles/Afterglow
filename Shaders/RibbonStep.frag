#version 410 core

// Scope Ribbons: lets old ribbons sink into the distance.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPrevious;
uniform float uSteps;

void main()
{
    vec2 p = centred (vUv);
    p = rotation (0.006 * sin (uTime * 0.23) * uSteps) * p * (1.0 + (0.010 + 0.012 * uBass) * uSteps);
    p.y += 0.0015 * sin (p.x * 3.0 + uTime) * uSteps;
    fragColour = vec4 (texture (uPrevious, uncentred (p)).rgb * pow (0.93, uSteps), 1.0);
}
