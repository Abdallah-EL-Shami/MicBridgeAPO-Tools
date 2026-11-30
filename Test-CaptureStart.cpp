#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propvarutil.h>
#include <wrl/client.h>

#include <iostream>
#include <memory>
#include <string>
#include <iomanip>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "propsys.lib")

using Microsoft::WRL::ComPtr;

static void PrintHr(const wchar_t* label, HRESULT hr)
{
    std::wcout << label << L"0x"
               << std::hex << static_cast<unsigned long>(hr)
               << std::dec << L"\n";
}

static HRESULT RunTest(const std::wstring& target)
{
    ComPtr<IMMDeviceEnumerator> enumerator;
    ComPtr<IMMDeviceCollection> collection;
    ComPtr<IMMDevice> selected;
    ComPtr<IAudioClient> client;
    std::unique_ptr<WAVEFORMATEX, decltype(&CoTaskMemFree)> format(nullptr, &CoTaskMemFree);

    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
        IID_PPV_ARGS(&enumerator));
    if (FAILED(hr)) {
        PrintHr(L"CoCreateInstance(MMDeviceEnumerator) failed: ", hr);
        return hr;
    }

    hr = enumerator->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &collection);
    if (FAILED(hr)) {
        PrintHr(L"EnumAudioEndpoints failed: ", hr);
        return hr;
    }

    UINT count = 0;
    hr = collection->GetCount(&count);
    if (FAILED(hr)) {
        PrintHr(L"GetCount failed: ", hr);
        return hr;
    }

    std::wcout << L"Active capture endpoints:\n";
    for (UINT i = 0; i < count; ++i) {
        ComPtr<IMMDevice> device;
        ComPtr<IPropertyStore> props;
        PROPVARIANT name;
        PropVariantInit(&name);

        HRESULT itemHr = collection->Item(i, &device);
        if (SUCCEEDED(itemHr))
            itemHr = device->OpenPropertyStore(STGM_READ, &props);
        if (SUCCEEDED(itemHr))
            itemHr = props->GetValue(PKEY_Device_FriendlyName, &name);

        std::wstring friendly;
        if (SUCCEEDED(itemHr) && name.vt == VT_LPWSTR && name.pwszVal)
            friendly = name.pwszVal;

        std::wcout << L"  [" << i << L"] "
                   << (friendly.empty() ? L"(name unavailable)" : friendly)
                   << L"\n";

        if (!selected && !friendly.empty() &&
            friendly.find(target) != std::wstring::npos)
            selected = device;

        PropVariantClear(&name);
    }

    if (!selected) {
        std::wcout << L"\nNo active capture endpoint matched: " << target << L"\n";
        return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
    }

    hr = selected->Activate(
        __uuidof(IAudioClient), CLSCTX_ALL, nullptr,
        reinterpret_cast<void**>(client.GetAddressOf()));
    if (FAILED(hr)) {
        PrintHr(L"Activate(IAudioClient) failed: ", hr);
        return hr;
    }

    WAVEFORMATEX* rawFormat = nullptr;
    hr = client->GetMixFormat(&rawFormat);
    if (FAILED(hr)) {
        PrintHr(L"GetMixFormat failed: ", hr);
        return hr;
    }
    format.reset(rawFormat);

    std::wcout << L"\nCalling IAudioClient::Initialize in shared mode...\n";
    hr = client->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        0,
        10000000,
        0,
        format.get(),
        nullptr);
    PrintHr(L"Initialize HRESULT: ", hr);
    if (FAILED(hr))
        return hr;

    std::wcout << L"\nCalling IAudioClient::Start...\n";
    hr = client->Start();
    PrintHr(L"Start HRESULT: ", hr);
    if (FAILED(hr))
        return hr;

    std::wcout
        << L"\nRESULT: STREAM STARTED. No capture packets are read by this test.\n"
        << L"The stream will remain active until you press Enter.\n"
        << L"While this window waits, inspect AudioDG.exe for MicBridgeAPO.dll.\n";

    std::wstring line;
    std::getline(std::wcin, line);

    const HRESULT stopHr = client->Stop();
    PrintHr(L"Stop HRESULT: ", stopHr);
    return SUCCEEDED(stopHr) ? hr : stopHr;
}

int wmain(int argc, wchar_t* argv[])
{
    const std::wstring target = (argc > 1) ? argv[1] : L"AT2040USB";

    const HRESULT initHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(initHr)) {
        PrintHr(L"CoInitializeEx failed: ", initHr);
        return 1;
    }

    const HRESULT hr = RunTest(target);
    CoUninitialize();
    return SUCCEEDED(hr) ? 0 : 1;
}
