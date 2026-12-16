#version 410 core

#include "Common.glsl"

uniform float uColour;
uniform float uBrightness;

in float vAcross;
in float vAlong;
out vec4 fragColour;

void main()
{
    float shape = exp (-vAcross * vAcross * 5.0);
    fragColour = vec4 (paletteLoop (uColour * 0.5 + 0.12 * sin (vAlong * TAU) + uBeatPhase * 0.02) * shape * uBrightness, 1.0);
}
