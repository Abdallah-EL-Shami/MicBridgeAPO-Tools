# WASAPI shared-capture initialization test

## Purpose

Determine whether creating and initializing a shared-mode capture IAudioClient—without starting it—is enough to make Windows load MicBridgeAPO.dll into an audiodg.exe process.

This separates stream initialization from the act of starting capture. It does not, by itself, prove that a particular APO registration property was selected.

## Procedure

1. Build Test-CaptureInitialize.cpp with the Windows SDK and MSVC.
2. Run it, optionally passing a substring of the microphone's friendly name.
3. Wait until the program prints INITIALIZED - NOT STARTED and waits for Enter.
4. In another PowerShell window, run Inspect-AudioDG.ps1.
5. Save both outputs, then press Enter to release the client.

## Safety and scope

The program uses shared mode, obtains the endpoint mix format, and calls IAudioClient::Initialize. It does not call IAudioClient::Start, read audio samples, modify the registry, change endpoint properties, restart services, or stop AudioDG.

## Evidence interpretation

A positive module observation demonstrates that the DLL was present in the module list during the initialized-client interval. A negative observation is limited to the process snapshot and the tested endpoint/stream conditions; it does not independently identify the reason the effect was not instantiated.

If initialization fails, preserve the hexadecimal HRESULT. Do not interpret that run as evidence about APO loading because the stream did not reach the initialized state.
