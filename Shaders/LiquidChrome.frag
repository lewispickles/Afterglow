#version 410 core

// Liquid Chrome: polished metal blobs that swell, merge and fly apart with the music.

#include "Common.glsl"

in vec2 vUv;
out vec4 fragColour;

const int BLOBS = 7;

vec4 blobs[BLOBS]; // centre and radius

float smoothUnion (float a, float b, float k)
{
    float h = max (k - abs (a - b), 0.0) / k;
    return min (a, b) - h * h * k * 0.25;
}

float distanceTo (vec3 p)
{
    float d = length (p - blobs[0].xyz) - blobs[0].w;

    for (int i = 1; i < BLOBS; ++i)
        d = smoothUnion (d, length (p - blobs[i].xyz) - blobs[i].w, 0.42);

    // Treble makes the surface shiver.
    return d + 0.012 * uTreble * sin (p.x * 13.0 + uTime * 5.0) * sin (p.y * 14.0 - uTime * 4.0) * sin (p.z * 12.0);
}

vec3 normalAt (vec3 p)
{
    const vec2 e = vec2 (0.002, -0.002);
    return normalize (e.xyy * distanceTo (p + e.xyy) + e.yyx * distanceTo (p + e.yyx)
                    + e.yxy * distanceTo (p + e.yxy) + e.xxx * distanceTo (p + e.xxx));
}

// What the metal reflects: a bright sky above a dark floor, with strips of studio lighting.
vec3 room (vec3 d)
{
    d.xz = rotation (uTime * 0.15) * d.xz;
    vec3 sky    = mix (uPalette[3] * 0.9, uPalette[1] * 0.35, smoothstep (0.0, 0.75, d.y));
    vec3 ground = mix (uPalette[0] * 0.04, uPalette[2] * 0.30, smoothstep (-0.5, 0.0, d.y));
    vec3 colour = mix (ground, sky, smoothstep (-0.02, 0.03, d.y));
    colour += uPalette[4] * 0.9 * exp (-abs (d.y - 0.02) * 26.0) * (0.6 + 0.8 * uBeat);

    float lamps = smoothstep (0.86, 0.94, sin (atan (d.z, d.x) * 5.0)) * smoothstep (0.25, 0.32, d.y) * (1.0 - smoothstep (0.75, 0.85, d.y));
    return colour + mix (uPalette[4], vec3 (1.0), 0.5) * lamps * (1.3 + 1.2 * uMid);
}

void main()
{
    vec2 p = centred (vUv);

    // One large blob in the middle, with the others orbiting and thrown outwards by the beat.
    blobs[0] = vec4 (0.0, 0.05 * sin (uTime * 0.9), 0.0, 0.44 + 0.16 * uBass + 0.05 * uBeat);

    for (int i = 1; i < BLOBS; ++i)
    {
        float n = float (i);
        float level = spectrumAt ((n - 0.5) / float (BLOBS));
        float angle = uFlow * (0.45 + 0.07 * n) + n * 2.4;
        float reach = 0.62 + 0.20 * sin (uFlow * 0.37 + n * 1.7) + 0.16 * uBeat + 0.22 * level;
        blobs[i] = vec4 (cos (angle) * reach * 1.25, sin (angle * 0.83 + n) * reach * 0.85, sin (angle) * reach * 0.8, 0.13 + 0.17 * level);
    }

    vec3 eye = vec3 (0.0, 0.0, -3.4);
    vec3 ray = normalize (vec3 (p, 2.5));

    float t = 1.6, nearest = 10.0, d = 1.0;

    for (int i = 0; i < 72 && t < 5.2; ++i)
    {
        d = distanceTo (eye + ray * t);
        nearest = min (nearest, d);

        if (d < 0.0015)
            break;

        t += d * 0.9;
    }

    // A soft backdrop, with a halo around the metal that pulses with the bass.
    float r = length (p);
    vec3 colour = mix (uPalette[1] * 0.10, uPalette[0] * 0.02, smoothstep (0.0, 1.7, r));
    colour += paletteLoop (0.3 + r * 0.25 - uBeatPhase * 0.07) * exp (-max (nearest, 0.0) * 5.5) * (0.07 + 0.22 * uBass + 0.25 * uBeat);

    if (d < 0.01)
    {
        vec3  n = normalAt (eye + ray * t);
        float facing = max (dot (n, -ray), 0.0);
        vec3  metal = room (reflect (ray, n)) * (0.55 + 0.45 * pow (1.0 - facing, 3.0));

        // A thin film of colour towards the edges, like oil on water.
        metal += paletteLoop (facing * 0.9 + uFlow * 0.05) * pow (1.0 - facing, 2.0) * 0.35;
        metal *= 0.55 + 0.45 * smoothstep (-0.9, 0.6, n.y);
        colour = mix (metal, colour, smoothstep (0.0015, 0.01, d));
    }

    fragColour = vec4 (colour, 1.0);
}
