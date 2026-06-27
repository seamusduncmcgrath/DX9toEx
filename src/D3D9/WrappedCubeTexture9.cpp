#include "src/D3D9/WrappedCubeTexture9.hpp"
#include "src/D3D9/WrappedSurface9.hpp"
#include "src/logger.h"

WrappedCubeTexture9::WrappedCubeTexture9(IDirect3DDevice9Ex* device, IDirect3DCubeTexture9* sysMemTex, IDirect3DCubeTexture9* defaultTex)
    : m_device(device), m_sysMemTex(sysMemTex), m_defaultTex(defaultTex)
{
    if (m_device) m_device->AddRef();
    logger::trace("WrappedCubeTexture9 created");
}

WrappedCubeTexture9::~WrappedCubeTexture9() {
    if (m_sysMemTex)  m_sysMemTex->Release();
    if (m_defaultTex) m_defaultTex->Release();
    if (m_device)     m_device->Release();
}

void WrappedCubeTexture9::SyncToVRAM() {
    if (m_defaultTex) {
        logger::trace("WrappedCubeTexture9: Syncing Cube Map to VRAM");
        m_device->UpdateTexture(m_sysMemTex, m_defaultTex);
        m_defaultTex->GenerateMipSubLevels();
    }
}

// ── IUnknown ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;
    if (riid == IID_IDirect3DCubeTexture9 || riid == IID_IDirect3DBaseTexture9 || riid == IID_IDirect3DResource9 || riid == IID_IUnknown) {
        AddRef();
        *ppvObj = this;
        return S_OK;
    }
    return m_sysMemTex->QueryInterface(riid, ppvObj);
}
ULONG STDMETHODCALLTYPE WrappedCubeTexture9::AddRef() { return ++m_refCount; }
ULONG STDMETHODCALLTYPE WrappedCubeTexture9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) delete this;
    return ref;
}

// ── Boilerplate Forwards ────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::GetDevice(IDirect3DDevice9** ppDevice) { return m_sysMemTex->GetDevice(ppDevice); }
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) { return m_sysMemTex->SetPrivateData(refguid, pData, SizeOfData, Flags); }
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) { return m_sysMemTex->GetPrivateData(refguid, pData, pSizeOfData); }
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::FreePrivateData(REFGUID refguid) { return m_sysMemTex->FreePrivateData(refguid); }
DWORD   STDMETHODCALLTYPE WrappedCubeTexture9::SetPriority(DWORD PriorityNew) { return m_sysMemTex->SetPriority(PriorityNew); }
DWORD   STDMETHODCALLTYPE WrappedCubeTexture9::GetPriority() { return m_sysMemTex->GetPriority(); }
void    STDMETHODCALLTYPE WrappedCubeTexture9::PreLoad() { m_sysMemTex->PreLoad(); }
D3DRESOURCETYPE STDMETHODCALLTYPE WrappedCubeTexture9::GetType() { return m_sysMemTex->GetType(); }
DWORD   STDMETHODCALLTYPE WrappedCubeTexture9::SetLOD(DWORD LODNew) { return m_sysMemTex->SetLOD(LODNew); }
DWORD   STDMETHODCALLTYPE WrappedCubeTexture9::GetLOD() { return m_sysMemTex->GetLOD(); }
DWORD   STDMETHODCALLTYPE WrappedCubeTexture9::GetLevelCount() { return m_sysMemTex->GetLevelCount(); }
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::SetAutoGenFilterType(D3DTEXTUREFILTERTYPE FilterType) { return m_sysMemTex->SetAutoGenFilterType(FilterType); }
D3DTEXTUREFILTERTYPE STDMETHODCALLTYPE WrappedCubeTexture9::GetAutoGenFilterType() { return m_sysMemTex->GetAutoGenFilterType(); }
void    STDMETHODCALLTYPE WrappedCubeTexture9::GenerateMipSubLevels() { m_sysMemTex->GenerateMipSubLevels(); if (m_defaultTex){m_defaultTex->GenerateMipSubLevels();}}
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::GetLevelDesc(UINT Level, D3DSURFACE_DESC* pDesc) { return m_sysMemTex->GetLevelDesc(Level, pDesc); }


//important intercepts
HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::GetCubeMapSurface(D3DCUBEMAP_FACES FaceType, UINT Level, IDirect3DSurface9** ppCubeMapSurface) {
    IDirect3DSurface9* sysSur = nullptr;
    IDirect3DSurface9* defSur = nullptr;

    HRESULT hr = m_sysMemTex->GetCubeMapSurface(FaceType, Level, &sysSur);
    if (FAILED(hr)) return hr;

    if (m_defaultTex) {
        m_defaultTex->GetCubeMapSurface(FaceType, Level, &defSur);
    }

    *ppCubeMapSurface = new WrappedSurface9(m_device, this, sysSur, defSur);
    return D3D_OK;
}

HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::LockRect(D3DCUBEMAP_FACES FaceType, UINT Level, D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags) {
    return m_sysMemTex->LockRect(FaceType, Level, pLockedRect, pRect, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::UnlockRect(D3DCUBEMAP_FACES FaceType, UINT Level) {
    HRESULT hr = m_sysMemTex->UnlockRect(FaceType, Level);
    if (SUCCEEDED(hr)) {
        if (Level > 0) {
            m_sysMemTex->AddDirtyRect(FaceType, nullptr);
        }
        SyncToVRAM();
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedCubeTexture9::AddDirtyRect(D3DCUBEMAP_FACES FaceType, const RECT* pDirtyRect) {
    HRESULT hr = m_sysMemTex->AddDirtyRect(FaceType, pDirtyRect);
    if (SUCCEEDED(hr)) {
        SyncToVRAM();
    }
    return hr;
}