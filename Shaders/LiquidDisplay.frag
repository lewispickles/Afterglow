#version 410 core

// Liquid Feedback: lights the trails as if they were the surface of a liquid.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;
uniform sampler2D uPicture;

float heightAt (vec2 uv)
{
    return dot (texture (uPicture, uv).rgb, vec3 (0.4));
}

void main()
{
    vec2 texel  = 1.5 / uResolution;
    vec3 colour = texture (uPicture, vUv).rgb;
    vec2 slope  = vec2 (heightAt (vUv + vec2 (texel.x, 0.0)) - heightAt (vUv - vec2 (texel.x, 0.0)),
                        heightAt (vUv + vec2 (0.0, texel.y)) - heightAt (vUv - vec2 (0.0, texel.y)));

    float shine = clamp (dot (slope, vec2 (-0.7, 0.7)) * 5.0, -0.5, 1.0);

    // Layers of different colours blend towards grey, so push them apart again.
    float grey = dot (colour, vec3 (0.333));
    colour = max (mix (vec3 (grey), colour, 1.9), 0.0);
    colour *= grey / (grey + 0.10);

    fragColour = vec4 (colour * (1.1 + 0.9 * shine), 1.0);
}
