#include "PostEffects.h"

using namespace juce::gl;

void PostEffects::draw (const RenderContext& context, const RenderTarget& picture, juce::uint32 outputFramebuffer, float bloom, bool crt)
{
    constexpr auto unit = RenderContext::firstFreeTextureUnit;
    const auto setSource = [] (juce::OpenGLShaderProgram& program) { program.setUniform ("uPicture", (GLint) unit); };

    // Shrink the picture step by step, then add the steps back together. This gives a
    // wide, smooth glow for very little work.
    const auto* source = &picture;
    size_t numLevels = 0;

    for (auto& level : levels)
    {
        const auto width = source->getWidth() / 2, height = source->getHeight() / 2;

        if (width < 4 || height < 4)
            break;

        level.resize (width, height);
        level.bind();
        source->bindTexture (unit);
        context.drawFullscreen ("BloomShrink.frag", setSource);
        source = &level;
        ++numLevels;
    }

    glEnable (GL_BLEND);
    glBlendFunc (GL_ONE, GL_ONE);

    for (auto i = numLevels; i > 1; --i)
    {
        levels[i - 2].bind();
        levels[i - 1].bindTexture (unit);
        context.drawFullscreen ("BloomGrow.frag", setSource);
    }

    glDisable (GL_BLEND);

    glBindFramebuffer (GL_FRAMEBUFFER, outputFramebuffer);
    glViewport (0, 0, picture.getWidth(), picture.getHeight());
    picture.bindTexture (unit);
    levels[0].bindTexture (unit + 1);

    context.drawFullscreen ("Final.frag", [&] (juce::OpenGLShaderProgram& program)
    {
        setSource (program);
        program.setUniform ("uBloom", (GLint) (unit + 1));
        program.setUniform ("uBloomScale", bloom / (float) juce::jmax ((size_t) 1, numLevels));
        program.setUniform ("uCrt", crt ? 1.0f : 0.0f);
    });
}

void PostEffects::releaseResources()
{
    for (auto& level : levels)
        level.release();
}
