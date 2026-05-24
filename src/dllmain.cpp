#include "src/proxy.h"
#include "src/logger.h"
#include "src/D3D9/WrappedD3D9.hpp"
#include "src/proxy.h"
#include <d3d9.h>

BOOL WINAPI DllMain(HINSTANCE hInstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
    (void)hInstDLL;
    (void)lpvReserved;

    switch (fdwReason){
        case DLL_PROCESS_ATTACH:{
            DisableThreadLibraryCalls(hInstDLL);

            logger::init();
            logger::info("Starting DX9toEx");
            if (!ProxyInit()) {
                logger::error("Proxy init failed could not load real d3d9.dll");
                return FALSE;
            }
            break;
        }
        case DLL_PROCESS_DETACH:{
            logger::info("D3D9 Proxy unloading");
            ProxyShutdown();
            logger::shutdown();
            break;
        }
        default:
            break;
    }
    return TRUE;
}

static RealD3D9 g_real{};

template<typename T>
static void LoadProc(HMODULE hMod, const char* name, T& out, bool required = false) {
    out = reinterpret_cast<T>(GetProcAddress(hMod, name));
    if (out) {
        logger::debug("Resolved: {}", name);
    } else if (required) {
        logger::error("MISSING (required): {}", name);
    } else {
        logger::trace("Not found (optional): {}", name);
    }
}

bool ProxyInit() {
    //get the real system d3d9.dll path
    char sysDir[MAX_PATH]{};
    GetSystemDirectoryA(sysDir, MAX_PATH);

    std::string realPath = std::string(sysDir) + "\\d3d9.dll";
    logger::info("Loading real d3d9.dll from: {}", realPath);

    g_real.hModule = LoadLibraryA(realPath.c_str());
    if (!g_real.hModule) {
        logger::error("Failed to load real d3d9.dll! Error: {}", GetLastError());
        return false;
    }

    LoadProc(g_real.hModule, "Direct3DCreate9",   g_real.Direct3DCreate9,   true);
    LoadProc(g_real.hModule, "Direct3DCreate9Ex", g_real.Direct3DCreate9Ex, true);

    if (!g_real.Direct3DCreate9 || !g_real.Direct3DCreate9Ex){
        logger::error("Critical d3d9 exports missing — cannot proceed");
        FreeLibrary(g_real.hModule);
        g_real.hModule = nullptr;
        return false;
    }

    //resolve fowared exports, not needed so much
    LoadProc(g_real.hModule, "D3DPERF_BeginEvent",       g_real.D3DPERF_BeginEvent);
    LoadProc(g_real.hModule, "D3DPERF_EndEvent",         g_real.D3DPERF_EndEvent);
    LoadProc(g_real.hModule, "D3DPERF_GetStatus",        g_real.D3DPERF_GetStatus);
    LoadProc(g_real.hModule, "D3DPERF_QueryRepeatFrame", g_real.D3DPERF_QueryRepeatFrame);
    LoadProc(g_real.hModule, "D3DPERF_SetMarker",        g_real.D3DPERF_SetMarker);
    LoadProc(g_real.hModule, "D3DPERF_SetOptions",       g_real.D3DPERF_SetOptions);
    LoadProc(g_real.hModule, "D3DPERF_SetRegion",        g_real.D3DPERF_SetRegion);

    LoadProc(g_real.hModule, "Direct3DShaderValidatorCreate9", g_real.Direct3DShaderValidatorCreate9);
    LoadProc(g_real.hModule, "PSGPError",                      g_real.PSGPError);
    LoadProc(g_real.hModule, "PSGPSampleTexture",             g_real.PSGPSampleTexture);
    LoadProc(g_real.hModule, "DebugSetLevel",                  g_real.DebugSetLevel);
    LoadProc(g_real.hModule, "DebugSetMute",                   g_real.DebugSetMute);

    logger::info("Real d3d9.dll loaded and all exports resolved");
    return true;
}

void ProxyShutdown() {
    if (g_real.hModule)
    {
        logger::info("Unloading real d3d9.dll");
        FreeLibrary(g_real.hModule);
        g_real = {};
    }
}

