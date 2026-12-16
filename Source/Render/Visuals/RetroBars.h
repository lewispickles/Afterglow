#pragma once

#include "Render/VisualMode.h"

/** Spectrum bars with falling peak caps, standing on a reflective floor. */
class RetroBars final : public VisualMode
{
public:
    using VisualMode::VisualMode;
    void render (const RenderContext&) override;

    /** Splits the bars into LED segments. */
    bool segmented = true;

private:
    struct Cap
    {
        float height = 0.0f, speed = 0.0f, holdTime = 0.0f;
    };

    std::array<Cap, AnalysisFrame::numBands> caps;
};
