#version 410 core

// Phosphor Scope: the afterglow of an old oscilloscope tube.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPrevious;
uniform float uSteps;

void main()
{
    fragColour = vec4 (texture (uPrevious, vUv).rgb * pow (0.80, uSteps), 1.0);
}
