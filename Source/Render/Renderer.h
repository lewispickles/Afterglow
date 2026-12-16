#pragma once

#include "Analysis/Analyser.h"
#include "PostEffects.h"
#include "VisualMode.h"

#include <atomic>

/** Owns the OpenGL context and draws every frame on the OpenGL thread. */
class Renderer final : private juce::OpenGLRenderer
{
public:
    explicit Renderer (Analyser&);
    ~Renderer() override;

    void attachTo (juce::Component&);

    /** Must be called before the attached component is destroyed. */
    void detach();

    // Everything from here to the private section is safe to call from any thread.
    int getNumVisuals() const noexcept { return (int) visuals.size(); }
    const juce::String& getVisualName (int index) const { return visuals[(size_t) index].name; }

    /** Crossfades to another visual. */
    void setVisual (int index) noexcept { wantedVisual = juce::jlimit (0, getNumVisuals() - 1, index); }
    int getVisual() const noexcept { return wantedVisual; }

    /** Each visual has its own palette, given as an index into palettes. */
    void setPalette (int visual, int palette) noexcept
    {
        chosenPalettes[(size_t) visual] = juce::jlimit (0, (int) palettes.size() - 1, palette);
    }

    int getPalette (int visual) const noexcept { return chosenPalettes[(size_t) visual]; }

    void setCrt (bool shouldBeOn) noexcept { crt = shouldBeOn; }
    bool isCrt() const noexcept { return crt; }

    float getFps() const noexcept { return fps.load (std::memory_order_relaxed); }
    float getBpm() const noexcept { return bpm.load (std::memory_order_relaxed); }
    juce::String getGpuDescription() const;
    juce::String getShaderErrors() const { return shaders.getErrors(); }

private:
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;

    void updateFps (double now);
    void uploadAudio (const AnalysisFrame&);
    void updateMotion (const AnalysisFrame&, float deltaTime);
    void updateWaveformView (const AnalysisFrame&, float deltaTime);

    Analyser& analyser;
    juce::OpenGLContext context;
    ShaderLibrary shaders { context };
    const std::vector<NamedVisual> visuals = createVisualModes();
    std::vector<std::atomic<int>> chosenPalettes = std::vector<std::atomic<int>> (visuals.size());
    std::atomic<int> wantedVisual { 0 };
    std::atomic<bool> crt { false };

    // The visual being shown, and the one it is replacing during a crossfade.
    static constexpr float fadeSeconds = 0.8f;
    int currentVisual = 0, previousVisual = 0;
    float fade = 1.0f; // 1 once the crossfade is complete
    RenderTarget currentPicture, previousPicture, mixedPicture;
    PostEffects postEffects;

    // See RenderContext for what these mean.
    float flow = 0.0f, beatPhase = 0.0f, waveformPeak = 0.0f;
    int waveformStart = 0;

    juce::uint32 emptyVao = 0;
    std::array<juce::uint32, 2> audioTextures {}; // the spectrum, then the waveform

    double startTime = 0.0, lastFrameTime = 0.0, fpsWindowStart = 0.0;
    int framesInWindow = 0;
    std::atomic<float> fps { 0.0f }, bpm { 0.0f };

    juce::CriticalSection infoLock;
    juce::String gpuDescription;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Renderer)
};
