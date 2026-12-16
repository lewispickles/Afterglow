#include "ShaderLibrary.h"

#include "ShaderData.h"

namespace
{
juce::File getShaderFile ([[maybe_unused]] const juce::String& name)
{
   #ifdef AFTERGLOW_SHADER_DIR
    return juce::File (juce::CharPointer_UTF8 (AFTERGLOW_SHADER_DIR)).getChildFile (name);
   #else
    return {};
   #endif
}

juce::Time getModificationTime (const juce::String& name)
{
    const auto file = getShaderFile (name);
    return file.existsAsFile() ? file.getLastModificationTime() : juce::Time();
}

juce::String loadSource (const juce::String& name)
{
    if (const auto file = getShaderFile (name); file.existsAsFile())
        return file.loadFileAsString();

    for (int i = 0; i < ShaderData::namedResourceListSize; ++i)
    {
        if (name == ShaderData::originalFilenames[i])
        {
            int size = 0;

            if (const auto* data = ShaderData::getNamedResource (ShaderData::namedResourceList[i], size))
                return juce::String::fromUTF8 (data, size);
        }
    }

    return {};
}

/** Loads a file and anything it includes, noting the time of each file. The times are
    read before the contents, so a save that lands in between is picked up by the next check.
*/
juce::String loadWithIncludes (const juce::String& name, std::map<juce::String, juce::Time>& filesUsed)
{
    filesUsed[name] = getModificationTime (name);
    auto lines = juce::StringArray::fromLines (loadSource (name));

    for (auto& line : lines)
    {
        if (! line.startsWith ("#include"))
            continue;

        const auto included = line.fromFirstOccurrenceOf ("\"", false, false).upToLastOccurrenceOf ("\"", false, false);

        filesUsed[included] = getModificationTime (included);

        line = loadSource (included);
    }

    return lines.joinIntoString ("\n");
}
} // namespace

juce::OpenGLShaderProgram* ShaderLibrary::get (const juce::String& vertexFile, const juce::String& fragmentFile)
{
    const auto [it, isNew] = entries.try_emplace (vertexFile + "|" + fragmentFile);
    auto& entry = it->second;

    if (isNew)
    {
        entry.vertexFile = vertexFile;
        entry.fragmentFile = fragmentFile;
        compile (entry);
        publishErrors();
    }

    return entry.program.get();
}

void ShaderLibrary::reloadChangedFiles()
{
   #ifdef AFTERGLOW_SHADER_DIR
    const auto now = juce::Time::getMillisecondCounter();

    if (now - lastCheckMs < 250)
        return;

    lastCheckMs = now;
    bool anyChanged = false;

    for (auto& [key, entry] : entries)
    {
        const auto hasChanged = std::any_of (entry.filesUsed.begin(), entry.filesUsed.end(), [] (const auto& file)
        {
            return getModificationTime (file.first) != file.second;
        });

        if (hasChanged)
        {
            compile (entry);
            anyChanged = true;
        }
    }

    if (anyChanged)
        publishErrors();
   #endif
}

void ShaderLibrary::compile (Entry& entry)
{
    entry.filesUsed.clear();
    const auto vertexSource = loadWithIncludes (entry.vertexFile, entry.filesUsed);
    const auto fragmentSource = loadWithIncludes (entry.fragmentFile, entry.filesUsed);

    if (vertexSource.isEmpty() || fragmentSource.isEmpty())
    {
        entry.error = (vertexSource.isEmpty() ? entry.vertexFile : entry.fragmentFile) + ": missing or empty";
        return;
    }

    auto program = std::make_unique<juce::OpenGLShaderProgram> (context);

    if (! program->addVertexShader (vertexSource))
        entry.error = entry.vertexFile + ": " + program->getLastError();
    else if (! program->addFragmentShader (fragmentSource))
        entry.error = entry.fragmentFile + ": " + program->getLastError();
    else if (! program->link())
        entry.error = entry.vertexFile + " + " + entry.fragmentFile + ": " + program->getLastError();
    else
    {
        entry.error.clear();
        entry.program = std::move (program);
    }
}

void ShaderLibrary::publishErrors()
{
    juce::StringArray lines;

    for (const auto& [key, entry] : entries)
        if (entry.error.isNotEmpty())
            lines.add (entry.error.trim());

    const juce::ScopedLock lock (errorLock);
    errors = lines.joinIntoString ("\n");
}

void ShaderLibrary::releaseAll()
{
    entries.clear();
}

juce::String ShaderLibrary::getErrors() const
{
    const juce::ScopedLock lock (errorLock);
    return errors;
}
