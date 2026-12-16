#version 410 core

// Particle Storm: moves every particle, and launches new ones. One pixel is one particle.

#include "Common.glsl"

layout (location = 0) out vec4 position; // and remaining life, in seconds
layout (location = 1) out vec4 velocity; // and a random number that stays with the particle

uniform sampler2D uPositions;
uniform sampler2D uVelocities;
uniform float uBurst; // 1 on the frame where a beat lands

void main()
{
    ivec2 pixel = ivec2 (gl_FragCoord.xy);
    position = texelFetch (uPositions, pixel, 0);
    velocity = texelFetch (uVelocities, pixel, 0);

    vec3 a = random3 (vec2 (pixel) + fract (uTime * 0.7351) * 613.0);
    vec3 b = random3 (vec2 (pixel.yx) + fract (uTime * 0.3719) * 431.0 + 57.0);

    if (position.w <= 0.0)
    {
        // Bursts on beats, with a trickle in between.
        float chance = uBurst * 0.55 + uDeltaTime * (0.25 * uMid + 0.35 * uBass);

        if (a.x < chance)
        {
            float height = a.y * 2.0 - 1.0;
            float around = a.z * TAU;
            vec3 direction = vec3 (sqrt (1.0 - height * height) * vec2 (cos (around), sin (around)), height);

            // Most of a burst travels as a shell, and the rest fills it in.
            float speed = mix (0.25 + 1.2 * b.x, 1.25, step (0.45, b.y)) * (0.7 + 0.7 * uBass);
            position = vec4 (direction * 0.04, 1.0 + 2.2 * b.z);
            velocity = vec4 (direction * speed, b.x);
        }

        return;
    }

    // Swirl around a tilted axis, stirred by a smooth flow.
    vec3 p = position.xyz;
    vec3 axis = normalize (vec3 (0.35 * sin (uTime * 0.2), 1.0, 0.35 * cos (uTime * 0.2)));
    vec3 force = cross (axis, p) * (0.5 + 3.2 * uMid) - p * (0.35 + 0.5 * uMid);
    force += vec3 (sin (p.y * 4.0 + uTime), sin (p.z * 4.3 + uTime * 1.2), sin (p.x * 3.7 - uTime * 0.9)) * (0.25 + 1.1 * uTreble);

    velocity.xyz = velocity.xyz * exp (-1.1 * uDeltaTime) + force * uDeltaTime;
    position.xyz += velocity.xyz * uDeltaTime;
    position.w -= uDeltaTime;
}
