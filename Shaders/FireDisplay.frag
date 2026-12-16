#version 410 core

// Pixel Fire: turns heat into colour, keeping the pixels chunky.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPicture;

void main()
{
    float heat = texelFetch (uPicture, ivec2 (vUv * vec2 (textureSize (uPicture, 0))), 0).r;
    heat = floor (min (heat * 1.15, 1.0) * 24.0) / 24.0; // few colours, like an old 256-colour screen
    fragColour = vec4 (palette (heat) * smoothstep (0.0, 0.35, heat) * (0.5 + 1.1 * heat), 1.0);
}
