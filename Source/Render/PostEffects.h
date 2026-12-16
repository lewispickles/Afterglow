#pragma once

#include "RenderTarget.h"
#include "VisualMode.h"

/** Turns the finished high-range picture into what appears on screen: bloom, slight
    colour fringing, tone mapping, film grain and, if wanted, an old CRT look.
*/
class PostEffects
{
public:
    /** Draws into the framebuffer given, which is usually the window's. */
    void draw (const RenderContext&, const RenderTarget& picture, juce::uint32 outputFramebuffer, float bloom, bool crt);
    void releaseResources();

private:
    std::array<RenderTarget, 6> levels; // each half the size of the one before
};
