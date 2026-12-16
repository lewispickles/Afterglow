#pragma once

#include "Render/VisualMode.h"

/** Mountains made from the last few seconds of the spectrum, rolling away into the distance. */
class SpectrumLandscape final : public VisualMode
{
public:
    using VisualMode::VisualMode;

    void render (const RenderContext& context) override
    {
        using namespace juce::gl;

        // The newest row stays at the front and follows the music until the next one starts.
        for (scroll += context.deltaTime * rowsPerSecond; scroll >= 1.0f; scroll -= 1.0f)
            std::copy_backward (history.begin(), history.end() - AnalysisFrame::numBands, history.end());

        std::copy (context.audio.bands.begin(), context.audio.bands.end(), history.begin());

        glActiveTexture (GL_TEXTURE0 + (GLenum) RenderContext::firstFreeTextureUnit);

        if (texture == 0)
        {
            glGenTextures (1, &texture);
            glBindTexture (GL_TEXTURE_2D, texture);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }

        glBindTexture (GL_TEXTURE_2D, texture);
        glTexImage2D (GL_TEXTURE_2D, 0, GL_R32F, AnalysisFrame::numBands, numRows, 0, GL_RED, GL_FLOAT, history.data());

        context.drawFullscreen ("Landscape.frag", [this] (juce::OpenGLShaderProgram& program)
        {
            program.setUniform ("uHistory", (GLint) RenderContext::firstFreeTextureUnit);
            program.setUniform ("uScroll", scroll);
        });
    }

    void releaseResources() override
    {
        juce::gl::glDeleteTextures (1, &texture);
        texture = 0;
    }

private:
    static constexpr int numRows = 64; // must match Landscape.frag
    static constexpr float rowsPerSecond = 18.0f;

    std::array<float, (size_t) (AnalysisFrame::numBands * numRows)> history {}; // newest row first
    float scroll = 0.0f; // how far the rows have moved towards the next one
    juce::uint32 texture = 0;
};
