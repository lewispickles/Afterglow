#version 410 core

#include "Common.glsl"

uniform sampler2D uPositions;
uniform sampler2D uVelocities;

out vec3 vColour;

void main()
{
    int   width    = textureSize (uPositions, 0).x;
    ivec2 pixel    = ivec2 (gl_VertexID % width, gl_VertexID / width);
    vec4  position = texelFetch (uPositions, pixel, 0);
    vec4  velocity = texelFetch (uVelocities, pixel, 0);

    // A slowly turning camera.
    vec3 p = position.xyz;
    p.xz = rotation (uTime * 0.15) * p.xz;
    p.yz = rotation (0.3 * sin (uTime * 0.11)) * p.yz;
    float depth = p.z + 2.6;

    if (position.w <= 0.0 || depth < 0.2)
    {
        gl_Position = vec4 (2.0, 2.0, 2.0, 1.0); // off screen
        gl_PointSize = 1.0;
        vColour = vec3 (0.0);
        return;
    }

    gl_Position = vec4 (p.xy * vec2 (uResolution.y / uResolution.x, 1.0) * 2.1 / depth, 0.0, 1.0);

    // Points smaller than this would flicker, so they are dimmed instead of shrunk.
    float size = uResolution.y * (0.004 + 0.005 * velocity.w) * 2.0 / depth;
    gl_PointSize = max (size, 2.0);

    float fade = smoothstep (0.0, 0.7, position.w);
    float speed = length (velocity.xyz);
    vColour = palette (0.25 + 0.45 * speed + 0.25 * velocity.w) * fade * min (1.0, size * size / 4.0) * (0.28 + 0.30 * uBeat);
}
