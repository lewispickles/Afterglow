#pragma once

#include "Render/VisualMode.h"

/** A visual that is a single fragment shader. */
class ShaderVisual final : public VisualMode
{
public:
    ShaderVisual (int palette, const juce::String& fragmentFile) : VisualMode (palette), shader (fragmentFile) {}

    void render (const RenderContext& context) override { context.drawFullscreen (shader); }

private:
    const juce::String shader;
};
