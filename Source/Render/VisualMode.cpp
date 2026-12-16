#include "VisualMode.h"

#include "Visuals/FeedbackVisual.h"
#include "Visuals/ParticleStorm.h"
#include "Visuals/PointVisual.h"
#include "Visuals/RetroBars.h"
#include "Visuals/ShaderVisual.h"
#include "Visuals/SpectrumLandscape.h"

using namespace juce::gl;

juce::OpenGLShaderProgram* RenderContext::use (const juce::String& vertexFile, const juce::String& fragmentFile) const
{
    auto* program = shaders.get (vertexFile, fragmentFile);

    if (program == nullptr)
        return nullptr;

    GLint viewport[4] {};
    glGetIntegerv (GL_VIEWPORT, viewport);

    program->use();
    program->setUniform ("uResolution", (GLfloat) viewport[2], (GLfloat) viewport[3]);
    program->setUniform ("uTime", (GLfloat) time);
    program->setUniform ("uDeltaTime", deltaTime);
    program->setUniform ("uFlow", flow);
    program->setUniform ("uBeatPhase", beatPhase);
    program->setUniform ("uBass", audio.bass);
    program->setUniform ("uMid", audio.mid);
    program->setUniform ("uTreble", audio.treble);
    program->setUniform ("uBeat", audio.beat);
    program->setUniform ("uSpectrum", (GLint) 0);
    program->setUniform ("uWaveform", (GLint) 1);
    glUniform3fv (program->getUniformIDFromName ("uPalette"), 5, palette.colours.data());
    return program;
}

void RenderContext::drawFullscreen (const juce::String& fragmentFile, const SetUniforms& setUniforms) const
{
    auto* program = use ("Fullscreen.vert", fragmentFile);

    if (program == nullptr)
        return;

    if (setUniforms != nullptr)
        setUniforms (*program);

    glDrawArrays (GL_TRIANGLES, 0, 3);
}

void RenderContext::drawRibbon (const Ribbon& ribbon) const
{
    auto* program = use ("Ribbon.vert", "Ribbon.frag");

    if (program == nullptr)
        return;

    program->setUniform ("uShape", (GLint) ribbon.shape);
    program->setUniform ("uThickness", ribbon.thickness);
    program->setUniform ("uScale", ribbon.scale * waveformGain);
    program->setUniform ("uOffset", ribbon.offset);
    program->setUniform ("uColour", ribbon.colour);
    program->setUniform ("uBrightness", ribbon.brightness);
    program->setUniform ("uStart", (GLint) waveformStart);

    constexpr int numPoints = 480; // must match Ribbon.vert

    glEnable (GL_BLEND);
    glBlendFunc (GL_ONE, GL_ONE);
    glDrawArrays (GL_TRIANGLE_STRIP, 0, numPoints * 2);
    glDisable (GL_BLEND);
}

std::vector<NamedVisual> createVisualModes()
{
    enum { vaporwave, chrome, acid, ocean, sunset, rainbow, monochrome, christmas, candyCane, frost }; // in the order of palettes

    using Ribbon = RenderContext::Ribbon;
    using Shape = Ribbon::Shape;

    std::vector<NamedVisual> visuals;

    const auto add = [&visuals] (const char* name, auto mode) { visuals.push_back ({ name, std::move (mode) }); };

    add ("Retro Bars", std::make_unique<RetroBars> (vaporwave));

    add ("Liquid Feedback", std::make_unique<FeedbackVisual> (rainbow, FeedbackVisual::Options {
        .stepShader = "LiquidStep.frag",
        .displayShader = "LiquidDisplay.frag",
        .ribbons = { Ribbon { Shape::circle, 0.010f, 0.28f, 0.34f, 1.30f, 0.50f },
                     Ribbon { Shape::line,   0.007f, 0.45f, 0.00f, 0.30f, 0.30f } } }));

    add ("Scope Ribbons", std::make_unique<FeedbackVisual> (vaporwave, FeedbackVisual::Options {
        .stepShader = "RibbonStep.frag",
        .displayShader = "RibbonDisplay.frag",
        .ribbons = { Ribbon { Shape::stereo, 0.008f, 1.00f, 0.00f, 0.75f, 0.45f },
                     Ribbon { Shape::line,   0.006f, 0.50f, 0.00f, 0.10f, 0.22f } } }));

    add ("Kaleidoscope", std::make_unique<ShaderVisual> (rainbow, "Kaleidoscope.frag"));
    add ("Particle Storm", std::make_unique<ParticleStorm> (sunset));
    add ("Neon Tunnel", std::make_unique<ShaderVisual> (vaporwave, "Tunnel.frag"));
    add ("Warp Starfield", std::make_unique<ShaderVisual> (chrome, "Starfield.frag"));

    add ("Phosphor Scope", std::make_unique<FeedbackVisual> (acid, FeedbackVisual::Options {
        .stepShader = "PhosphorStep.frag",
        .displayShader = "PhosphorDisplay.frag",
        .ribbons = { Ribbon { Shape::line, 0.009f, 0.60f, 0.05f, 0.65f, 1.0f } } }));

    add ("Demo Plasma", std::make_unique<ShaderVisual> (rainbow, "Plasma.frag"));

    add ("Pixel Fire", std::make_unique<FeedbackVisual> (sunset, FeedbackVisual::Options {
        .stepShader = "FireStep.frag",
        .displayShader = "FireDisplay.frag",
        .fixedHeight = 180,
        .stepsPerSecond = 60.0f }));

    add ("Spectrum Landscape", std::make_unique<SpectrumLandscape> (ocean));
    add ("Sunset Drive", std::make_unique<ShaderVisual> (vaporwave, "SunsetDrive.frag"));
    add ("Liquid Chrome", std::make_unique<ShaderVisual> (chrome, "LiquidChrome.frag"));

    const auto firstForChristmas = visuals.size();
    add ("Christmas Tree", std::make_unique<PointVisual> (christmas, "ChristmasTreeBackdrop.frag", "ChristmasTree.vert", 16000));
    add ("Winter Village", std::make_unique<ShaderVisual> (frost, "WinterVillage.frag"));
    add ("Candy Cane Tunnel", std::make_unique<ShaderVisual> (candyCane, "CandyCane.frag"));
    add ("Crystal Snowflake", std::make_unique<ShaderVisual> (frost, "Snowflake.frag"));

    for (auto i = firstForChristmas; i < visuals.size(); ++i)
        visuals[i].isForChristmas = true;

    return visuals;
}
