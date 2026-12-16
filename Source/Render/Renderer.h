#pragma once

#include "Analysis/Analyser.h"
#include "PostEffects.h"
#include "Tuning.h"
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

    static constexpr float normalFadeSeconds = 0.8f;

    bool isForChristmas (int index) const { return visuals[(size_t) index].isForChristmas; }

    /** Crossfades to another visual. */
    void setVisual (int index, float secondsToFade = normalFadeSeconds) noexcept
    {
        fadeSeconds = secondsToFade;
        wantedVisual = juce::jlimit (0, getNumVisuals() - 1, index);
    }

    int getVisual() const noexcept { return wantedVisual; }

    /** Each visual has its own palette, given as an index into palettes. */
    void setPalette (int visual, int palette) noexcept
    {
        chosenPalettes[(size_t) visual] = juce::jlimit (0, (int) palettes.size() - 1, palette);
    }

    int getPalette (int visual) const noexcept { return chosenPalettes[(size_t) visual]; }

    /** Each visual also has its own tuning. The value is kept within the range allowed. */
    void setTuning (int visual, Tuning tuning, float value) noexcept
    {
        const auto& range = tuningRanges[(size_t) tuning];
        tunings[(size_t) visual][(size_t) tuning] = juce::jlimit (range.minimum, range.maximum, value);
    }

    float getTuning (int visual, Tuning tuning) const noexcept { return tunings[(size_t) visual][(size_t) tuning]; }

    void setCrt (bool shouldBeOn) noexcept { crt = shouldBeOn; }
    bool isCrt() const noexcept { return crt; }

    /** Draws fairy lights and snow over every visual. */
    void setChristmas (bool shouldBeOn) noexcept { christmas = shouldBeOn; }
    bool isChristmas() const noexcept { return christmas; }

    float getFps() const noexcept { return fps.load (std::memory_order_relaxed); }
    float getBpm() const noexcept { return bpm.load (std::memory_order_relaxed); }
    int getBeatCount() const noexcept { return beatCount.load (std::memory_order_relaxed); }
    bool isSilent() const noexcept { return silent.load (std::memory_order_relaxed); }
    juce::String getGpuDescription() const;
    juce::String getShaderErrors() const { return shaders.getErrors(); }

private:
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;

    void updateFps (double now);
    void uploadAudio (const AnalysisFrame&);
    void tuneAudio (const AnalysisFrame&, float sensitivity);
    void updateBeatPhase (const AnalysisFrame&, float deltaTime);
    void updateWaveformView (const AnalysisFrame&, float deltaTime);

    Analyser& analyser;
    juce::OpenGLContext context;
    ShaderLibrary shaders { context };
    const std::vector<NamedVisual> visuals = createVisualModes();
    std::vector<std::atomic<int>> chosenPalettes = std::vector<std::atomic<int>> (visuals.size());
    std::vector<std::array<std::atomic<float>, tuningRanges.size()>> tunings
        = std::vector<std::array<std::atomic<float>, tuningRanges.size()>> (visuals.size());
    std::atomic<int> wantedVisual { 0 };
    std::atomic<float> fadeSeconds { normalFadeSeconds };
    std::atomic<bool> crt { false }, christmas { false };
    float christmasAmount = 0.0f; // fades the decorations in and out

    // The visual being shown, and the one it is replacing during a crossfade.
    int currentVisual = 0, previousVisual = 0;
    float fade = 1.0f; // 1 once the crossfade is complete
    float currentFadeSeconds = normalFadeSeconds;
    RenderTarget currentPicture, previousPicture, mixedPicture;
    PostEffects postEffects;

    // See RenderContext for what these mean.
    struct Motion
    {
        double time = 0.0;
        float flow = 0.0f;
    };

    std::vector<Motion> motions = std::vector<Motion> (visuals.size()); // visuals run at their own speeds
    AnalysisFrame tunedAudio; // adjusted for the visual being drawn
    float beatPhase = 0.0f, waveformPeak = 0.0f;
    int waveformStart = 0;

    juce::uint32 emptyVao = 0;
    std::array<juce::uint32, 2> audioTextures {}; // the spectrum, then the waveform

    double lastFrameTime = 0.0, fpsWindowStart = 0.0;
    int framesInWindow = 0;
    std::atomic<float> fps { 0.0f }, bpm { 0.0f };
    std::atomic<int> beatCount { 0 };
    std::atomic<bool> silent { true };

    juce::CriticalSection infoLock;
    juce::String gpuDescription;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Renderer)
};
