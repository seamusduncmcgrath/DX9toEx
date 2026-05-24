#include "src/D3D9/WrappedD3D9.hpp"
#include "src/D3D9/WrappedDevice9.hpp"
#include "src/logger.h"


WrappedD3D9::WrappedD3D9(IDirect3D9Ex* real) : m_real(real) {
    logger::info("WrappedD3D9 created (real Ex={:p})", static_cast<void*>(real));
}

WrappedD3D9::~WrappedD3D9() {
    logger::info("WrappedD3D9 destroyed");
}

// ── IUnknown ────────────────────────────────────────────────────────

HRESULT STDMETHODCALLTYPE WrappedD3D9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;

    if (riid == IID_IDirect3D9 || riid == IID_IUnknown) {
        AddRef();
        *ppvObj = static_cast<IDirect3D9*>(this);
        return S_OK;
    }

    return m_real->QueryInterface(riid, ppvObj);
}

ULONG STDMETHODCALLTYPE WrappedD3D9::AddRef() {
    return ++m_refCount;
}

ULONG STDMETHODCALLTYPE WrappedD3D9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) {
        logger::debug("WrappedD3D9 ref count hit 0, releasing real object {:p}", static_cast<void*>(m_real));
        m_real->Release();
        delete this;
    }
    return ref;
}

// ── IDirect3D9 — Pure Forwards ─────────────────────────────────────

HRESULT STDMETHODCALLTYPE WrappedD3D9::RegisterSoftwareDevice(void* pInitializeFunction) {
    logger::info("This is a weird ass game that calls RegisterSoftwareDevice");
    return m_real->RegisterSoftwareDevice(pInitializeFunction);
}

UINT STDMETHODCALLTYPE WrappedD3D9::GetAdapterCount() {
    return m_real->GetAdapterCount();
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER9* pIdentifier) {
    HRESULT hr = m_real->GetAdapterIdentifier(Adapter, Flags, pIdentifier);
    if (SUCCEEDED(hr) && pIdentifier) {
        logger::info("GetAdapterIdentifier adapter={} gpu={} vendor=0x{:04X} device=0x{:04X}",
            Adapter, pIdentifier->Description, pIdentifier->VendorId, pIdentifier->DeviceId);
    }
    return hr;
}

