cmake_minimum_required(VERSION 3.22)

project(AFTERGLOW VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Build the Visual C++ runtime in, so that the app runs on PCs that don't have it installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.18-security   # e929d107f59a7d14d826236bbe66fcc4ee46fdc8
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(Afterglow
    PRODUCT_NAME "AFTERGLOW"
    COMPANY_NAME "AFTERGLOW"
    ICON_BIG     "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Icon.png"
    ICON_SMALL   "${CMAKE_CURRENT_SOURCE_DIR}/Assets/IconSmall.png"
    VERSION      ${PROJECT_VERSION})

set(AFTERGLOW_AUDIO_SOURCES
    Source/Analysis/Analyser.h
    Source/Analysis/AnalysisEngine.h
    Source/Analysis/AnalysisEngine.cpp
    Source/Analysis/AnalysisFrame.h
    Source/Audio/AudioEndpoint.h
    Source/Audio/AudioEndpoint.cpp
    Source/Audio/AudioFiles.h
    Source/Audio/AudioFiles.cpp
    Source/Audio/AudioSourceManager.h
    Source/Audio/AudioSourceManager.cpp
    Source/Audio/FilePlayer.h
    Source/Audio/InputCapture.h
    Source/Audio/LinkCapture.h
    Source/Audio/LoopbackCapture.h
    Source/Audio/LoopbackCapture.cpp
    Source/Audio/MediaFoundationReader.h
    Source/Audio/MediaFoundationReader.cpp
    Source/Audio/PlaybackEngine.h
    Source/Audio/PlaybackEngine.cpp
    Source/Audio/Playlist.h
    Source/Audio/Playlist.cpp
    Source/Audio/SignalTap.h
    Source/Audio/WindowsCom.h
    Source/Link/AudioLink.h
    Source/Link/AudioLink.cpp)

target_sources(Afterglow PRIVATE
    ${AFTERGLOW_AUDIO_SOURCES}
    Source/Main.cpp
    Source/AutoChanger.h
    Source/MainComponent.h
    Source/MainComponent.cpp
    Source/Link/PluginInstaller.h
    Source/Link/PluginInstaller.cpp
    Source/Update/Release.h
    Source/Update/Updater.h
    Source/Update/Updater.cpp
    Source/VisualController.h
    Source/VisualController.cpp
    Source/Render/Palette.h
    Source/Render/PostEffects.h
    Source/Render/PostEffects.cpp
    Source/Render/RenderTarget.h
    Source/Render/Renderer.h
    Source/Render/Renderer.cpp
    Source/Render/ShaderLibrary.h
    Source/Render/ShaderLibrary.cpp
    Source/Render/Tuning.h
    Source/Render/VisualMode.h
    Source/Render/VisualMode.cpp
    Source/Render/Visuals/FeedbackVisual.h
    Source/Render/Visuals/ParticleStorm.h
    Source/Render/Visuals/PointVisual.h
    Source/Render/Visuals/ShaderVisual.h
    Source/Render/Visuals/RetroBars.h
    Source/Render/Visuals/RetroBars.cpp
    Source/Render/Visuals/SpectrumLandscape.h
    Source/UI/Fullscreen.h
    Source/UI/Fullscreen.cpp
    Source/UI/LevelMeter.h
    Source/UI/SourcePanel.h
    Source/UI/SourcePanel.cpp
    Source/UI/TvCast.h
    Source/UI/TvCast.cpp
    Source/UI/TuningPanel.h
    Source/UI/TuningPanel.cpp
    Source/UI/VisualBar.h
    Source/UI/VisualBar.cpp)

target_include_directories(Afterglow PRIVATE Source)

# Every shader is embedded in the executable. Non-Release builds read the files in
# Shaders/ instead, so they can be edited while the app is running.
# CONFIGURE_DEPENDS picks up newly added shader files on the next build.
file(GLOB AFTERGLOW_SHADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/*.glsl"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/*.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/*.frag")

juce_add_binary_data(AfterglowShaders
    HEADER_NAME ShaderData.h
    NAMESPACE   ShaderData
    SOURCES     ${AFTERGLOW_SHADERS})

juce_add_binary_data(AfterglowAssets
    HEADER_NAME AssetData.h
    NAMESPACE   AssetData
    SOURCES     Assets/Logo.png)

set(AFTERGLOW_COMMON_DEFINITIONS
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_ASIO=1
    NOMINMAX
    WIN32_LEAN_AND_MEAN)

set(AFTERGLOW_WINDOWS_LIBRARIES mfplat mfreadwrite mfuuid propsys shell32 ole32 gdi32 user32)

target_compile_definitions(Afterglow PRIVATE
    ${AFTERGLOW_COMMON_DEFINITIONS}
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Afterglow,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Afterglow,JUCE_VERSION>"
    # A typo in a hot-reloaded shader must show an error, not hit a debug assertion.
    JUCE_DONT_ASSERT_ON_GLSL_COMPILE_ERROR=1
    $<$<NOT:$<CONFIG:Release>>:AFTERGLOW_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Shaders">)

target_link_libraries(Afterglow
    PRIVATE
        AfterglowAssets
        AfterglowShaders
        ${AFTERGLOW_WINDOWS_LIBRARIES}
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_cryptography
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_opengl
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# The plug-in that sends a DAW's sound to the app, for interfaces that can't. It goes beside the app, which can install it.
juce_add_plugin(AfterglowLink
    PRODUCT_NAME             "AFTERGLOW Link"
    COMPANY_NAME             "AFTERGLOW"
    BUNDLE_ID                "com.afterglow.link"
    PLUGIN_MANUFACTURER_CODE Aftg
    PLUGIN_CODE              Aflk
    FORMATS                  VST3
    VST3_CATEGORIES          Fx Analyzer
    VERSION                  ${PROJECT_VERSION})
target_sources(AfterglowLink PRIVATE
    Source/Link/AudioLink.h
    Source/Link/AudioLink.cpp
    Source/Link/LinkPlugin.cpp)
target_compile_definitions(AfterglowLink PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    NOMINMAX
    WIN32_LEAN_AND_MEAN)
target_link_libraries(AfterglowLink
    PRIVATE juce::juce_audio_processors
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
add_custom_target(AfterglowLinkCopy ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_BINARY_DIR}/AfterglowLink_artefacts/$<CONFIG>/VST3/AFTERGLOW Link.vst3"
        "${CMAKE_CURRENT_BINARY_DIR}/Afterglow_artefacts/$<CONFIG>/AFTERGLOW Link.vst3"
    VERBATIM)
add_dependencies(AfterglowLinkCopy AfterglowLink_VST3)

# Run AfterglowTests for the quick tests. AfterglowTests --devices ["device name"] also
# plays a quiet tone and captures it back, through the default output unless one is named.
enable_testing()
juce_add_console_app(AfterglowTests PRODUCT_NAME "AfterglowTests")
target_sources(AfterglowTests PRIVATE ${AFTERGLOW_AUDIO_SOURCES} Tests/AudioTests.cpp)
target_include_directories(AfterglowTests PRIVATE Source)
target_compile_definitions(AfterglowTests PRIVATE ${AFTERGLOW_COMMON_DEFINITIONS} JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1)
target_link_libraries(AfterglowTests
    PRIVATE
        ${AFTERGLOW_WINDOWS_LIBRARIES}
        mf
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_graphics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
add_test(NAME AfterglowTests COMMAND AfterglowTests)

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Afterglow)
