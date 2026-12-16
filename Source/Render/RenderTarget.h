#pragma once

#include <juce_opengl/juce_opengl.h>

#include <array>

/** An off-screen image that shaders can draw into and then read.
    Call release() while the context still exists.
*/
class RenderTarget
{
public:
    /** Does nothing if the size hasn't changed. Otherwise the contents are cleared.
        Each target can have up to two textures, written by fragment outputs 0 and 1.
    */
    void resize (int newWidth, int newHeight, GLenum internalFormat = juce::gl::GL_RGBA16F, int numTextures = 1)
    {
        using namespace juce::gl;

        if (newWidth == width && newHeight == height)
            return;

        release();
        width = newWidth;
        height = newHeight;
        textureCount = numTextures;

        glGenFramebuffers (1, &framebuffer);
        glGenTextures (textureCount, textures.data());
        glActiveTexture (GL_TEXTURE7); // out of the way of textures that are in use
        glBindFramebuffer (GL_FRAMEBUFFER, framebuffer);

        for (int i = 0; i < textureCount; ++i)
        {
            glBindTexture (GL_TEXTURE_2D, textures[(size_t) i]);
            glTexImage2D (GL_TEXTURE_2D, 0, (GLint) internalFormat, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + (GLenum) i, GL_TEXTURE_2D, textures[(size_t) i], 0);
        }

        constexpr GLenum buffers[] { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
        glDrawBuffers (textureCount, buffers);
        jassert (glCheckFramebufferStatus (GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

        glBindTexture (GL_TEXTURE_2D, 0);
        bind();
        glClearColor (0.0f, 0.0f, 0.0f, 0.0f);
        glClear (GL_COLOR_BUFFER_BIT);
    }

    void release()
    {
        using namespace juce::gl;

        if (framebuffer != 0)
        {
            glDeleteFramebuffers (1, &framebuffer);
            glDeleteTextures (textureCount, textures.data());
        }

        framebuffer = 0;
        width = height = 0;
    }

    /** Directs drawing into this target. */
    void bind() const
    {
        juce::gl::glBindFramebuffer (juce::gl::GL_FRAMEBUFFER, framebuffer);
        juce::gl::glViewport (0, 0, width, height);
    }

    /** Makes a texture readable from a texture unit. */
    void bindTexture (int unit, int index = 0) const
    {
        juce::gl::glActiveTexture (juce::gl::GL_TEXTURE0 + (GLenum) unit);
        juce::gl::glBindTexture (juce::gl::GL_TEXTURE_2D, textures[(size_t) index]);
    }

    int getWidth() const noexcept  { return width; }
    int getHeight() const noexcept { return height; }

private:
    juce::uint32 framebuffer = 0;
    std::array<juce::uint32, 2> textures {};
    int width = 0, height = 0, textureCount = 1;
};

/** Two targets, for effects that build each frame from the last one. */
class FeedbackTarget
{
public:
    void resize (int width, int height, GLenum format = juce::gl::GL_RGBA16F, int numTextures = 1)
    {
        for (auto& target : targets)
            target.resize (width, height, format, numTextures);
    }

    void release()
    {
        for (auto& target : targets)
            target.release();
    }

    /** After this, getCurrent() is the one to draw and getPrevious() holds the last frame. */
    void swap() noexcept { index ^= 1; }

    const RenderTarget& getCurrent() const noexcept  { return targets[index]; }
    const RenderTarget& getPrevious() const noexcept { return targets[index ^ 1]; }

private:
    std::array<RenderTarget, 2> targets;
    size_t index = 0;
};
