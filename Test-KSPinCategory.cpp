#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <objbase.h>
#include <setupapi.h>
#include <ks.h>
#include <ksmedia.h>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cwctype>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "ole32.lib")

static std::wstring GuidText(const GUID& value) {
    wchar_t text[64]{};
    StringFromGUID2(value, text, ARRAYSIZE(text));
    return text;
}

static std::wstring GetDeviceProperty(
    HDEVINFO set, SP_DEVINFO_DATA& device, DWORD property) {
    DWORD type = 0, required = 0;
    SetupDiGetDeviceRegistryPropertyW(set, &device, property, &type,
        nullptr, 0, &required);
    if (!required) return L"";
    std::vector<BYTE> buffer(required + sizeof(wchar_t));
    if (!SetupDiGetDeviceRegistryPropertyW(set, &device, property, &type,
        buffer.data(), static_cast<DWORD>(buffer.size()), nullptr))
        return L"";
    return reinterpret_cast<const wchar_t*>(buffer.data());
}

static bool QueryPin(HANDLE filter, ULONG pinId, ULONG propertyId,
    void* output, ULONG outputSize) {
    KSP_PIN request{};
    request.Property.Set = KSPROPSETID_Pin;
    request.Property.Id = propertyId;
    request.Property.Flags = KSPROPERTY_TYPE_GET;
    request.PinId = pinId;
    DWORD returned = 0;
    return DeviceIoControl(filter, IOCTL_KS_PROPERTY, &request, sizeof(request),
        output, outputSize, &returned, nullptr) != FALSE;
}

int wmain() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::wcout << L"=== KS AUDIO FILTER / PIN ENUMERATION ===\n";
    std::wcout << L"Target: USB VID_0909 PID_0058 (AT2040USB)\n";
    std::wcout << L"Read-only diagnostic; no settings are changed.\n";

    HDEVINFO set = SetupDiGetClassDevsW(&KSCATEGORY_AUDIO, nullptr, nullptr,
        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (set == INVALID_HANDLE_VALUE) {
        std::wcerr << L"SetupDiGetClassDevs failed: " << GetLastError() << L"\n";
        CoUninitialize();
        return 1;
    }

    unsigned scanned = 0, matched = 0;
    for (DWORD index = 0;; ++index) {
        SP_DEVICE_INTERFACE_DATA interfaceData{};
        interfaceData.cbSize = sizeof(interfaceData);
        if (!SetupDiEnumDeviceInterfaces(set, nullptr, &KSCATEGORY_AUDIO,
            index, &interfaceData)) {
            if (GetLastError() == ERROR_NO_MORE_ITEMS) break;
            continue;
        }

        DWORD required = 0;
        SetupDiGetDeviceInterfaceDetailW(set, &interfaceData, nullptr, 0,
            &required, nullptr);
        if (!required) continue;

        std::vector<BYTE> detailBuffer(required);
        auto detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(
            detailBuffer.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        SP_DEVINFO_DATA deviceData{};
        deviceData.cbSize = sizeof(deviceData);

        if (!SetupDiGetDeviceInterfaceDetailW(set, &interfaceData, detail,
            required, nullptr, &deviceData)) continue;

        ++scanned;
        wchar_t instanceId[2048]{};
        SetupDiGetDeviceInstanceIdW(set, &deviceData, instanceId,
            ARRAYSIZE(instanceId), nullptr);
        const auto hardwareId = GetDeviceProperty(set, deviceData, SPDRP_HARDWAREID);
        const auto friendly = GetDeviceProperty(set, deviceData, SPDRP_FRIENDLYNAME);
        const auto description = GetDeviceProperty(set, deviceData, SPDRP_DEVICEDESC);

        std::wstring identity = instanceId;
        identity += L" " + hardwareId + L" " + friendly + L" " + description;
        std::transform(identity.begin(), identity.end(), identity.begin(), ::towupper);
        if (identity.find(L"VID_0909&PID_0058") == std::wstring::npos &&
            identity.find(L"AT2040USB") == std::wstring::npos) continue;

        ++matched;
        std::wcout << L"\n========================================\n";
        std::wcout << L"TARGET KS FILTER #" << matched << L"\n";
        std::wcout << L"Friendly name: " << friendly << L"\n";
        std::wcout << L"Description: " << description << L"\n";
        std::wcout << L"Instance ID: " << instanceId << L"\n";
        std::wcout << L"Interface: " << detail->DevicePath << L"\n";

        HANDLE filter = CreateFileW(detail->DevicePath,
            GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (filter == INVALID_HANDLE_VALUE)
            filter = CreateFileW(detail->DevicePath, GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL, nullptr);
        if (filter == INVALID_HANDLE_VALUE) {
            std::wcout << L"Open filter failed: " << GetLastError() << L"\n";
            continue;
        }

        KSPROPERTY countRequest{};
        countRequest.Set = KSPROPSETID_Pin;
        countRequest.Id = KSPROPERTY_PIN_CTYPES;
        countRequest.Flags = KSPROPERTY_TYPE_GET;
        ULONG pinCount = 0;
        DWORD returned = 0;
        if (!DeviceIoControl(filter, IOCTL_KS_PROPERTY, &countRequest,
            sizeof(countRequest), &pinCount, sizeof(pinCount), &returned, nullptr)) {
            std::wcout << L"KSPROPERTY_PIN_CTYPES failed: " << GetLastError() << L"\n";
            CloseHandle(filter);
            continue;
        }

        std::wcout << L"Pin count: " << pinCount << L"\n";
        for (ULONG pin = 0; pin < pinCount; ++pin) {
            KSPIN_DATAFLOW flow{};
            KSPIN_COMMUNICATION communication{};
            GUID category{}, name{};
            const bool gotFlow = QueryPin(filter, pin, KSPROPERTY_PIN_DATAFLOW,
                &flow, sizeof(flow));
            const bool gotCommunication = QueryPin(filter, pin,
                KSPROPERTY_PIN_COMMUNICATION, &communication, sizeof(communication));
            const bool gotCategory = QueryPin(filter, pin,
                KSPROPERTY_PIN_CATEGORY, &category, sizeof(category));
            const bool gotName = QueryPin(filter, pin, KSPROPERTY_PIN_NAME,
                &name, sizeof(name));

            std::wcout << L"\nPin ID: " << pin << L"\n  DataFlow: ";
            if (gotFlow) std::wcout << (flow == KSPIN_DATAFLOW_IN ? L"IN" :
                flow == KSPIN_DATAFLOW_OUT ? L"OUT" : L"UNKNOWN");
            else std::wcout << L"unavailable";
            std::wcout << L"\n  Communication: ";
            if (gotCommunication) std::wcout << communication;
            else std::wcout << L"unavailable";
            std::wcout << L"\n  Category: ";
            if (gotCategory) std::wcout << GuidText(category);
            else std::wcout << L"unavailable";
            std::wcout << L"\n  Name GUID: ";
            if (gotName) std::wcout << GuidText(name);
            else std::wcout << L"unavailable";
            std::wcout << L"\n";
        }
        CloseHandle(filter);
    }

    std::wcout << L"\n=== SUMMARY ===\n";
    std::wcout << L"Audio interfaces scanned: " << scanned << L"\n";
    std::wcout << L"Target filters matched: " << matched << L"\n";
    if (!matched) std::wcout << L"No target KS filter matched VID/PID or name.\n";
    SetupDiDestroyDeviceInfoList(set);
    CoUninitialize();
    std::wcout << L"=== COMPLETE ===\n";
    return 0;
}
