#pragma once
#include <windows.h>
#include <d3d9.h>


// ── Real d3d9.dll function pointer types ────────────────────────────
using PFN_Direct3DCreate9    = IDirect3D9*(WINAPI*)(UINT SDKVersion);
using PFN_Direct3DCreate9Ex  = HRESULT(WINAPI*)(UINT SDKVersion, IDirect3D9Ex**);

//D3DPERF functions
using PFN_D3DPERF_BeginEvent       = int(WINAPI*)(D3DCOLOR, LPCWSTR);
using PFN_D3DPERF_EndEvent         = int(WINAPI*)();
using PFN_D3DPERF_GetStatus        = DWORD(WINAPI*)();
using PFN_D3DPERF_QueryRepeatFrame = BOOL(WINAPI*)();
using PFN_D3DPERF_SetMarker        = void(WINAPI*)(D3DCOLOR, LPCWSTR);
using PFN_D3DPERF_SetOptions       = void(WINAPI*)(DWORD);
using PFN_D3DPERF_SetRegion        = void(WINAPI*)(D3DCOLOR, LPCWSTR);

//less common exports some games/tools reference
using PFN_Direct3DShaderValidatorCreate9 = void*(WINAPI*)();
using PFN_PSGPError                      = void(WINAPI*)();
using PFN_PSGPSampleTexture             = void(WINAPI*)();
using PFN_DebugSetLevel                  = void(WINAPI*)();
using PFN_DebugSetMute                   = void(WINAPI*)();


struct RealD3D9 {
    HMODULE hModule = nullptr;

    //the two we care about
    PFN_Direct3DCreate9   Direct3DCreate9   = nullptr;
    PFN_Direct3DCreate9Ex Direct3DCreate9Ex = nullptr;

    //forwarded exports
    PFN_D3DPERF_BeginEvent       D3DPERF_BeginEvent       = nullptr;
    PFN_D3DPERF_EndEvent         D3DPERF_EndEvent         = nullptr;
    PFN_D3DPERF_GetStatus        D3DPERF_GetStatus        = nullptr;
    PFN_D3DPERF_QueryRepeatFrame D3DPERF_QueryRepeatFrame = nullptr;
    PFN_D3DPERF_SetMarker        D3DPERF_SetMarker        = nullptr;
    PFN_D3DPERF_SetOptions       D3DPERF_SetOptions       = nullptr;
    PFN_D3DPERF_SetRegion        D3DPERF_SetRegion        = nullptr;

    PFN_Direct3DShaderValidatorCreate9 Direct3DShaderValidatorCreate9 = nullptr;
    PFN_PSGPError                      PSGPError                      = nullptr;
    PFN_PSGPSampleTexture             PSGPSampleTexture             = nullptr;
    PFN_DebugSetLevel                  DebugSetLevel                  = nullptr;
    PFN_DebugSetMute                   DebugSetMute                   = nullptr;
};

//load the real system d3d9.dll and resolve all exports
bool ProxyInit();

//unload the real DLL
void ProxyShutdown();

//access the resolved function pointers
RealD3D9& GetRealD3D9();
