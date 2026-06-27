#include "src/D3D9/WrappedVolumeTexture9.hpp"
#include "src/D3D9/WrappedVolume9.hpp"
#include "src/logger.h"

WrappedVolumeTexture9::WrappedVolumeTexture9(IDirect3DDevice9Ex* device, IDirect3DVolumeTexture9* sysMemTex, IDirect3DVolumeTexture9* defaultTex)
    : m_device(device), m_sysMemTex(sysMemTex), m_defaultTex(defaultTex)
{
    if (m_device) m_device->AddRef();
    logger::trace<>("WrappedVolumeTexture9 created");
}

WrappedVolumeTexture9::~WrappedVolumeTexture9() {
    if (m_sysMemTex)  m_sysMemTex->Release();
    if (m_defaultTex) m_defaultTex->Release();
    if (m_device)     m_device->Release();
}

void WrappedVolumeTexture9::SyncToVRAM() {
    if (m_defaultTex) {
        logger::trace<>("WrappedVolumeTexture9: Syncing 3D Volume to VRAM");
        m_device->UpdateTexture(m_sysMemTex, m_defaultTex);
        m_defaultTex->GenerateMipSubLevels();
    }
}

// ── IUnknown ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;
    if (riid == IID_IDirect3DVolumeTexture9 || riid == IID_IDirect3DBaseTexture9 || riid == IID_IDirect3DResource9 || riid == IID_IUnknown) {
        AddRef();
        *ppvObj = this;
        return S_OK;
    }
    return m_sysMemTex->QueryInterface(riid, ppvObj);
}
ULONG STDMETHODCALLTYPE WrappedVolumeTexture9::AddRef() { return ++m_refCount; }
ULONG STDMETHODCALLTYPE WrappedVolumeTexture9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) delete this;
    return ref;
}

// ── Boilerplate Forwards ────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::GetDevice(IDirect3DDevice9** ppDevice) { return m_sysMemTex->GetDevice(ppDevice); }
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) { return m_sysMemTex->SetPrivateData(refguid, pData, SizeOfData, Flags); }
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) { return m_sysMemTex->GetPrivateData(refguid, pData, pSizeOfData); }
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::FreePrivateData(REFGUID refguid) { return m_sysMemTex->FreePrivateData(refguid); }
DWORD   STDMETHODCALLTYPE WrappedVolumeTexture9::SetPriority(DWORD PriorityNew) { return m_sysMemTex->SetPriority(PriorityNew); }
DWORD   STDMETHODCALLTYPE WrappedVolumeTexture9::GetPriority() { return m_sysMemTex->GetPriority(); }
void    STDMETHODCALLTYPE WrappedVolumeTexture9::PreLoad() { m_sysMemTex->PreLoad(); }
D3DRESOURCETYPE STDMETHODCALLTYPE WrappedVolumeTexture9::GetType() { return m_sysMemTex->GetType(); }
DWORD   STDMETHODCALLTYPE WrappedVolumeTexture9::SetLOD(DWORD LODNew) { return m_sysMemTex->SetLOD(LODNew); }
DWORD   STDMETHODCALLTYPE WrappedVolumeTexture9::GetLOD() { return m_sysMemTex->GetLOD(); }
DWORD   STDMETHODCALLTYPE WrappedVolumeTexture9::GetLevelCount() { return m_sysMemTex->GetLevelCount(); }
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::SetAutoGenFilterType(D3DTEXTUREFILTERTYPE FilterType) { return m_sysMemTex->SetAutoGenFilterType(FilterType); }
D3DTEXTUREFILTERTYPE STDMETHODCALLTYPE WrappedVolumeTexture9::GetAutoGenFilterType() { return m_sysMemTex->GetAutoGenFilterType(); }
void    STDMETHODCALLTYPE WrappedVolumeTexture9::GenerateMipSubLevels()
{
    m_sysMemTex->GenerateMipSubLevels();
    if (m_defaultTex) {
        m_defaultTex->GenerateMipSubLevels();
    }
}
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::GetLevelDesc(UINT Level, D3DVOLUME_DESC* pDesc) { return m_sysMemTex->GetLevelDesc(Level, pDesc); }
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::AddDirtyBox(const D3DBOX* pDirtyBox) {
    HRESULT hr = m_sysMemTex->AddDirtyBox(pDirtyBox);
    if (SUCCEEDED(hr)) {
        SyncToVRAM();
    }
    return hr;
}
HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::GetVolumeLevel(UINT Level, IDirect3DVolume9** ppVolumeLevel) {
    IDirect3DVolume9* sysVol = nullptr;
    IDirect3DVolume9* defVol = nullptr;

    HRESULT hr = m_sysMemTex->GetVolumeLevel(Level, &sysVol);
    if (FAILED(hr)) return hr;

    if (m_defaultTex) {
        m_defaultTex->GetVolumeLevel(Level, &defVol);
    }

    //wrap the 3D grid and pass this as the parent
    *ppVolumeLevel = new WrappedVolume9(m_device, this, sysVol, defVol);
    return D3D_OK;
}

HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::LockBox(UINT Level, D3DLOCKED_BOX* pLockedVolume, const D3DBOX* pBox, DWORD Flags) {
    return m_sysMemTex->LockBox(Level, pLockedVolume, pBox, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedVolumeTexture9::UnlockBox(UINT Level) {
    HRESULT hr = m_sysMemTex->UnlockBox(Level);
    if (SUCCEEDED(hr)) {
        if (Level > 0) {
            m_sysMemTex->AddDirtyBox(nullptr);
        }
        SyncToVRAM();
    }
    return hr;
}