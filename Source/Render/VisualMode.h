#pragma once

#include "Analysis/AnalysisFrame.h"
#include "Palette.h"
#include "RenderTarget.h"
#include "ShaderLibrary.h"

#include <memory>
#include <vector>

/** What a visual mode needs to draw one frame. */
struct RenderContext
{
    using SetUniforms = std::function<void (juce::OpenGLShaderProgram&)>;

    ShaderLibrary& shaders;
    const AnalysisFrame& audio;
    const RenderTarget& target; // where the mode must leave its picture
    const Palette& palette;
    double time;                // in seconds
    float deltaTime;            // seconds since the last frame
    float flow;                 // like time, but runs faster when the music is louder
    float beatPhase;            // rises smoothly by 1 on each beat
    float waveformGain;         // brings the waveform to a steady size
    int waveformStart;          // a sample to start drawing at, so that waves hold still

    static constexpr int firstFreeTextureUnit = 2;

    /** Selects a shader and sets every uniform declared in Common.glsl.
        Returns nullptr if the shader doesn't compile.
    */
    juce::OpenGLShaderProgram* use (const juce::String& vertexFile, const juce::String& fragmentFile) const;

    /** Runs a fragment shader over the whole of the target that is currently bound. */
    void drawFullscreen (const juce::String& fragmentFile, const SetUniforms& = {}) const;

    struct Ribbon
    {
        enum class Shape { line, circle, stereo }; // stereo loops left against right

        Shape shape = Shape::line;
        float thickness = 0.01f;    // sizes are relative to half the height of the picture
        float scale = 0.5f;
        float offset = 0.0f;        // moves a line up, or sets the radius of a circle
        float colour = 0.5f;        // a position in the palette
        float brightness = 1.0f;
    };

    /** Draws the waveform as a glowing line, adding to what is already there. */
    void drawRibbon (const Ribbon&) const;
};

/** One visual. To add another, put its shaders in Shaders/ and add it to
    createVisualModes(). Everything is called on the OpenGL thread, apart from the
    constructor.
*/
class VisualMode
{
public:
    explicit VisualMode (int paletteToStartWith) : defaultPalette (paletteToStartWith) {}
    virtual ~VisualMode() = default;

    /** context.target is already bound and cleared. */
    virtual void render (const RenderContext& context) = 0;

    /** Delete any OpenGL objects here, while the context still exists. */
    virtual void releaseResources() {}

    const int defaultPalette; // an index into palettes
};

struct NamedVisual
{
    juce::String name;
    std::unique_ptr<VisualMode> mode;
    bool isForChristmas = false; // only offered in Christmas mode
};

/** Every visual, in display order. */
std::vector<NamedVisual> createVisualModes();
