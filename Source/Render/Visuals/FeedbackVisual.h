#pragma once

#include "Render/VisualMode.h"

/** Builds each frame by changing the last one, which leaves trails.

    The step shader reads the last frame from uPrevious. uSteps is how many 60ths of a
    second to move on by, so the look doesn't depend on the frame rate. Ribbons are then
    drawn on top, and the display shader turns the result, uPicture, into the final image.
*/
class FeedbackVisual final : public VisualMode
{
public:
    struct Options
    {
        juce::String stepShader, displayShader;
        std::vector<RenderContext::Ribbon> ribbons {};
        int fixedHeight = 0;            // in pixels, or 0 to use the full resolution
        float stepsPerSecond = 0.0f;    // or 0 to step once per frame
    };

    FeedbackVisual (int palette, Options optionsToUse) : VisualMode (palette), options (std::move (optionsToUse)) {}

    void render (const RenderContext& context) override
    {
        const auto height = options.fixedHeight > 0 ? options.fixedHeight : context.target.getHeight();
        const auto width = juce::jmax (1, height * context.target.getWidth() / context.target.getHeight());
        feedback.resize (width, height);

        if (options.stepsPerSecond > 0.0f)
        {
            pendingSteps = juce::jmin (pendingSteps + context.deltaTime * options.stepsPerSecond, 4.0f);

            for (; pendingSteps >= 1.0f; pendingSteps -= 1.0f)
                step (context, 1.0f);
        }
        else
        {
            step (context, context.deltaTime * 60.0f);
        }

        context.target.bind();
        feedback.getCurrent().bindTexture (RenderContext::firstFreeTextureUnit);
        context.drawFullscreen (options.displayShader, [] (juce::OpenGLShaderProgram& program)
        {
            program.setUniform ("uPicture", (GLint) RenderContext::firstFreeTextureUnit);
        });
    }

    void releaseResources() override { feedback.release(); }

private:
    void step (const RenderContext& context, float steps)
    {
        feedback.swap();
        feedback.getCurrent().bind();
        feedback.getPrevious().bindTexture (RenderContext::firstFreeTextureUnit);

        context.drawFullscreen (options.stepShader, [steps] (juce::OpenGLShaderProgram& program)
        {
            program.setUniform ("uPrevious", (GLint) RenderContext::firstFreeTextureUnit);
            program.setUniform ("uSteps", steps);
        });

        for (auto ribbon : options.ribbons)
        {
            ribbon.brightness *= steps;
            context.drawRibbon (ribbon);
        }
    }

    const Options options;
    FeedbackTarget feedback;
    float pendingSteps = 0.0f;
};
