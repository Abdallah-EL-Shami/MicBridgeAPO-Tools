
#include windows.h
#include mmdeviceapi.h
#include audioclient.h
#include functiondiscoverykeys_devpkey.h
#include propvarutil.h
#include iostream
#include string

#pragma comment(lib, ole32.lib)
#pragma comment(lib, propsys.lib)

int wmain()
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        stdwcout  LCoInitializeEx failed   stdhex  hr  Ln;
        return 1;
    }

    IMMDeviceEnumerator enumerator = nullptr;
    IMMDeviceCollection collection = nullptr;
    IMMDevice selected = nullptr;
    IAudioClient client = nullptr;
    WAVEFORMATEX format = nullptr;

    hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator), nullptr,
        CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
        (void)&enumerator);

    if (FAILED(hr)) goto cleanup;

    hr = enumerator-EnumAudioEndpoints(
        eCapture, DEVICE_STATE_ACTIVE, &collection);

    if (FAILED(hr)) goto cleanup;

    UINT count = 0;
    collection-GetCount(&count);

    for (UINT i = 0; i  count; ++i) {
        IMMDevice device = nullptr;
        IPropertyStore props = nullptr;
        PROPVARIANT name;
        PropVariantInit(&name);

        if (SUCCEEDED(collection-Item(i, &device)) &&
            SUCCEEDED(device-OpenPropertyStore(STGM_READ, &props)) &&
            SUCCEEDED(props-GetValue(PKEY_Device_FriendlyName, &name))) {

            stdwstring friendly = name.pwszVal  name.pwszVal  L;
            stdwcout  LCapture device   friendly  Ln;

            if (friendly.find(LAT2040USB) != stdwstringnpos) {
                selected = device;
                selected-AddRef();
            }
        }

        PropVariantClear(&name);
        if (props) props-Release();
        if (device) device-Release();

        if (selected) break;
    }

    if (!selected) {
        stdwcout  LAT2040USB not found.n;
        goto cleanup;
    }

    hr = selected-Activate(
        __uuidof(IAudioClient), CLSCTX_ALL,
        nullptr, (void)&client);

    if (FAILED(hr)) goto cleanup;

    hr = client-GetMixFormat(&format);
    if (FAILED(hr)) goto cleanup;

    stdwcout  LnInitializing shared capture stream...n;

    hr = client-Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        0,
        10000000,  1 second buffer
        0,
        format,
        nullptr);

    stdwcout  LInitialize HRESULT 0x
                stdhex  (unsigned long)hr  Ln;

    if (SUCCEEDED(hr)) {
        stdwcout  LINITIALIZED - NOT STARTEDn;
        stdwcout  LHolding initialized stream for 30 seconds...n;

        Sleep(30000);

        stdwcout  LTest finished. Start was never called.n;
    }

cleanup
    if (format) CoTaskMemFree(format);
    if (client) client-Release();
    if (selected) selected-Release();
    if (collection) collection-Release();
    if (enumerator) enumerator-Release();

    CoUninitialize();
    return FAILED(hr)  1  0;
}
