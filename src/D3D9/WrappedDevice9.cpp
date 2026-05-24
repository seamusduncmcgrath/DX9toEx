#include "src/D3D9/WrappedDevice9.hpp"
#include "src/D3D9/WrappedD3D9.hpp"
#include "src/logger.h"
#include "src/D3D9/WrappedTexture9.hpp"
#include "src/D3D9/WrappedSurface9.hpp"
#include "src/D3D9/WrappedCubeTexture9.hpp"
#include "src/D3D9/WrappedVolumeTexture9.hpp"
#include "src/D3D9/WrappedVertexBuffer9.hpp"
#include "src/D3D9/WrappedIndexBuffer9.hpp"

//safely unwraps a surface. If it's ours, it extracts the VRAM surface.
//if it's a raw WDDM surface (like the backbuffer), it just returns it unharmed
inline IDirect3DSurface9 *UnwrapSurface(IDirect3DSurface9 *pSurface) {
    if (!pSurface) return nullptr;

    void *pWrapped = nullptr;
    if (SUCCEEDED(pSurface->QueryInterface(IID_WrappedSurface9, &pWrapped))) {
        auto *wrapped = static_cast<WrappedSurface9 *>(pWrapped);
        IDirect3DSurface9 *real = wrapped->GetReal();

        //QueryInterface increments the ref count, so we have to release it immediately
        wrapped->Release();

        return real;
    }

    //it failed the handshake, meaning it's already a raw WDDM surface
    return pSurface;
}

inline IDirect3DBaseTexture9 *UnwrapBaseTexture(IDirect3DBaseTexture9 *pTexture) {
    if (!pTexture) return nullptr;

    D3DRESOURCETYPE type = pTexture->GetType();

    if (type == D3DRTYPE_TEXTURE) {
        return static_cast<WrappedTexture9 *>(pTexture)->GetReal();
    } else if (type == D3DRTYPE_CUBETEXTURE) {
        return static_cast<WrappedCubeTexture9 *>(pTexture)->GetReal();
    } else if (type == D3DRTYPE_VOLUMETEXTURE) {
        return static_cast<WrappedVolumeTexture9 *>(pTexture)->GetReal();
    }

    //Fallback for an unknown texture type
    return pTexture;
}

WrappedDevice9::WrappedDevice9(IDirect3DDevice9Ex *real, WrappedD3D9 *parent)
    : m_real(real), m_parent(parent) {
    if (m_parent) m_parent->AddRef();

    logger::info("WrappedDevice9 created (real={:p}, parent={:p})",
            static_cast<void*>(real), static_cast<void*>(parent));
}

WrappedDevice9::~WrappedDevice9() {
    logger::info("WrappedDevice9 destroyed");
}


//  IUnknown
HRESULT STDMETHODCALLTYPE WrappedDevice9::QueryInterface(REFIID riid, void **ppvObj) {
    if (!ppvObj) return E_POINTER;

    if (riid == IID_IDirect3DDevice9 || riid == IID_IUnknown) {
        AddRef();
        *ppvObj = static_cast<IDirect3DDevice9 *>(this);
        return S_OK;
    }

    return m_real->QueryInterface(riid, ppvObj);
}

ULONG STDMETHODCALLTYPE WrappedDevice9::AddRef() {
    return ++m_refCount;
}

ULONG STDMETHODCALLTYPE WrappedDevice9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) {
        logger::debug("WrappedDevice9 ref count hit 0, releasing real device {:p}", static_cast<void*>(m_real));
        m_real->Release();

        if (m_parent) m_parent->Release();

        delete this;
    }
    return ref;
}


//these are just fowarded, I'll swap for ex behaviour later
HRESULT STDMETHODCALLTYPE WrappedDevice9::TestCooperativeLevel() {
    return m_real->TestCooperativeLevel();
}

