# MicBridgeAPO Tools

Small diagnostic utilities for investigating Windows Audio Processing Object (APO) activation. These tools are separate from the MicBridgeAPO product repository.

## Test shared capture initialization

1. Build Test-CaptureInitialize.cpp from a Visual Studio Developer Command Prompt with the Windows SDK:

   cl /std:c++17 /EHsc /W4 Test-CaptureInitialize.cpp /link ole32.lib propsys.lib

2. Run the executable. By default it searches active capture endpoints for AT2040USB. To search for another friendly-name substring, pass it as an argument:

   Test-CaptureInitialize.exe "Microphone"

3. The program calls IAudioClient::Initialize in shared mode and deliberately does not call IAudioClient::Start. It keeps the initialized client alive until Enter is pressed.

4. While the C++ program is waiting, open a second PowerShell window and run:

   .\Inspect-AudioDG.ps1

   Run PowerShell elevated if module enumeration is denied. The script reports each AudioDG process and whether the requested DLL appears in its loaded-module list.

5. Press Enter in the C++ window to release the unstarted audio client.

The test does not change registry values, endpoint settings, services, or certificates. It does initialize a shared-mode capture client, so Windows may create or reuse an audio-engine process and initialize the endpoint processing graph.

## Interpreting the result

- Initialize succeeds and the DLL appears in AudioDG: the initialized shared-mode stream was sufficient to cause the DLL to be loaded in this test.
- Initialize succeeds but the DLL does not appear: this test did not observe the DLL loading. That alone does not prove why EFX was omitted or rejected.
- Initialize fails: the APO-load question remains untested; record the exact HRESULT.
- The DLL appears only while the test is holding the client: loading may be tied to the lifetime of the initialized stream.

Record the complete console output and the PowerShell module report, including any ModuleError.

## Notes

- A successful Initialize is not the same as starting capture; this test never calls Start.
- The endpoint is selected by a case-insensitive substring of its friendly name.
- The module inspection is a point-in-time snapshot. Run it while the test program is waiting.
