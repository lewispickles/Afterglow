#pragma once

#include <juce_core/juce_core.h>

#include <windows.h>
#include <objbase.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

/** Initialises COM on the current thread for as long as this object exists. */
class ScopedCom
{
public:
    explicit ScopedCom (DWORD model) : result (CoInitializeEx (nullptr, model)) {}
    ~ScopedCom() { if (SUCCEEDED (result)) CoUninitialize(); }

private:
    const HRESULT result;

    JUCE_DECLARE_NON_COPYABLE (ScopedCom)
};