//GetDirect3D must return our wrapper, not the real object
HRESULT STDMETHODCALLTYPE WrappedDevice9::GetDirect3D(IDirect3D9 **ppD3D9) {
    if (!ppD3D9) return D3DERR_INVALIDCALL;

    m_parent->AddRef();
    *ppD3D9 = static_cast<IDirect3D9 *>(m_parent);
    return D3D_OK;
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::Reset(D3DPRESENT_PARAMETERS *pPresentationParameters) {
    //add proper resetex stuff to this
    logger::info("Reset called");
    return m_real->Reset(pPresentationParameters);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::Present(
    const RECT *pSourceRect,
    const RECT *pDestRect,
    HWND hDestWindowOverride,
    const RGNDATA *pDirtyRegion) {
    return m_real->PresentEx(pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion, 0);
}


//pure fowards
UINT STDMETHODCALLTYPE WrappedDevice9::GetAvailableTextureMem() {
    logger::trace("GetAvailableTextureMem");
    return m_real->GetAvailableTextureMem();
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::EvictManagedResources() {
    logger::trace("EvictManagedResources");
    return m_real->EvictManagedResources();
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters) {
    logger::trace("GetCreationParameters");
    return m_real->GetCreationParameters(pParameters);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetDeviceCaps(D3DCAPS9 *pCaps)
{
    HRESULT hr = m_real->GetDeviceCaps(pCaps);

    if (SUCCEEDED(hr) && pCaps) {
        logger::info("GetDeviceCaps VertexShaderVersion={}.{} PixelShaderVersion={}.{} NumSimultaneousRTs={} MaxTextureHeight/Width={}x{}",
    D3DSHADER_VERSION_MAJOR(pCaps->VertexShaderVersion), D3DSHADER_VERSION_MINOR(pCaps->VertexShaderVersion),
    D3DSHADER_VERSION_MAJOR(pCaps->PixelShaderVersion), D3DSHADER_VERSION_MINOR(pCaps->PixelShaderVersion),
    pCaps->NumSimultaneousRTs, pCaps->MaxTextureWidth, pCaps->MaxTextureHeight);
    }
    else { logger::info("GetDeviceCaps failed 0x{:08X}", static_cast<uint32_t>(hr)); }

    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetDisplayMode(UINT iSwapChain, D3DDISPLAYMODE *pMode) { //TODO look into further
    auto pModeEx = new D3DDISPLAYMODEEX
    {
        sizeof(D3DDISPLAYMODEEX), pMode->Width, pMode->Height, pMode->RefreshRate, pMode->Format, D3DSCANLINEORDERING_PROGRESSIVE
    };
    auto displayModeReturn = m_real->GetDisplayModeEx(iSwapChain, pModeEx, nullptr);
    if (SUCCEEDED(displayModeReturn) && pModeEx) {
        logger::info("GetDisplayMode swapchain={} format={}", iSwapChain, static_cast<uint32_t>(pModeEx->Format));
    }
    delete pModeEx;
    return displayModeReturn;
}


// ── Cursor ──────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetCursorProperties(UINT XHotSpot, UINT YHotSpot,
                                                              IDirect3DSurface9 *pCursorBitmap) {
    return m_real->SetCursorProperties(XHotSpot, YHotSpot, pCursorBitmap);
}

void STDMETHODCALLTYPE WrappedDevice9::SetCursorPosition(int X, int Y, DWORD Flags) {
    m_real->SetCursorPosition(X, Y, Flags);
}

BOOL STDMETHODCALLTYPE WrappedDevice9::ShowCursor(BOOL bShow) {
    return m_real->ShowCursor(bShow);
}


// ── Swap Chain ──────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS *pPresentationParameters,
                                                                    IDirect3DSwapChain9 **ppSwapChain) {
    // TODO: Consider wrapping returned swap chain to intercept its Present
    return m_real->CreateAdditionalSwapChain(pPresentationParameters, ppSwapChain);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetSwapChain(UINT iSwapChain, IDirect3DSwapChain9 **ppSwapChain) {
    // TODO: Consider wrapping returned swap chain
    return m_real->GetSwapChain(iSwapChain, ppSwapChain);
}

UINT STDMETHODCALLTYPE WrappedDevice9::GetNumberOfSwapChains() {
    return m_real->GetNumberOfSwapChains();
}

// ── Back Buffer & Render Targets ────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::GetBackBuffer(UINT iSwapChain, UINT iBackBuffer, D3DBACKBUFFER_TYPE Type,
                                                        IDirect3DSurface9 **ppBackBuffer) {
    logger::trace("GetBackBuffer");
    return m_real->GetBackBuffer(iSwapChain, iBackBuffer, Type, ppBackBuffer);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetRasterStatus(UINT iSwapChain, D3DRASTER_STATUS *pRasterStatus) {
    return m_real->GetRasterStatus(iSwapChain, pRasterStatus);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetDialogBoxMode(BOOL bEnableDialogs) {
    return m_real->SetDialogBoxMode(bEnableDialogs);
}

void STDMETHODCALLTYPE WrappedDevice9::SetGammaRamp(UINT iSwapChain, DWORD Flags, const D3DGAMMARAMP *pRamp) {
    m_real->SetGammaRamp(iSwapChain, Flags, pRamp);
}

void STDMETHODCALLTYPE WrappedDevice9::GetGammaRamp(UINT iSwapChain, D3DGAMMARAMP *pRamp) {
    m_real->GetGammaRamp(iSwapChain, pRamp);
}

// ── Resource Creation ───────────────────────────────────────────────

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage,
                                                        D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture9 **ppTexture,
                                                        HANDLE *pSharedHandle) {
    if (Pool == D3DPOOL_MANAGED) {
        IDirect3DTexture9 *sysMemTex = nullptr;
        IDirect3DTexture9 *defaultTex = nullptr;

        //create the CPU ccessible system memory texture
        HRESULT hrSys = m_real->CreateTexture(Width, Height, Levels, Usage, Format, D3DPOOL_SYSTEMMEM, &sysMemTex,
                                              pSharedHandle);

        //create the GPU accessible default texture
        HRESULT hrDef = m_real->CreateTexture(Width, Height, Levels, Usage, Format, D3DPOOL_DEFAULT, &defaultTex,
                                              pSharedHandle);

        if (FAILED(hrSys) || FAILED(hrDef)) {
            if (sysMemTex) sysMemTex->Release();
            if (defaultTex) defaultTex->Release();
            return D3DERR_OUTOFVIDEOMEMORY; //standard fallback
        }

        //hand the game our wrapper instead of a real texture
        *ppTexture = new WrappedTexture9(m_real, sysMemTex, defaultTex);
        return D3D_OK;
    }

    //If its not managed, we still need to wrap it so SetTexture doesn't crash
    IDirect3DTexture9 *realTex = nullptr;
    HRESULT hr = m_real->CreateTexture(Width, Height, Levels, Usage, Format, Pool, &realTex, pSharedHandle);
    if (SUCCEEDED(hr)) {
        //pass nullptr for the default texture
        *ppTexture = new WrappedTexture9(m_real, realTex, nullptr);
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels,
                                                              DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                                              IDirect3DVolumeTexture9 **ppVolumeTexture,
                                                              HANDLE *pSharedHandle) {
    if (Pool == D3DPOOL_MANAGED) {
        IDirect3DVolumeTexture9 *sysMemTex = nullptr;
        IDirect3DVolumeTexture9 *defaultTex = nullptr;

        HRESULT hrSys = m_real->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, D3DPOOL_SYSTEMMEM,
                                                    &sysMemTex, pSharedHandle);
        HRESULT hrDef = m_real->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, D3DPOOL_DEFAULT,
                                                    &defaultTex, pSharedHandle);

        if (FAILED(hrSys) || FAILED(hrDef)) {
            if (sysMemTex) sysMemTex->Release();
            if (defaultTex) defaultTex->Release();
            return D3DERR_OUTOFVIDEOMEMORY;
        }

        *ppVolumeTexture = new WrappedVolumeTexture9(m_real, sysMemTex, defaultTex);
        return D3D_OK;
    }

    //standard wrap for non-managed volumes
    IDirect3DVolumeTexture9 *realTex = nullptr;
    HRESULT hr = m_real->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, Pool, &realTex,
                                             pSharedHandle);
    if (SUCCEEDED(hr)) {
        *ppVolumeTexture = new WrappedVolumeTexture9(m_real, realTex, nullptr);
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format,
                                                            D3DPOOL Pool, IDirect3DCubeTexture9 **ppCubeTexture,
                                                            HANDLE *pSharedHandle) {
    if (Pool == D3DPOOL_MANAGED) {
        IDirect3DCubeTexture9 *sysMemTex = nullptr;
        IDirect3DCubeTexture9 *defaultTex = nullptr;

        HRESULT hrSys = m_real->CreateCubeTexture(EdgeLength, Levels, Usage, Format, D3DPOOL_SYSTEMMEM, &sysMemTex,
                                                  pSharedHandle);
        HRESULT hrDef = m_real->CreateCubeTexture(EdgeLength, Levels, Usage, Format, D3DPOOL_DEFAULT, &defaultTex,
                                                  pSharedHandle);

        if (FAILED(hrSys) || FAILED(hrDef)) {
            if (sysMemTex) sysMemTex->Release();
            if (defaultTex) defaultTex->Release();
            return D3DERR_OUTOFVIDEOMEMORY;
        }

        *ppCubeTexture = new WrappedCubeTexture9(m_real, sysMemTex, defaultTex);
        return D3D_OK;
    }

    //standard wrap for non managed cubes
    IDirect3DCubeTexture9 *realTex = nullptr;
    HRESULT hr = m_real->CreateCubeTexture(EdgeLength, Levels, Usage, Format, Pool, &realTex, pSharedHandle);
    if (SUCCEEDED(hr)) {
        *ppCubeTexture = new WrappedCubeTexture9(m_real, realTex, nullptr);
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool,
                                                             IDirect3DVertexBuffer9 **ppVertexBuffer,
                                                             HANDLE *pSharedHandle) {
    if (Pool == D3DPOOL_MANAGED) {
        IDirect3DVertexBuffer9* sysMemBuf = nullptr;
        IDirect3DVertexBuffer9* defaultBuf = nullptr;

        HRESULT hrSys = m_real->CreateVertexBuffer(Length, Usage, FVF, D3DPOOL_SYSTEMMEM, &sysMemBuf, nullptr);
        HRESULT hrDef = m_real->CreateVertexBuffer(Length, Usage | D3DUSAGE_DYNAMIC, FVF, D3DPOOL_DEFAULT, &defaultBuf, nullptr);

        if (FAILED(hrSys) || FAILED(hrDef)) {
            if (sysMemBuf) sysMemBuf->Release();
            if (defaultBuf) defaultBuf->Release();
            return D3DERR_OUTOFVIDEOMEMORY;
        }

        *ppVertexBuffer = new WrappedVertexBuffer9(m_real, sysMemBuf, defaultBuf);
        return D3D_OK;
    }

    return m_real->CreateVertexBuffer(Length, Usage, FVF, Pool, ppVertexBuffer, pSharedHandle);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                                            IDirect3DIndexBuffer9 **ppIndexBuffer,
                                                            HANDLE *pSharedHandle) {
    if (Pool == D3DPOOL_MANAGED) {
        IDirect3DIndexBuffer9* sysMemBuf = nullptr;
        IDirect3DIndexBuffer9* defaultBuf = nullptr;

        HRESULT hrSys = m_real->CreateIndexBuffer(Length, Usage, Format, D3DPOOL_SYSTEMMEM, &sysMemBuf, nullptr);
        HRESULT hrDef = m_real->CreateIndexBuffer(Length, Usage | D3DUSAGE_DYNAMIC, Format, D3DPOOL_DEFAULT, &defaultBuf, nullptr);

        if (FAILED(hrSys) || FAILED(hrDef)) {
            if (sysMemBuf) sysMemBuf->Release();
            if (defaultBuf) defaultBuf->Release();
            return D3DERR_OUTOFVIDEOMEMORY;
        }

        *ppIndexBuffer = new WrappedIndexBuffer9(m_real, sysMemBuf, defaultBuf);
        return D3D_OK;
    }

    return m_real->CreateIndexBuffer(Length, Usage, Format, Pool, ppIndexBuffer, pSharedHandle);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format,
                                                             D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality,
                                                             BOOL Lockable, IDirect3DSurface9 **ppSurface,
                                                             HANDLE *pSharedHandle) {
    logger::trace("CreateRenderTarget {}x{} Format:{}", Width, Height, static_cast<int>(Format));
    return m_real->CreateRenderTarget(Width, Height, Format, MultiSample, MultisampleQuality, Lockable, ppSurface,
                                      pSharedHandle);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format,
                                                                    D3DMULTISAMPLE_TYPE MultiSample,
                                                                    DWORD MultisampleQuality, BOOL Discard,
                                                                    IDirect3DSurface9 **ppSurface,
                                                                    HANDLE *pSharedHandle) {
    logger::trace("CreateDepthStencilSurface {}x{} Format:{}", Width, Height, static_cast<int>(Format));
    return m_real->CreateDepthStencilSurface(Width, Height, Format, MultiSample, MultisampleQuality, Discard, ppSurface,
                                             pSharedHandle);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateOffscreenPlainSurface(UINT Width, UINT Height, D3DFORMAT Format,
                                                                      D3DPOOL Pool, IDirect3DSurface9 **ppSurface,
                                                                      HANDLE *pSharedHandle) {
    return m_real->CreateOffscreenPlainSurface(Width, Height, Format, Pool, ppSurface, pSharedHandle);
}


// ── Resource Operations ─────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::UpdateSurface(IDirect3DSurface9 *pSourceSurface, const RECT *pSourceRect,
                                                        IDirect3DSurface9 *pDestinationSurface,
                                                        const POINT *pDestPoint) {
    return m_real->UpdateSurface(UnwrapSurface(pSourceSurface), pSourceRect, UnwrapSurface(pDestinationSurface),
                                 pDestPoint);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::UpdateTexture(IDirect3DBaseTexture9* pSourceTexture, IDirect3DBaseTexture9* pDestinationTexture) {
    //unwrap both the staging texture (RAM) and the destination texture (VRAM)
    IDirect3DBaseTexture9* realSrc = UnwrapBaseTexture(pSourceTexture);
    IDirect3DBaseTexture9* realDest = UnwrapBaseTexture(pDestinationTexture);

    //feed the raw WDDM pointers to the driver so it can push the memory
    return m_real->UpdateTexture(realSrc, realDest);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetRenderTargetData(IDirect3DSurface9 *pRenderTarget,
                                                              IDirect3DSurface9 *pDestSurface) {
    return m_real->GetRenderTargetData(UnwrapSurface(pRenderTarget), UnwrapSurface(pDestSurface));
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetFrontBufferData(UINT iSwapChain, IDirect3DSurface9 *pDestSurface) {
    return m_real->GetFrontBufferData(iSwapChain, pDestSurface);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::StretchRect(IDirect3DSurface9 *pSourceSurface, const RECT *pSourceRect,
                                                      IDirect3DSurface9 *pDestSurface, const RECT *pDestRect,
                                                      D3DTEXTUREFILTERTYPE Filter) {
    return m_real->StretchRect(UnwrapSurface(pSourceSurface), pSourceRect, UnwrapSurface(pDestSurface), pDestRect,
                               Filter);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::ColorFill(IDirect3DSurface9 *pSurface, const RECT *pRect, D3DCOLOR color) {
    return m_real->ColorFill(UnwrapSurface(pSurface), pRect, color);
}


// ── Render Target / Depth Stencil ───────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9 *pRenderTarget) {
    return m_real->SetRenderTarget(RenderTargetIndex, UnwrapSurface(pRenderTarget));
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9 **ppRenderTarget) {
    logger::trace("GetRenderTarget");
    return m_real->GetRenderTarget(RenderTargetIndex, ppRenderTarget);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetDepthStencilSurface(IDirect3DSurface9 *pNewZStencil) {
    return m_real->SetDepthStencilSurface(UnwrapSurface(pNewZStencil));
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetDepthStencilSurface(IDirect3DSurface9 **ppZStencilSurface) {
    HRESULT hr = m_real->GetDepthStencilSurface(ppZStencilSurface);
    logger::trace("GetDepthStencilSurface → HR:{:#010x} surface:{:p}",
            static_cast<unsigned>(hr), ppZStencilSurface ? static_cast<void*>(*ppZStencilSurface) : nullptr);
    return hr;
}


// ── Scene ───────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::BeginScene() {
    logger::trace("BeginScene");
    return m_real->BeginScene();
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::EndScene() {
    logger::trace("EndScene");
    return m_real->EndScene();
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::Clear(DWORD Count, const D3DRECT *pRects, DWORD Flags, D3DCOLOR Color,
                                                float Z, DWORD Stencil) {
    logger::trace("Clear");
    return m_real->Clear(Count, pRects, Flags, Color, Z, Stencil);
}


// ── Transform / Viewport / Material ─────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetTransform(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix) {
    logger::trace("SetTransform");
    return m_real->SetTransform(State, pMatrix);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix) {
    return m_real->GetTransform(State, pMatrix);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::MultiplyTransform(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix) {
    return m_real->MultiplyTransform(State, pMatrix);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetViewport(const D3DVIEWPORT9 *pViewport) {
    logger::trace("SetViewport");
    return m_real->SetViewport(pViewport);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetViewport(D3DVIEWPORT9 *pViewport) {
    return m_real->GetViewport(pViewport);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetMaterial(const D3DMATERIAL9 *pMaterial) {
    return m_real->SetMaterial(pMaterial);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetMaterial(D3DMATERIAL9 *pMaterial) {
    return m_real->GetMaterial(pMaterial);
}


// ── Lighting ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetLight(DWORD Index, const D3DLIGHT9 *pLight) {
    return m_real->SetLight(Index, pLight);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetLight(DWORD Index, D3DLIGHT9 *pLight) {
    return m_real->GetLight(Index, pLight);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::LightEnable(DWORD Index, BOOL Enable) {
    return m_real->LightEnable(Index, Enable);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetLightEnable(DWORD Index, BOOL *pEnable) {
    return m_real->GetLightEnable(Index, pEnable);
}


// ── Clip Planes ─────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetClipPlane(DWORD Index, const float *pPlane) {
    return m_real->SetClipPlane(Index, pPlane);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetClipPlane(DWORD Index, float *pPlane) {
    return m_real->GetClipPlane(Index, pPlane);
}


// ── Render State ────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetRenderState(D3DRENDERSTATETYPE State, DWORD Value) {
    logger::trace("SetRenderState");
    return m_real->SetRenderState(State, Value);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetRenderState(D3DRENDERSTATETYPE State, DWORD *pValue) {
    return m_real->GetRenderState(State, pValue);
}


// ── State Blocks ────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateStateBlock(D3DSTATEBLOCKTYPE Type, IDirect3DStateBlock9 **ppSB) {
    return m_real->CreateStateBlock(Type, ppSB);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::BeginStateBlock() {
    return m_real->BeginStateBlock();
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::EndStateBlock(IDirect3DStateBlock9 **ppSB) {
    return m_real->EndStateBlock(ppSB);
}


// ── Clip Status ─────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetClipStatus(const D3DCLIPSTATUS9 *pClipStatus) {
    return m_real->SetClipStatus(pClipStatus);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetClipStatus(D3DCLIPSTATUS9 *pClipStatus) {
    return m_real->GetClipStatus(pClipStatus);
}


// ── Textures ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::GetTexture(DWORD Stage, IDirect3DBaseTexture9 **ppTexture) {
    return m_real->GetTexture(Stage, ppTexture);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetTexture(DWORD Stage, IDirect3DBaseTexture9 *pTexture) {
    IDirect3DBaseTexture9 *realTextureToBind = pTexture;

    if (pTexture) {
        //ask the resource what type it actually is
        D3DRESOURCETYPE type = pTexture->GetType();

        if (type == D3DRTYPE_TEXTURE) {
            //it's a standard texture
            auto *wrapped = static_cast<WrappedTexture9 *>(pTexture);
            realTextureToBind = wrapped->GetReal();
        } else if (type == D3DRTYPE_CUBETEXTURE) {
            //unwrap cube textures safely
            auto *wrapped = static_cast<WrappedCubeTexture9 *>(pTexture);
            realTextureToBind = wrapped->GetReal();
        } else if (type == D3DRTYPE_VOLUMETEXTURE) {
            auto *wrapped = static_cast<WrappedVolumeTexture9 *>(pTexture);
            realTextureToBind = wrapped->GetReal();
        }
    }
    return m_real->SetTexture(Stage, realTextureToBind);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type,
                                                               DWORD *pValue) {
    return m_real->GetTextureStageState(Stage, Type, pValue);
}

HRESULT STDMETHODCALLTYPE
WrappedDevice9::SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value) {
    return m_real->SetTextureStageState(Stage, Type, Value);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD *pValue) {
    return m_real->GetSamplerState(Sampler, Type, pValue);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value) {
    return m_real->SetSamplerState(Sampler, Type, Value);
}


// ── Validation / Palettes ───────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::ValidateDevice(DWORD *pNumPasses) {
    return m_real->ValidateDevice(pNumPasses);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetPaletteEntries(UINT PaletteNumber, const PALETTEENTRY *pEntries) {
    return m_real->SetPaletteEntries(PaletteNumber, pEntries);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY *pEntries) {
    return m_real->GetPaletteEntries(PaletteNumber, pEntries);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetCurrentTexturePalette(UINT PaletteNumber) {
    return m_real->SetCurrentTexturePalette(PaletteNumber);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetCurrentTexturePalette(UINT *pPaletteNumber) {
    return m_real->GetCurrentTexturePalette(pPaletteNumber);
}


// ── Scissor ─────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetScissorRect(const RECT *pRect) {
    return m_real->SetScissorRect(pRect);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetScissorRect(RECT *pRect) {
    return m_real->GetScissorRect(pRect);
}


// ── Software VP / N-Patches ─────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetSoftwareVertexProcessing(BOOL bSoftware) {
    return m_real->SetSoftwareVertexProcessing(bSoftware);
}

BOOL STDMETHODCALLTYPE WrappedDevice9::GetSoftwareVertexProcessing() {
    return m_real->GetSoftwareVertexProcessing();
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetNPatchMode(float nSegments) {
    return m_real->SetNPatchMode(nSegments);
}

float STDMETHODCALLTYPE WrappedDevice9::GetNPatchMode() {
    return m_real->GetNPatchMode();
}


// ── Drawing ─────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex,
                                                        UINT PrimitiveCount) {
    return m_real->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, INT BaseVertexIndex,
                                                               UINT MinVertexIndex, UINT NumVertices, UINT startIndex,
                                                               UINT primCount) {
    return m_real->DrawIndexedPrimitive(PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex,
                                        primCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount,
                                                          const void *pVertexStreamZeroData,
                                                          UINT VertexStreamZeroStride) {
    return m_real->DrawPrimitiveUP(PrimitiveType, PrimitiveCount, pVertexStreamZeroData, VertexStreamZeroStride);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex,
                                                                 UINT NumVertices, UINT PrimitiveCount,
                                                                 const void *pIndexData, D3DFORMAT IndexDataFormat,
                                                                 const void *pVertexStreamZeroData,
                                                                 UINT VertexStreamZeroStride) {
    return m_real->DrawIndexedPrimitiveUP(PrimitiveType, MinVertexIndex, NumVertices, PrimitiveCount, pIndexData,
                                          IndexDataFormat, pVertexStreamZeroData, VertexStreamZeroStride);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount,
                                                          IDirect3DVertexBuffer9 *pDestBuffer,
                                                          IDirect3DVertexDeclaration9 *pVertexDecl, DWORD Flags) {
    return m_real->ProcessVertices(SrcStartIndex, DestIndex, VertexCount, pDestBuffer, pVertexDecl, Flags);
}


// ── Vertex Declarations / FVF ───────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateVertexDeclaration(const D3DVERTEXELEMENT9 *pVertexElements,
                                                                  IDirect3DVertexDeclaration9 **ppDecl) {
    return m_real->CreateVertexDeclaration(pVertexElements, ppDecl);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetVertexDeclaration(IDirect3DVertexDeclaration9 *pDecl) {
    return m_real->SetVertexDeclaration(pDecl);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetVertexDeclaration(IDirect3DVertexDeclaration9 **ppDecl) {
    return m_real->GetVertexDeclaration(ppDecl);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetFVF(DWORD FVF) {
    return m_real->SetFVF(FVF);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetFVF(DWORD *pFVF) {
    return m_real->GetFVF(pFVF);
}


// ── Vertex Shaders ──────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE
WrappedDevice9::CreateVertexShader(const DWORD *pFunction, IDirect3DVertexShader9 **ppShader) {
    return m_real->CreateVertexShader(pFunction, ppShader);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetVertexShader(IDirect3DVertexShader9 *pShader) {
    return m_real->SetVertexShader(pShader);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetVertexShader(IDirect3DVertexShader9 **ppShader) {
    return m_real->GetVertexShader(ppShader);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetVertexShaderConstantF(UINT StartRegister, const float *pConstantData,
                                                                   UINT Vector4fCount) {
    return m_real->SetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetVertexShaderConstantF(UINT StartRegister, float *pConstantData,
                                                                   UINT Vector4fCount) {
    return m_real->GetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetVertexShaderConstantI(UINT StartRegister, const int *pConstantData,
                                                                   UINT Vector4iCount) {
    return m_real->SetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetVertexShaderConstantI(UINT StartRegister, int *pConstantData,
                                                                   UINT Vector4iCount) {
    return m_real->GetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetVertexShaderConstantB(UINT StartRegister, const BOOL *pConstantData,
                                                                   UINT BoolCount) {
    return m_real->SetVertexShaderConstantB(StartRegister, pConstantData, BoolCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetVertexShaderConstantB(UINT StartRegister, BOOL *pConstantData,
                                                                   UINT BoolCount) {
    return m_real->GetVertexShaderConstantB(StartRegister, pConstantData, BoolCount);
}


// ── Stream Sources ──────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9 *pStreamData,
                                                          UINT OffsetInBytes, UINT Stride) {
    IDirect3DVertexBuffer9 *realBufferToBind = pStreamData;

    if (pStreamData) {
        void *pWrapped = nullptr;
        if (SUCCEEDED(pStreamData->QueryInterface(IID_WrappedVertexBuffer9, &pWrapped))) {
            auto *wrapped = static_cast<WrappedVertexBuffer9 *>(pWrapped);
            realBufferToBind = wrapped->GetReal();
            wrapped->Release();
        }
    }

    return m_real->SetStreamSource(StreamNumber, realBufferToBind, OffsetInBytes, Stride);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9 **ppStreamData,
                                                          UINT *pOffsetInBytes, UINT *pStride) {
    return m_real->GetStreamSource(StreamNumber, ppStreamData, pOffsetInBytes, pStride);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetStreamSourceFreq(UINT StreamNumber, UINT Setting) {
    return m_real->SetStreamSourceFreq(StreamNumber, Setting);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetStreamSourceFreq(UINT StreamNumber, UINT *pSetting) {
    return m_real->GetStreamSourceFreq(StreamNumber, pSetting);
}


// ── Indices ─────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::SetIndices(IDirect3DIndexBuffer9 *pIndexData) {
    IDirect3DIndexBuffer9 *realBufferToBind = pIndexData;

    if (pIndexData) {
        void *pWrapped = nullptr;
        if (SUCCEEDED(pIndexData->QueryInterface(IID_WrappedIndexBuffer9, &pWrapped))) {
            auto *wrapped = static_cast<WrappedIndexBuffer9 *>(pWrapped);
            realBufferToBind = wrapped->GetReal();
            wrapped->Release();
        }
    }

    return m_real->SetIndices(realBufferToBind);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetIndices(IDirect3DIndexBuffer9 **ppIndexData) {
    return m_real->GetIndices(ppIndexData);
}


// ── Pixel Shaders ───────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::CreatePixelShader(const DWORD *pFunction, IDirect3DPixelShader9 **ppShader) {
    return m_real->CreatePixelShader(pFunction, ppShader);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetPixelShader(IDirect3DPixelShader9 *pShader) {
    return m_real->SetPixelShader(pShader);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetPixelShader(IDirect3DPixelShader9 **ppShader) {
    return m_real->GetPixelShader(ppShader);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetPixelShaderConstantF(UINT StartRegister, const float *pConstantData,
                                                                  UINT Vector4fCount) {
    return m_real->SetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetPixelShaderConstantF(UINT StartRegister, float *pConstantData,
                                                                  UINT Vector4fCount) {
    return m_real->GetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetPixelShaderConstantI(UINT StartRegister, const int *pConstantData,
                                                                  UINT Vector4iCount) {
    return m_real->SetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetPixelShaderConstantI(UINT StartRegister, int *pConstantData,
                                                                  UINT Vector4iCount) {
    return m_real->GetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::SetPixelShaderConstantB(UINT StartRegister, const BOOL *pConstantData,
                                                                  UINT BoolCount) {
    return m_real->SetPixelShaderConstantB(StartRegister, pConstantData, BoolCount);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::GetPixelShaderConstantB(UINT StartRegister, BOOL *pConstantData,
                                                                  UINT BoolCount) {
    return m_real->GetPixelShaderConstantB(StartRegister, pConstantData, BoolCount);
}


// ── Patches / Queries ───────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedDevice9::DrawRectPatch(UINT Handle, const float *pNumSegs,
                                                        const D3DRECTPATCH_INFO *pRectPatchInfo) {
    return m_real->DrawRectPatch(Handle, pNumSegs, pRectPatchInfo);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::DrawTriPatch(UINT Handle, const float *pNumSegs,
                                                       const D3DTRIPATCH_INFO *pTriPatchInfo) {
    return m_real->DrawTriPatch(Handle, pNumSegs, pTriPatchInfo);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::DeletePatch(UINT Handle) {
    return m_real->DeletePatch(Handle);
}

HRESULT STDMETHODCALLTYPE WrappedDevice9::CreateQuery(D3DQUERYTYPE Type, IDirect3DQuery9 **ppQuery) {
    return m_real->CreateQuery(Type, ppQuery);
}
