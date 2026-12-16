#include "Renderer.h"

using namespace juce::gl;

namespace
{
double nowSeconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

juce::String glString (GLenum name)
{
    const auto* text = reinterpret_cast<const char*> (glGetString (name));
    return text != nullptr ? juce::String::fromUTF8 (text) : juce::String ("unknown");
}
} // namespace

Renderer::Renderer (Analyser& analyserToUse) : analyser (analyserToUse)
{
    for (size_t i = 0; i < visuals.size(); ++i)
    {
        chosenPalettes[i] = visuals[i].mode->defaultPalette;

        for (auto& tuning : tunings[i])
            tuning = 1.0f;
    }
}

Renderer::~Renderer()
{
    detach();
}

void Renderer::attachTo (juce::Component& component)
{
    // 4.1 core is the newest version macOS supports.
    context.setOpenGLVersionRequired (juce::OpenGLContext::openGL4_1);
    context.setRenderer (this);
    context.setContinuousRepainting (true);
    context.attachTo (component);
}

void Renderer::detach()
{
    context.detach();
}

juce::String Renderer::getGpuDescription() const
{
    const juce::ScopedLock lock (infoLock);
    return gpuDescription;
}

void Renderer::newOpenGLContextCreated()
{
    context.setSwapInterval (1);

    // Core profile refuses to draw without a vertex array bound, even an empty one.
    glGenVertexArrays (1, &emptyVao);

    glGenTextures ((GLsizei) audioTextures.size(), audioTextures.data());

    for (const auto texture : audioTextures)
    {
        glBindTexture (GL_TEXTURE_2D, texture);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    glBindTexture (GL_TEXTURE_2D, 0);

    lastFrameTime = fpsWindowStart = nowSeconds();
    framesInWindow = 0;

    const juce::ScopedLock lock (infoLock);
    gpuDescription = glString (GL_RENDERER) + "  |  OpenGL " + glString (GL_VERSION);
}

void Renderer::renderOpenGL()
{
    const auto now = nowSeconds();
    updateFps (now);
    shaders.reloadChangedFiles();

    glDisable (GL_BLEND);
    glDisable (GL_DEPTH_TEST);
    glDisable (GL_SCISSOR_TEST);
    glClearColor (0.0f, 0.0f, 0.0f, 1.0f);
    glClear (GL_COLOR_BUFFER_BIT);

    // JUCE has already bound the window and set the viewport to its size in physical pixels.
    GLint viewport[4] {}, windowFramebuffer = 0;
    glGetIntegerv (GL_VIEWPORT, viewport);
    glGetIntegerv (GL_FRAMEBUFFER_BINDING, &windowFramebuffer);
    const auto width = viewport[2], height = viewport[3];

    if (width < 8 || height < 8)
        return;

    // A long gap, such as dragging the window, shouldn't make the animation jump.
    const auto deltaTime = (float) juce::jlimit (0.0001, 0.1, now - lastFrameTime);
    lastFrameTime = now;

    const auto& audio = analyser.getLatest();
    bpm.store (audio.bpm, std::memory_order_relaxed);
    beatCount.store (audio.beatCount, std::memory_order_relaxed);
    updateBeatPhase (audio, deltaTime);
    updateWaveformView (audio, deltaTime);

    // A new choice waits for the current crossfade to finish.
    if (const auto wanted = wantedVisual.load(); fade >= 1.0f && wanted != currentVisual)
    {
        previousVisual = std::exchange (currentVisual, wanted);
        std::swap (previousPicture, currentPicture);
        fade = 0.0f;
        currentFadeSeconds = fadeSeconds;
    }

    const auto makeContext = [&] (int visual, const RenderTarget& target) -> RenderContext
    {
        const auto& motion = motions[(size_t) visual];
        return { shaders, tunedAudio, target, palettes[(size_t) getPalette (visual)], motion.time, deltaTime * getTuning (visual, Tuning::speed),
                 motion.flow, beatPhase, 0.8f * getTuning (visual, Tuning::sensitivity) / waveformPeak, waveformStart };
    };

    const auto renderVisual = [&] (int visual, RenderTarget& target)
    {
        tuneAudio (audio, getTuning (visual, Tuning::sensitivity));
        uploadAudio (tunedAudio);

        const auto visualDelta = deltaTime * getTuning (visual, Tuning::speed);
        auto& motion = motions[(size_t) visual];
        motion.time += visualDelta;
        motion.flow += visualDelta * (0.25f + 1.1f * tunedAudio.bass + 0.5f * tunedAudio.mid);

        target.resize (width, height);
        target.bind();
        glClear (GL_COLOR_BUFFER_BIT);
        visuals[(size_t) visual].mode->render (makeContext (visual, target));
    };

    glBindVertexArray (emptyVao);

    // The current visual goes last, so that the steps after it use its audio.
    if (fade < 1.0f)
        renderVisual (previousVisual, previousPicture);

    renderVisual (currentVisual, currentPicture);
    auto bloom = getTuning (currentVisual, Tuning::bloom);
    const auto* picture = &currentPicture;

    if (fade < 1.0f)
    {
        fade = juce::jmin (1.0f, fade + deltaTime / currentFadeSeconds);
        bloom = juce::jmap (fade, getTuning (previousVisual, Tuning::bloom), bloom);

        mixedPicture.resize (width, height);
        mixedPicture.bind();
        previousPicture.bindTexture (RenderContext::firstFreeTextureUnit);
        currentPicture.bindTexture (RenderContext::firstFreeTextureUnit + 1);

        makeContext (currentVisual, mixedPicture).drawFullscreen ("Crossfade.frag", [this] (juce::OpenGLShaderProgram& program)
        {
            program.setUniform ("uFrom", (GLint) RenderContext::firstFreeTextureUnit);
            program.setUniform ("uTo", (GLint) (RenderContext::firstFreeTextureUnit + 1));
            program.setUniform ("uFade", fade);
        });

        picture = &mixedPicture;
    }

    christmasAmount = juce::jlimit (0.0f, 1.0f, christmasAmount + (christmas ? deltaTime : -deltaTime));

    if (christmasAmount > 0.0f)
    {
        // Added before the bloom, so that the lights glow.
        const auto needsSnow = [this] (int visual) { return isForChristmas (visual) ? 0.0f : 1.0f; };
        picture->bind();
        glEnable (GL_BLEND);
        glBlendFunc (GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        makeContext (currentVisual, *picture).drawFullscreen ("ChristmasOverlay.frag", [&] (juce::OpenGLShaderProgram& program)
        {
            program.setUniform ("uAmount", christmasAmount);
            program.setUniform ("uSnow", juce::jmap (fade, needsSnow (previousVisual), needsSnow (currentVisual)));
        });

        glDisable (GL_BLEND);
    }

    postEffects.draw (makeContext (currentVisual, *picture), *picture, (juce::uint32) windowFramebuffer, bloom, crt);

    // Leave things as JUCE expects, ready for it to draw the controls.
    glBindVertexArray (0);
    glUseProgram (0);

    for (GLenum unit = 4; unit-- > 0;)
    {
        glActiveTexture (GL_TEXTURE0 + unit);
        glBindTexture (GL_TEXTURE_2D, 0);
    }
}

void Renderer::tuneAudio (const AnalysisFrame& audio, float sensitivity)
{
    tunedAudio = audio;

    // Levels are already between 0 and 1. Turning down shrinks them all. Turning up lifts
    // the quiet ones most, so that nothing is cut off at the top.
    const auto tune = [sensitivity] (float& level)
    {
        level = sensitivity <= 1.0f ? level * sensitivity
                                    : std::pow (juce::jlimit (0.0f, 1.0f, level), 1.0f / sensitivity);
    };

    for (auto& band : tunedAudio.bands)
        tune (band);

    for (auto* level : { &tunedAudio.bass, &tunedAudio.mid, &tunedAudio.treble })
        tune (*level);

    // A beat fades from 1 to 0, so lifting it would only make it last longer.
    tunedAudio.beat *= juce::jmin (1.0f, sensitivity);
}

void Renderer::updateBeatPhase (const AnalysisFrame& audio, float deltaTime)
{
    // Glide to each new beat. It wraps occasionally, because a float loses precision as it grows.
    beatPhase += ((float) (audio.beatCount % 4096) - beatPhase) * (1.0f - std::exp (-deltaTime / 0.12f));
}

void Renderer::updateWaveformView (const AnalysisFrame& audio, float deltaTime)
{
    float peak = 0.0f;

    for (const auto sample : audio.waveform)
        peak = juce::jmax (peak, std::abs (sample));

    silent.store (peak < 0.001f, std::memory_order_relaxed); // -60 dB
    waveformPeak = juce::jmax (peak, waveformPeak * std::exp (-deltaTime / 3.0f), 0.01f);

    // Start where the smoothed wave last rose through zero, like an oscilloscope's trigger.
    // Ribbon.vert reads up to 1010 samples from here.
    constexpr int lastStart = AnalysisFrame::waveformSize - 1020, firstStart = 8;
    float smoothed = 0.0f;
    waveformStart = lastStart;

    for (int i = 0; i < lastStart; ++i)
    {
        const auto sample = audio.waveform[(size_t) i * 2] + audio.waveform[(size_t) i * 2 + 1];
        const auto last = std::exchange (smoothed, smoothed + 0.06f * (sample - smoothed));

        if (i >= firstStart && last < 0.0f && smoothed >= 0.0f)
            waveformStart = i;
    }
}

void Renderer::uploadAudio (const AnalysisFrame& audio)
{
    glPixelStorei (GL_UNPACK_ALIGNMENT, 4);

    glActiveTexture (GL_TEXTURE0);
    glBindTexture (GL_TEXTURE_2D, audioTextures[0]);
    glTexImage2D (GL_TEXTURE_2D, 0, GL_R32F, AnalysisFrame::numBands, 1, 0, GL_RED, GL_FLOAT, audio.bands.data());

    glActiveTexture (GL_TEXTURE1);
    glBindTexture (GL_TEXTURE_2D, audioTextures[1]);
    glTexImage2D (GL_TEXTURE_2D, 0, GL_RG32F, AnalysisFrame::waveformSize, 1, 0, GL_RG, GL_FLOAT, audio.waveform.data());
}

void Renderer::openGLContextClosing()
{
    for (const auto& visual : visuals)
        visual.mode->releaseResources();

    for (auto* target : { &currentPicture, &previousPicture, &mixedPicture })
        target->release();

    postEffects.releaseResources();

    shaders.releaseAll();
    glDeleteTextures ((GLsizei) audioTextures.size(), audioTextures.data());
    audioTextures = {};
    glDeleteVertexArrays (1, &emptyVao);
    emptyVao = 0;
}

void Renderer::updateFps (double now)
{
    ++framesInWindow;

    if (const auto elapsed = now - fpsWindowStart; elapsed >= 0.5)
    {
        fps.store ((float) (framesInWindow / elapsed), std::memory_order_relaxed);
        fpsWindowStart = now;
        framesInWindow = 0;
    }
}
