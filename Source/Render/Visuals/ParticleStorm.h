#pragma once

#include "Render/VisualMode.h"

/** Particles that burst out on beats and swirl with the mid range. They live entirely on
    the GPU: one texture holds positions and remaining life, another velocities and seeds.
*/
class ParticleStorm final : public VisualMode
{
public:
    using VisualMode::VisualMode;

    void render (const RenderContext& context) override
    {
        using namespace juce::gl;

        state.resize (gridSize, gridSize, GL_RGBA32F, 2);
        state.swap();
        state.getCurrent().bind();

        constexpr auto positionUnit = RenderContext::firstFreeTextureUnit, velocityUnit = positionUnit + 1;
        state.getPrevious().bindTexture (positionUnit, 0);
        state.getPrevious().bindTexture (velocityUnit, 1);

        const auto isNewBeat = context.audio.beatCount != lastBeat;
        lastBeat = context.audio.beatCount;

        context.drawFullscreen ("ParticleStep.frag", [&] (juce::OpenGLShaderProgram& program)
        {
            program.setUniform ("uPositions", (GLint) positionUnit);
            program.setUniform ("uVelocities", (GLint) velocityUnit);
            program.setUniform ("uBurst", isNewBeat ? 1.0f : 0.0f);
        });

        context.target.bind();
        context.drawFullscreen ("ParticleBackdrop.frag");
        state.getCurrent().bindTexture (positionUnit, 0);
        state.getCurrent().bindTexture (velocityUnit, 1);

        if (auto* program = context.use ("Particle.vert", "Particle.frag"))
        {
            program->setUniform ("uPositions", (GLint) positionUnit);
            program->setUniform ("uVelocities", (GLint) velocityUnit);

            glEnable (GL_PROGRAM_POINT_SIZE);
            glEnable (GL_BLEND);
            glBlendFunc (GL_ONE, GL_ONE);
            glDrawArrays (GL_POINTS, 0, gridSize * gridSize);
            glDisable (GL_BLEND);
            glDisable (GL_PROGRAM_POINT_SIZE);
        }
    }

    void releaseResources() override { state.release(); }

private:
    static constexpr int gridSize = 256; // 65,536 particles

    FeedbackTarget state;
    int lastBeat = 0;
};
