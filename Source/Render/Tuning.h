#pragma once

#include <array>

/** The adjustments each visual has. All of them are 1 until changed. */
enum class Tuning { sensitivity, bloom, speed };

struct TuningRange
{
    Tuning tuning;
    const char* key;    // in the settings file
    const char* name;   // on screen
    float minimum, maximum;
};

inline constexpr std::array<TuningRange, 3> tuningRanges // in the order of Tuning
{{
    { Tuning::sensitivity, "sensitivity", "Sensitivity", 0.2f,  3.0f },
    { Tuning::bloom,       "bloom",       "Bloom",       0.0f,  3.0f },
    { Tuning::speed,       "speed",       "Speed",       0.25f, 2.0f },
}};
