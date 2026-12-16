#include "RetroBars.h"

void RetroBars::render (const RenderContext& context)
{
    std::array<float, AnalysisFrame::numBands> capHeights;

    for (size_t i = 0; i < caps.size(); ++i)
    {
        auto& cap = caps[i];
        const auto level = context.audio.bands[i];

        if (level >= cap.height)
        {
            cap = { level, 0.0f, 0.35f };
        }
        else if ((cap.holdTime -= context.deltaTime) < 0.0f)
        {
            // Hang for a moment, then fall with gravity.
            cap.speed += 1.1f * context.deltaTime;
            cap.height = juce::jmax (level, cap.height - cap.speed * context.deltaTime);
        }

        capHeights[i] = cap.height;
    }

    context.drawFullscreen ("RetroBars.frag", [&] (juce::OpenGLShaderProgram& program)
    {
        program.setUniform ("uCaps", capHeights.data(), (int) capHeights.size());
        program.setUniform ("uSegmented", segmented ? 1.0f : 0.0f);
    });
}
