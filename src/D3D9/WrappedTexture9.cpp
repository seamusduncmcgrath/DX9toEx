#include "src/D3D9/WrappedTexture9.hpp"
#include "src/logger.h"
#include "src/D3D9/WrappedSurface9.hpp"

//i feel like rewriting this sometime, though it's pretty good

WrappedTexture9::WrappedTexture9(IDirect3DDevice9Ex* device, IDirect3DTexture9* sysMemTex, IDirect3DTexture9* defaultTex)
    : m_device(device), m_sysMemTex(sysMemTex), m_defaultTex(defaultTex)
{
    if (m_device) m_device->AddRef();

    logger::trace("WrappedTexture9 created (sysMem={:p}, default={:p})",
            static_cast<void*>(sysMemTex), static_cast<void*>(defaultTex));
}

WrappedTexture9::~WrappedTexture9() {
    if (m_sysMemTex)  m_sysMemTex->Release();
    if (m_defaultTex) m_defaultTex->Release();
    if (m_device)     m_device->Release();
    logger::trace("WrappedTexture9 destroyed");
}

void WrappedTexture9::SyncToVRAM() {
    if (m_defaultTex) {
        logger::trace("WrappedTexture9: Syncing 2D Texture to VRAM");
        m_device->UpdateTexture(m_sysMemTex, m_defaultTex);
        m_defaultTex->GenerateMipSubLevels();
    }
}

// ── IUnknown ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedTexture9::QueryInterface(REFIID riid, void** ppvObj)
{
    if (!ppvObj) return E_POINTER;
    if (riid == IID_WrappedTexture9 || riid == IID_IDirect3DTexture9 || riid == IID_IDirect3DBaseTexture9 || riid == IID_IDirect3DResource9 || riid == IID_IUnknown)
    {
        AddRef();
        *ppvObj = this;
        return S_OK;
    }
    return m_sysMemTex->QueryInterface(riid, ppvObj);
}

ULONG STDMETHODCALLTYPE WrappedTexture9::AddRef() {
    return ++m_refCount;
}

ULONG STDMETHODCALLTYPE WrappedTexture9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) {
        delete this;
    }
    return ref;
}


// ── IDirect3DResource9 ──────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedTexture9::GetDevice(IDirect3DDevice9** ppDevice) {
    //we return the real underlying device pointer
    //ideally we'd return our WrappedDevice9, but games rarely use this pointer
    return m_sysMemTex->GetDevice(ppDevice);
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) {
    return m_sysMemTex->SetPrivateData(refguid, pData, SizeOfData, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) {
    return m_sysMemTex->GetPrivateData(refguid, pData, pSizeOfData);
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::FreePrivateData(REFGUID refguid) {
    return m_sysMemTex->FreePrivateData(refguid);
}

DWORD STDMETHODCALLTYPE WrappedTexture9::SetPriority(DWORD PriorityNew) {
    return m_sysMemTex->SetPriority(PriorityNew);
}

DWORD STDMETHODCALLTYPE WrappedTexture9::GetPriority() {
    return m_sysMemTex->GetPriority();
}

void STDMETHODCALLTYPE WrappedTexture9::PreLoad() {
    m_sysMemTex->PreLoad();
}

D3DRESOURCETYPE STDMETHODCALLTYPE WrappedTexture9::GetType() {
    return m_sysMemTex->GetType();
}


// ── IDirect3DBaseTexture9 ───────────────────────────────────────────
DWORD STDMETHODCALLTYPE WrappedTexture9::SetLOD(DWORD LODNew) {
    return m_sysMemTex->SetLOD(LODNew);
}

DWORD STDMETHODCALLTYPE WrappedTexture9::GetLOD() {
    return m_sysMemTex->GetLOD();
}

DWORD STDMETHODCALLTYPE WrappedTexture9::GetLevelCount() {
    return m_sysMemTex->GetLevelCount();
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::SetAutoGenFilterType(D3DTEXTUREFILTERTYPE FilterType) {
    return m_sysMemTex->SetAutoGenFilterType(FilterType);
}

D3DTEXTUREFILTERTYPE STDMETHODCALLTYPE WrappedTexture9::GetAutoGenFilterType() {
    return m_sysMemTex->GetAutoGenFilterType();
}

void STDMETHODCALLTYPE WrappedTexture9::GenerateMipSubLevels() {
    m_sysMemTex->GenerateMipSubLevels();

    if (m_defaultTex) {
        m_defaultTex->GenerateMipSubLevels();
    }
}


// ── IDirect3DTexture9 ───────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedTexture9::GetLevelDesc(UINT Level, D3DSURFACE_DESC* pDesc) {
    return m_sysMemTex->GetLevelDesc(Level, pDesc);
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::GetSurfaceLevel(UINT Level, IDirect3DSurface9** ppSurfaceLevel) {
    IDirect3DSurface9* sysSur = nullptr;
    IDirect3DSurface9* defaultSur = nullptr;

    //get the CPU surface
    HRESULT hr = m_sysMemTex->GetSurfaceLevel(Level, &sysSur);
    if (FAILED(hr)) return hr;

    //get the GPU surface (if it exists)
    if (m_defaultTex) {
        m_defaultTex->GetSurfaceLevel(Level, &defaultSur);
    }

    //wrap them both
    *ppSurfaceLevel = new WrappedSurface9(m_device, this, sysSur, defaultSur);

    return D3D_OK;
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::LockRect(UINT Level, D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags) {
    //CPU always interacts with the system memory texture
    return m_sysMemTex->LockRect(Level, pLockedRect, pRect, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::UnlockRect(UINT Level) {
    HRESULT hr = m_sysMemTex->UnlockRect(Level);
    if (SUCCEEDED(hr)) {
        if (Level > 0) {
            m_sysMemTex->AddDirtyRect(nullptr);
        }
        SyncToVRAM();
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedTexture9::AddDirtyRect(const RECT* pDirtyRect) {
    HRESULT hr = m_sysMemTex->AddDirtyRect(pDirtyRect);
    if (SUCCEEDED(hr)) {
        SyncToVRAM();
    }
    return hr;
}