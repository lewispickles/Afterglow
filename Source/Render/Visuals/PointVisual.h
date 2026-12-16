#pragma once

#include "Render/VisualMode.h"

/** Glowing points over a backdrop. The vertex shader places each point from its
    gl_VertexID, so there is nothing to store.
*/
class PointVisual final : public VisualMode
{
public:
    PointVisual (int palette, const juce::String& backdropFile, const juce::String& vertexFile, int pointsToDraw)
        : VisualMode (palette), backdrop (backdropFile), vertexShader (vertexFile), numPoints (pointsToDraw)
    {
    }

    void render (const RenderContext& context) override
    {
        using namespace juce::gl;

        context.drawFullscreen (backdrop);

        if (context.use (vertexShader, "Particle.frag") == nullptr)
            return;

        glEnable (GL_PROGRAM_POINT_SIZE);
        glEnable (GL_BLEND);
        glBlendFunc (GL_ONE, GL_ONE);
        glDrawArrays (GL_POINTS, 0, numPoints);
        glDisable (GL_BLEND);
        glDisable (GL_PROGRAM_POINT_SIZE);
    }

private:
    const juce::String backdrop, vertexShader;
    const int numPoints;
};
