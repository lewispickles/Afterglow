#pragma once

#include <juce_opengl/juce_opengl.h>

#include <map>
#include <memory>

/** Compiles and caches shader programs.

    Non-Release builds read shaders from the Shaders/ folder and recompile them when
    they are saved. Release builds use the copies embedded in the executable.

    A line reading #include "File.glsl" is replaced with that file's contents.

    Use only on the OpenGL thread, apart from getErrors().
*/
class ShaderLibrary
{
public:
    explicit ShaderLibrary (juce::OpenGLContext& contextToUse) : context (contextToUse) {}

    /** Returns the program for a vertex/fragment file pair, compiling it on first use.
        Returns nullptr if it has never compiled successfully.
    */
    juce::OpenGLShaderProgram* get (const juce::String& vertexFile, const juce::String& fragmentFile);

    /** Recompiles programs whose files have changed. If the new version fails to
        compile, the last working one stays in use.
    */
    void reloadChangedFiles();

    /** Must be called while the context is still active. */
    void releaseAll();

    /** Current compile errors, or an empty string. Safe to call from any thread. */
    juce::String getErrors() const;

private:
    struct Entry
    {
        juce::String vertexFile, fragmentFile, error;
        std::map<juce::String, juce::Time> filesUsed; // with their modification times
        std::unique_ptr<juce::OpenGLShaderProgram> program;
    };

    void compile (Entry&);
    void publishErrors();

    juce::OpenGLContext& context;
    std::map<juce::String, Entry> entries;
    juce::uint32 lastCheckMs = 0;

    juce::CriticalSection errorLock;
    juce::String errors;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShaderLibrary)
};