RealD3D9& GetRealD3D9()
{
    return g_real;
}

extern "C" IDirect3D9* WINAPI Direct3DCreate9(UINT SDKVersion)
{
    logger::info("Direct3DCreate9 called (SDK version: {}) — changing to Ex!", SDKVersion);

    auto& real = GetRealD3D9();

    if (!real.Direct3DCreate9Ex) {
        logger::error("Real Direct3DCreate9Ex not available");
        return nullptr;
    }

    IDirect3D9Ex* realD3D9Ex = nullptr;
    //ask the system for an Ex object instead of a standard one
    HRESULT hr = real.Direct3DCreate9Ex(SDKVersion, &realD3D9Ex);

    if (FAILED(hr) || !realD3D9Ex)
    {
        logger::error("Real Direct3DCreate9Ex failed: HRESULT {:#010x}", static_cast<unsigned>(hr));
        return nullptr;
    }

    logger::info("Real Direct3DCreate9Ex returned {:p}, wrapping as standard D3D9", static_cast<void*>(realD3D9Ex));

    //hand the Ex object to the wrapper, returning it as a standard IDirect3D9
    return new WrappedD3D9(realD3D9Ex);
}

extern "C" HRESULT WINAPI Direct3DCreate9Ex(UINT SDKVersion, IDirect3D9Ex** ppD3D) {
    logger::info("Direct3DCreate9Ex called (SDK version: {}) — forwarding to real DLL", SDKVersion);

    auto& real = GetRealD3D9();
    if (real.Direct3DCreate9Ex) {
        return real.Direct3DCreate9Ex(SDKVersion, ppD3D);
    }
    return D3DERR_NOTAVAILABLE;
}

extern "C" int WINAPI D3DPERF_BeginEvent(D3DCOLOR col, LPCWSTR wszName) {
    auto fn = GetRealD3D9().D3DPERF_BeginEvent;
    return fn ? fn(col, wszName) : 0;
}

extern "C" int WINAPI D3DPERF_EndEvent() {
    auto fn = GetRealD3D9().D3DPERF_EndEvent;
    return fn ? fn() : 0;
}

extern "C" DWORD WINAPI D3DPERF_GetStatus() {
    auto fn = GetRealD3D9().D3DPERF_GetStatus;
    return fn ? fn() : 0;
}

extern "C" BOOL WINAPI D3DPERF_QueryRepeatFrame() {
    auto fn = GetRealD3D9().D3DPERF_QueryRepeatFrame;
    return fn ? fn() : FALSE;
}

extern "C" void WINAPI D3DPERF_SetMarker(D3DCOLOR col, LPCWSTR wszName) {
    auto fn = GetRealD3D9().D3DPERF_SetMarker;
    if (fn) fn(col, wszName);
}

extern "C" void WINAPI D3DPERF_SetOptions(DWORD dwOptions) {
    auto fn = GetRealD3D9().D3DPERF_SetOptions;
    if (fn) fn(dwOptions);
}

extern "C" void WINAPI D3DPERF_SetRegion(D3DCOLOR col, LPCWSTR wszName) {
    auto fn = GetRealD3D9().D3DPERF_SetRegion;
    if (fn) fn(col, wszName);
}

extern "C" void* WINAPI Direct3DShaderValidatorCreate9() {
    auto fn = GetRealD3D9().Direct3DShaderValidatorCreate9;
    return fn ? fn() : nullptr;
}

extern "C" void WINAPI PSGPError() {
    auto fn = GetRealD3D9().PSGPError;
    if (fn) fn();
}

extern "C" void WINAPI PSGPSampleTexture() {
    auto fn = GetRealD3D9().PSGPSampleTexture;
    if (fn) fn();
}

extern "C" void WINAPI DebugSetLevel() {
    auto fn = GetRealD3D9().DebugSetLevel;
    if (fn) fn();
}

extern "C" void WINAPI DebugSetMute() {
    auto fn = GetRealD3D9().DebugSetMute;
    if (fn) fn();
}