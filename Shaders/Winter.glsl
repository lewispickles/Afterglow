// Shared by the Christmas shaders. Include it after Common.glsl.

// The distance to a line from a to b.
float toLine (vec2 p, vec2 a, vec2 b)
{
    vec2 along = b - a;
    return length (p - a - along * clamp (dot (p - a, along) / dot (along, along), 0.0, 1.0));
}

// Falling snow, 0 to about 1. Later layers are further away, so smaller and slower.
float snowfall (vec2 p, int layers)
{
    float total = 0.0;

    for (int i = 0; i < layers; ++i)
    {
        float n = float (i);
        vec2 q = p * (2.6 + 1.9 * n) + vec2 (0.4 * sin (uTime * 0.35 + n) + n * 7.7, uTime * 1.15);
        vec3 rnd = random3 (floor (q) + n * 37.0);
        vec2 centre = 0.5 + (rnd.xy - 0.5) * 0.55 + vec2 (0.13 * sin (uTime * 1.4 + rnd.z * TAU), 0.0);
        float size = 0.035 + 0.055 * rnd.z;
        total += (1.0 - smoothstep (size * 0.3, size, length (fract (q) - centre))) * (1.0 - 0.13 * n);
    }

    return total;
}

// The length of a filled circle's edge to p, stretched to make an ellipse.
float toBlob (vec2 p, vec2 centre, vec2 size)
{
    return (length ((p - centre) / size) - 1.0) * min (size.x, size.y);
}

// Santa's sleigh and three reindeer, flying right. It spans roughly -1 to 2.2 across.
// Returns how solid it is, then the glow of the leader's nose.
vec2 sleigh (vec2 p, float pixel)
{
    if (p.x < -1.6 || p.x > 2.8 || abs (p.y) > 1.2)
        return vec2 (0.0);

    // The runners, the body, the sack of presents and Santa.
    float d = toLine (p, vec2 (-0.95, -0.34), vec2 (-0.05, -0.34)) - 0.022;
    d = min (d, toLine (p, vec2 (-0.05, -0.34), vec2 (0.08, -0.22)) - 0.022);
    d = min (d, toLine (p, vec2 (-0.75, -0.34), vec2 (-0.70, -0.16)) - 0.018);
    d = min (d, toLine (p, vec2 (-0.25, -0.34), vec2 (-0.28, -0.16)) - 0.018);
    d = min (d, toLine (p, vec2 (-0.80, -0.10), vec2 (-0.18, -0.12)) - 0.085);
    d = min (d, toLine (p, vec2 (-0.88, -0.08), vec2 (-0.98, 0.16)) - 0.040);
    d = min (d, toLine (p, vec2 (-0.14, -0.10), vec2 (-0.04, 0.06)) - 0.035);
    d = min (d, toBlob (p, vec2 (-0.72, 0.11), vec2 (0.17, 0.18)));
    d = min (d, toBlob (p, vec2 (-0.38, 0.10), vec2 (0.12, 0.17)));
    d = min (d, toBlob (p, vec2 (-0.36, 0.31), vec2 (0.075, 0.080)));
    d = min (d, toLine (p, vec2 (-0.37, 0.37), vec2 (-0.46, 0.47)) - 0.030);
    d = min (d, toLine (p, vec2 (-0.34, 0.14), vec2 (-0.14, 0.12)) - 0.030);

    float nose = 0.0;

    for (int i = 0; i < 3; ++i)
    {
        float gallop = uTime * 7.0 + float (i) * 1.9;
        vec2 q = p - vec2 (0.50 + 0.66 * float (i), 0.04 * sin (gallop));

        d = min (d, toLine (p, vec2 (-0.12, 0.10), vec2 (0.42 + 0.66 * float (i), 0.03)) - 0.005); // the reins
        d = min (d, toBlob (q, vec2 (0.0, 0.0), vec2 (0.20, 0.085)));
        d = min (d, toLine (q, vec2 (0.15, 0.03), vec2 (0.25, 0.20)) - 0.038);
        d = min (d, toLine (q, vec2 (0.25, 0.22), vec2 (0.36, 0.18)) - 0.034);
        d = min (d, toLine (q, vec2 (0.24, 0.24), vec2 (0.17, 0.40)) - 0.011);
        d = min (d, toLine (q, vec2 (0.21, 0.32), vec2 (0.27, 0.41)) - 0.010);
        d = min (d, toLine (q, vec2 (-0.18, 0.04), vec2 (-0.25, 0.09)) - 0.020);

        // Front and back legs.
        float swing = 0.13 * sin (gallop);
        d = min (d, toLine (q, vec2 (0.14, -0.04), vec2 (0.21 + swing, -0.27)) - 0.016);
        d = min (d, toLine (q, vec2 (0.10, -0.04), vec2 (0.17 - swing, -0.27)) - 0.016);
        d = min (d, toLine (q, vec2 (-0.13, -0.04), vec2 (-0.20 + swing, -0.27)) - 0.016);
        d = min (d, toLine (q, vec2 (-0.16, -0.04), vec2 (-0.16 - swing, -0.27)) - 0.016);

        if (i == 2)
            nose = exp (-length (q - vec2 (0.40, 0.18)) * 16.0);
    }

    return vec2 (smoothstep (pixel, -pixel, d), nose);
}
