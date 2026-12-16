#pragma once

#include <array>

/** Five colours, from dark or quiet to bright or loud, as linear red, green and blue. */
struct Palette
{
    const char* name;
    std::array<float, 15> colours;
};

inline constexpr std::array<Palette, 10> palettes
{{
    { "Vaporwave",   { 0.01f, 0.62f, 0.90f,   0.10f, 0.16f, 1.00f,   0.38f, 0.05f, 1.00f,   1.00f, 0.04f, 0.48f,   1.00f, 0.32f, 0.16f } },
    { "Y2K Chrome",  { 0.02f, 0.06f, 0.22f,   0.06f, 0.22f, 0.55f,   0.28f, 0.46f, 0.72f,   0.66f, 0.76f, 0.86f,   1.00f, 1.00f, 1.00f } },
    { "Acid Green",  { 0.00f, 0.12f, 0.04f,   0.01f, 0.42f, 0.06f,   0.10f, 0.90f, 0.04f,   0.52f, 1.00f, 0.03f,   0.95f, 1.00f, 0.35f } },
    { "Deep Ocean",  { 0.00f, 0.03f, 0.18f,   0.00f, 0.14f, 0.48f,   0.00f, 0.40f, 0.66f,   0.03f, 0.80f, 0.70f,   0.60f, 1.00f, 0.86f } },
    { "Sunset",      { 0.10f, 0.00f, 0.08f,   0.50f, 0.01f, 0.06f,   1.00f, 0.12f, 0.01f,   1.00f, 0.45f, 0.03f,   1.00f, 0.88f, 0.40f } },
    { "Rainbow",     { 1.00f, 0.02f, 0.08f,   1.00f, 0.55f, 0.00f,   0.05f, 0.85f, 0.10f,   0.00f, 0.35f, 1.00f,   0.60f, 0.02f, 1.00f } },
    { "Monochrome",  { 0.04f, 0.04f, 0.045f,  0.16f, 0.16f, 0.17f,   0.38f, 0.38f, 0.40f,   0.70f, 0.70f, 0.72f,   1.00f, 1.00f, 1.00f } },
    { "Christmas",   { 0.00f, 0.07f, 0.02f,   0.01f, 0.34f, 0.06f,   0.95f, 0.03f, 0.03f,   1.00f, 0.46f, 0.04f,   1.00f, 0.86f, 0.52f } },
    { "Candy Cane",  { 0.16f, 0.00f, 0.01f,   0.85f, 0.01f, 0.03f,   1.00f, 0.10f, 0.13f,   1.00f, 0.46f, 0.46f,   1.00f, 0.94f, 0.92f } },
    { "Frost",       { 0.01f, 0.03f, 0.14f,   0.03f, 0.16f, 0.52f,   0.12f, 0.46f, 0.92f,   0.46f, 0.80f, 1.00f,   0.94f, 0.98f, 1.00f } },
}};

/** The palettes from here on are for Christmas. */
inline constexpr int firstChristmasPalette = 7;
