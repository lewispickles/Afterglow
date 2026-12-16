// Shared by most shaders. VisualMode.cpp sets all of these.

uniform vec2  uResolution;  // of the picture being drawn, in pixels
uniform float uTime;        // in seconds
uniform float uDeltaTime;   // seconds since the last frame
uniform float uFlow;        // like time, but runs faster when the music is louder
uniform float uBeatPhase;   // rises smoothly by 1 on each beat
uniform float uBass;        // energy, 0 to 1
uniform float uMid;
uniform float uTreble;
uniform float uBeat;        // jumps to 1 on each beat, then fades
uniform sampler2D uSpectrum; // 64 levels from low to high, each 0 to 1
uniform sampler2D uWaveform; // left and right samples, oldest first
uniform vec3  uPalette[5];  // from dark to bright

const float PI  = 3.14159265;
const float TAU = 6.28318531;

// A palette colour. t runs from 0 (dark) to 1 (bright).
vec3 palette (float t)
{
    t = clamp (t, 0.0, 1.0) * 4.0;
    int i = min (int (t), 3);
    return mix (uPalette[i], uPalette[i + 1], smoothstep (0.0, 1.0, t - float (i)));
}

// The same, going back and forth forever as t increases.
vec3 paletteLoop (float t)
{
    return palette (abs (fract (t) * 2.0 - 1.0));
}

// The level at a point in the spectrum. x runs from 0 (bass) to 1 (treble).
float spectrumAt (float x)
{
    return texture (uSpectrum, vec2 (x, 0.5)).r;
}

mat2 rotation (float angle)
{
    float c = cos (angle), s = sin (angle);
    return mat2 (c, s, -s, c);
}

// Repeatable random numbers from 0 to 1.
float random1 (vec2 p)
{
    vec3 q = fract (vec3 (p.xyx) * 0.1031);
    q += dot (q, q.yzx + 33.33);
    return fract ((q.x + q.y) * q.z);
}

vec3 random3 (vec2 p)
{
    vec3 q = fract (vec3 (p.xyx) * vec3 (0.1031, 0.1030, 0.0973));
    q += dot (q, q.yxz + 33.33);
    return fract ((q.xxy + q.yzz) * q.zyx);
}

// Coordinates with the origin in the centre and y from -1 to 1, so circles stay round.
vec2 centred (vec2 uv)
{
    return (uv * 2.0 - 1.0) * vec2 (uResolution.x / uResolution.y, 1.0);
}

vec2 uncentred (vec2 p)
{
    return p * vec2 (uResolution.y / uResolution.x, 1.0) * 0.5 + 0.5;
}
