#include "LoopbackCapture.h"

#include "WindowsCom.h"

#include <audioclient.h>
#include <mmdeviceapi.h>
#include <ks.h>
#include <ksmedia.h>
#include <propidl.h>

#include <array>

namespace
{
// Declared here because the SDK's own definition needs a separately linked GUID.
const PROPERTYKEY friendlyNameKey { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 14 };

ComPtr<IMMDeviceEnumerator> createEnumerator()
{
    ComPtr<IMMDeviceEnumerator> enumerator;
    CoCreateInstance (__uuidof (MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS (&enumerator));
    return enumerator;
}

juce::String getId (IMMDevice* device)
{
    LPWSTR text = nullptr;

    if (device == nullptr || FAILED (device->GetId (&text)))
        return {};

    const juce::String id (text);
    CoTaskMemFree (text);
    return id;
}

juce::String getName (IMMDevice* device)
{
    ComPtr<IPropertyStore> properties;
    PROPVARIANT value;
    PropVariantInit (&value);
    juce::String name;

    if (SUCCEEDED (device->OpenPropertyStore (STGM_READ, &properties))
        && SUCCEEDED (properties->GetValue (friendlyNameKey, &value))
        && value.vt == VT_LPWSTR)
        name = value.pwszVal;

    PropVariantClear (&value);
    return name.isNotEmpty() ? name : juce::String ("Unknown device");
}

ComPtr<IMMDevice> getDefaultDevice (IMMDeviceEnumerator* enumerator)
{
    ComPtr<IMMDevice> device;
    enumerator->GetDefaultAudioEndpoint (eRender, eMultimedia, &device);
    return device;
}

enum class SampleType { float32, int16, int32, unsupported };

SampleType getSampleType (const WAVEFORMATEX& format)
{
    auto tag = format.wFormatTag;

    if (tag == WAVE_FORMAT_EXTENSIBLE)
    {
        const auto& subFormat = reinterpret_cast<const WAVEFORMATEXTENSIBLE&> (format).SubFormat;

        if (subFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT) tag = WAVE_FORMAT_IEEE_FLOAT;
        else if (subFormat == KSDATAFORMAT_SUBTYPE_PCM)   tag = WAVE_FORMAT_PCM;
    }

    if (tag == WAVE_FORMAT_IEEE_FLOAT && format.wBitsPerSample == 32) return SampleType::float32;
    if (tag == WAVE_FORMAT_PCM && format.wBitsPerSample == 16)        return SampleType::int16;
    if (tag == WAVE_FORMAT_PCM && format.wBitsPerSample == 32)        return SampleType::int32;

    return SampleType::unsupported;
}

float readSample (const BYTE* data, SampleType type, size_t index) noexcept
{
    switch (type)
    {
        case SampleType::float32: return reinterpret_cast<const float*> (data)[index];
        case SampleType::int16:   return (float) reinterpret_cast<const INT16*> (data)[index] / 32768.0f;
        case SampleType::int32:   return (float) reinterpret_cast<const INT32*> (data)[index] / 2147483648.0f;
        case SampleType::unsupported: break;
    }

    return 0.0f;
}

juce::String describe (const juce::String& action, HRESULT result)
{
    return action + " (0x" + juce::String::toHexString ((int) result) + ")";
}
} // namespace

LoopbackCapture::LoopbackCapture (SignalTap& tapToFeed)
    : Thread ("Loopback capture"), tap (tapToFeed)
{
}

LoopbackCapture::~LoopbackCapture()
{
    stop();
}

std::vector<LoopbackCapture::Device> LoopbackCapture::getDevices()
{
    const ScopedCom com (COINIT_APARTMENTTHREADED);
    std::vector<Device> devices;
    const auto enumerator = createEnumerator();
    ComPtr<IMMDeviceCollection> collection;
    UINT count = 0;

    if (enumerator == nullptr
        || FAILED (enumerator->EnumAudioEndpoints (eRender, DEVICE_STATE_ACTIVE, &collection))
        || FAILED (collection->GetCount (&count)))
        return devices;

    for (UINT i = 0; i < count; ++i)
    {
        ComPtr<IMMDevice> device;

        if (SUCCEEDED (collection->Item (i, &device)))
            devices.push_back ({ getId (device.Get()), getName (device.Get()) });
    }

    return devices;
}

void LoopbackCapture::start (const juce::String& newDeviceId)
{
    stop();
    deviceId = newDeviceId;
    setStatus ("Starting...");
    startThread (Priority::high);
}

void LoopbackCapture::stop()
{
    signalThreadShouldExit();
    notify();
    stopThread (3000);
}

juce::String LoopbackCapture::getStatus() const
{
    const juce::ScopedLock lock (statusLock);
    return status;
}

void LoopbackCapture::setStatus (const juce::String& newStatus)
{
    const juce::ScopedLock lock (statusLock);
    status = newStatus;
}

void LoopbackCapture::run()
{
    const ScopedCom com (COINIT_MULTITHREADED);

    while (! threadShouldExit())
    {
        if (const auto error = capture(); error.isNotEmpty())
        {
            setStatus (error + ". Retrying...");
            wait (1000);
        }
    }
}

juce::String LoopbackCapture::capture()
{
    const auto enumerator = createEnumerator();

    if (enumerator == nullptr)
        return "Windows audio is unavailable";

    const auto followDefault = deviceId.isEmpty();
    ComPtr<IMMDevice> device;

    if (followDefault)
        device = getDefaultDevice (enumerator.Get());
    else
        enumerator->GetDevice (deviceId.toWideCharPointer(), &device);

    if (device == nullptr)
        return followDefault ? "No output device found" : "Output device not connected";

    const auto openedId = getId (device.Get());
    const auto name = getName (device.Get());

    ComPtr<IAudioClient> client;

    if (const auto result = device->Activate (__uuidof (IAudioClient), CLSCTX_ALL, nullptr, &client); FAILED (result))
        return describe ("Can't open " + name, result);

    WAVEFORMATEX* mixFormat = nullptr;

    if (const auto result = client->GetMixFormat (&mixFormat); FAILED (result))
        return describe ("Can't read the format of " + name, result);

    const std::unique_ptr<WAVEFORMATEX, decltype (&CoTaskMemFree)> format (mixFormat, &CoTaskMemFree);
    const auto sampleType = getSampleType (*format);

    if (sampleType == SampleType::unsupported)
        return name + " uses an unsupported sample format";

    constexpr REFERENCE_TIME bufferDuration = 200 * 10000; // 200 ms, in 100 ns units

    if (const auto result = client->Initialize (AUDCLNT_SHAREMODE_SHARED,
                                                AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
                                                bufferDuration, 0, format.get(), nullptr);
        FAILED (result))
        return describe ("Can't capture from " + name, result);

    const std::unique_ptr<void, decltype (&CloseHandle)> packetReady (CreateEventW (nullptr, FALSE, FALSE, nullptr), &CloseHandle);
    ComPtr<IAudioCaptureClient> captureClient;

    if (packetReady == nullptr
        || FAILED (client->SetEventHandle (packetReady.get()))
        || FAILED (client->GetService (IID_PPV_ARGS (&captureClient)))
        || FAILED (client->Start()))
        return "Can't start capturing from " + name;

    tap.setSampleRate (format->nSamplesPerSec);
    setStatus ("Listening to " + name + " at " + juce::String ((int) format->nSamplesPerSec) + " Hz");

    const auto numChannels = (size_t) format->nChannels;
    const auto rightChannel = numChannels > 1 ? (size_t) 1 : (size_t) 0;
    std::array<float, 512> left, right;
    juce::String error;
    auto lastDefaultCheck = juce::Time::getMillisecondCounter();

    while (! threadShouldExit() && error.isEmpty())
    {
        // The timeout keeps us responsive while nothing is playing.
        WaitForSingleObject (packetReady.get(), 100);

        for (;;)
        {
            BYTE* data = nullptr;
            UINT32 numFrames = 0;
            DWORD flags = 0;
            const auto result = captureClient->GetBuffer (&data, &numFrames, &flags, nullptr, nullptr);

            if (result == AUDCLNT_S_BUFFER_EMPTY)
                break;

            if (FAILED (result))
            {
                error = name + " stopped or was disconnected";
                break;
            }

            const auto silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0;

            for (size_t start = 0; start < numFrames; start += left.size())
            {
                const auto blockSize = juce::jmin (left.size(), (size_t) numFrames - start);

                for (size_t i = 0; i < blockSize; ++i)
                {
                    const auto frame = (start + i) * numChannels;
                    left[i]  = silent ? 0.0f : readSample (data, sampleType, frame);
                    right[i] = silent ? 0.0f : readSample (data, sampleType, frame + rightChannel);
                }

                tap.push (left.data(), right.data(), (int) blockSize);
            }

            captureClient->ReleaseBuffer (numFrames);
        }

        if (const auto now = juce::Time::getMillisecondCounter(); followDefault && now - lastDefaultCheck > 1000)
        {
            lastDefaultCheck = now;

            if (getId (getDefaultDevice (enumerator.Get()).Get()) != openedId)
                break;
        }
    }

    client->Stop();
    return error;
}
