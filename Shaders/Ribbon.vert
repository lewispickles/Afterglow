#version 410 core

// Turns the waveform into a ribbon, with two vertices for each point along it.

#include "Common.glsl"

uniform int   uShape;       // 0 line, 1 circle, 2 left against right
uniform float uThickness;
uniform float uScale;
uniform float uOffset;
uniform int   uStart;

out float vAcross;  // -1 to 1 from one edge to the other
out float vAlong;   // 0 to 1 from one end to the other

const int POINTS = 480; // must match VisualMode.cpp
const int DELAY  = 24;  // in points

vec2 sampleAt (int point)
{
    int i = uStart + point * 2;
    return (texelFetch (uWaveform, ivec2 (i - 1, 0), 0).rg
              + 2.0 * texelFetch (uWaveform, ivec2 (i, 0), 0).rg
              + texelFetch (uWaveform, ivec2 (i + 1, 0), 0).rg) * 0.25;
}

vec2 position (int point)
{
    vec2  level  = sampleAt (point) * uScale;
    float mono   = (level.x + level.y) * 0.5;
    float along  = float (point) / float (POINTS - 1);
    float aspect = uResolution.x / uResolution.y;

    if (uShape == 0)
        return vec2 ((along * 2.0 - 1.0) * aspect * 1.01, mono + uOffset);

    if (uShape == 1)
    {
        // Flatten both ends, so that they meet.
        mono *= smoothstep (0.0, 0.1, along) * smoothstep (1.0, 0.9, along);
        float angle = along * TAU + uTime * 0.2;
        return (uOffset * (1.0 + 0.25 * uBass) + mono) * vec2 (cos (angle), sin (angle));
    }

    // The right channel is slightly delayed, which opens the shape into loops. Without
    // that, mono music would be a straight line.
    float delayed = sampleAt (point + DELAY).y * uScale;
    return vec2 (level.x - delayed, level.x + delayed) * vec2 (1.0, 0.62);
}

void main()
{
    int  point   = gl_VertexID / 2;
    vec2 here    = position (point);
    vec2 forward = position (min (point + 1, POINTS - 1)) - position (max (point - 1, 0)) + vec2 (1.0e-5, 0.0);

    vAcross = (gl_VertexID & 1) == 0 ? -1.0 : 1.0;
    vAlong  = float (point) / float (POINTS - 1);

    vec2 p = here + normalize (vec2 (-forward.y, forward.x)) * vAcross * uThickness;
    gl_Position = vec4 (p * vec2 (uResolution.y / uResolution.x, 1.0), 0.0, 1.0);
}