UINT STDMETHODCALLTYPE WrappedD3D9::GetAdapterModeCount(UINT Adapter, D3DFORMAT Format) {
    return m_real->GetAdapterModeCount(Adapter, Format);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::EnumAdapterModes(UINT Adapter, D3DFORMAT Format, UINT Mode, D3DDISPLAYMODE* pMode) {
    return m_real->EnumAdapterModes(Adapter, Format, Mode, pMode);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE* pMode) {
    return m_real->GetAdapterDisplayMode(Adapter, pMode);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceType(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, D3DFORMAT BackBufferFormat, BOOL bWindowed) {
    return m_real->CheckDeviceType(Adapter, DevType, AdapterFormat, BackBufferFormat, bWindowed);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, DWORD Usage, D3DRESOURCETYPE RType, D3DFORMAT CheckFormat) {
    return m_real->CheckDeviceFormat(Adapter, DevType, AdapterFormat, Usage, RType, CheckFormat);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceMultiSampleType(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT SurfaceFormat, BOOL Windowed, D3DMULTISAMPLE_TYPE MultiSampleType, DWORD* pQualityLevels) {
    return m_real->CheckDeviceMultiSampleType(Adapter, DevType, SurfaceFormat, Windowed, MultiSampleType, pQualityLevels);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDepthStencilMatch(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, D3DFORMAT RenderTargetFormat, D3DFORMAT DepthStencilFormat) {
    return m_real->CheckDepthStencilMatch(Adapter, DevType, AdapterFormat, RenderTargetFormat, DepthStencilFormat);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceFormatConversion(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT SourceFormat, D3DFORMAT TargetFormat) {
    return m_real->CheckDeviceFormatConversion(Adapter, DevType, SourceFormat, TargetFormat);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::GetDeviceCaps(UINT Adapter, D3DDEVTYPE DevType, D3DCAPS9* pCaps) {
    return m_real->GetDeviceCaps(Adapter, DevType, pCaps);
}

HMONITOR STDMETHODCALLTYPE WrappedD3D9::GetAdapterMonitor(UINT Adapter) {
    return m_real->GetAdapterMonitor(Adapter);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::CreateDevice(
    UINT Adapter,
    D3DDEVTYPE DevType,
    HWND hFocusWindow,
    DWORD BehaviorFlags,
    D3DPRESENT_PARAMETERS* pPresentationParameters,
    IDirect3DDevice9** ppReturnedDeviceInterface)
{
    logger::info("CreateDevice intercepted, running Ex validation...");

    if (!pPresentationParameters) {
        logger::error("CreateDevice failed: pPresentationParameters is null!");
        return D3DERR_INVALIDCALL;
    }

    //make a copy of the requested parameters
    D3DPRESENT_PARAMETERS d3dpp = *pPresentationParameters;

    //log what the game asked for
    logger::info("[REQ] Res:{}x{} BBFmt:{} BBCount:{} Win:{} Swap:{} Depth:{} MSAA:{} Q:{} Hz:{} Flags:{:#010x}",
            d3dpp.BackBufferWidth, d3dpp.BackBufferHeight,
            static_cast<int>(d3dpp.BackBufferFormat), d3dpp.BackBufferCount,
            d3dpp.Windowed, static_cast<int>(d3dpp.SwapEffect),
            static_cast<int>(d3dpp.AutoDepthStencilFormat),
            static_cast<int>(d3dpp.MultiSampleType), d3dpp.MultiSampleQuality,
            d3dpp.FullScreen_RefreshRateInHz, d3dpp.Flags);

    bool modified = false;

    //we sanitise stuf here so ex doesn't freak out

    //strip lockable backbuffer
    if (d3dpp.Flags & D3DPRESENTFLAG_LOCKABLE_BACKBUFFER) {
        d3dpp.Flags &= ~D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
        logger::warn("Stripped D3DPRESENTFLAG_LOCKABLE_BACKBUFFER");
        modified = true;
    }

    //orce discard swap effect, maybe test flipex?
    if (d3dpp.SwapEffect != D3DSWAPEFFECT_DISCARD && d3dpp.SwapEffect != D3DSWAPEFFECT_FLIPEX) {
        logger::warn("Forced SwapEffect from {} to D3DSWAPEFFECT_DISCARD", static_cast<int>(d3dpp.SwapEffect));
        d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
        modified = true;
    }

    //fix up fullscreen refresh rate, ex needs either 0 or display
    if (!d3dpp.Windowed && d3dpp.FullScreen_RefreshRateInHz != 0) {
        logger::warn("Forced FullScreen_RefreshRateInHz from {} to 0 (Adapter Default)", d3dpp.FullScreen_RefreshRateInHz);
        d3dpp.FullScreen_RefreshRateInHz = 0;
        modified = true;
    }

    //ensure at least 1 backbuffer
    if (d3dpp.BackBufferCount == 0) {
        logger::warn("Forced BackBufferCount from 0 to 1");
        d3dpp.BackBufferCount = 1;
        modified = true;
    }

    //log the final result
    if (modified) {
        logger::info("[MOD] Res:{}x{} BBFmt:{} BBCount:{} Win:{} Swap:{} Depth:{} MSAA:{} Q:{} Hz:{} Flags:{:#010x}",
            d3dpp.BackBufferWidth, d3dpp.BackBufferHeight,
            static_cast<int>(d3dpp.BackBufferFormat), d3dpp.BackBufferCount,
            d3dpp.Windowed, static_cast<int>(d3dpp.SwapEffect),
            static_cast<int>(d3dpp.AutoDepthStencilFormat),
            static_cast<int>(d3dpp.MultiSampleType), d3dpp.MultiSampleQuality,
            d3dpp.FullScreen_RefreshRateInHz, d3dpp.Flags);
    }

    IDirect3DDevice9Ex* realDeviceEx = nullptr;

    //construct the Ex specific display mode for fullscreen
    D3DDISPLAYMODEEX displayModeEx{};
    D3DDISPLAYMODEEX* pDisplayModeEx = nullptr;

    if (!d3dpp.Windowed)
    {
        displayModeEx.Size = sizeof(D3DDISPLAYMODEEX);
        displayModeEx.Width = d3dpp.BackBufferWidth;
        displayModeEx.Height = d3dpp.BackBufferHeight;
        displayModeEx.RefreshRate = d3dpp.FullScreen_RefreshRateInHz;
        displayModeEx.Format = d3dpp.BackBufferFormat;

        pDisplayModeEx = &displayModeEx;
        logger::info("Supplying D3DDISPLAYMODEEX struct for exclusive fullscreen");
    }

    //pass the sanitized parameters and the display mode to the WDDM driver
    HRESULT hr = m_real->CreateDeviceEx(
        Adapter,
        DevType,
        hFocusWindow,
        BehaviorFlags,
        &d3dpp,
        pDisplayModeEx,
        &realDeviceEx
    );

    if (SUCCEEDED(hr) && realDeviceEx) {
        logger::info("CreateDeviceEx succeeded — device: {:p}, wrapping", static_cast<void*>(realDeviceEx));

        //write our sanitised stuff to the pointer
        *pPresentationParameters = d3dpp;

        *ppReturnedDeviceInterface = new WrappedDevice9(realDeviceEx, this);
    } else {
        logger::error("CreateDeviceEx failed: HRESULT {:#010x}", static_cast<unsigned>(hr));
    }

    return hr;
}