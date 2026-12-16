#version 410 core

in vec3 vColour;
out vec4 fragColour;

void main()
{
    vec2 p = gl_PointCoord * 2.0 - 1.0;
    float shape = max (1.0 - dot (p, p), 0.0);
    fragColour = vec4 (vColour * shape * shape, 1.0);
}
