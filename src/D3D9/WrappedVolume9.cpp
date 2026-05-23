#include "src/D3D9/WrappedVolume9.hpp"
#include "src/D3D9/WrappedVolumeTexture9.hpp"
#include "src/logger.h"

WrappedVolume9::WrappedVolume9(IDirect3DDevice9Ex* device, WrappedVolumeTexture9* parent, IDirect3DVolume9* sysMemVol, IDirect3DVolume9* defaultVol)
    : m_device(device), m_parent(parent), m_sysMemVol(sysMemVol), m_defaultVol(defaultVol)
{
    if (m_device) m_device->AddRef();
}

WrappedVolume9::~WrappedVolume9() {
    if (m_sysMemVol)  m_sysMemVol->Release();
    if (m_defaultVol) m_defaultVol->Release();
    if (m_device)     m_device->Release();
}

// ── IUnknown ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedVolume9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;
    if (riid == IID_WrappedVolume9 || riid == IID_IDirect3DVolume9 || riid == IID_IUnknown) {
        AddRef();
        *ppvObj = this;
        return S_OK;
    }
    return m_sysMemVol->QueryInterface(riid, ppvObj);
}
ULONG STDMETHODCALLTYPE WrappedVolume9::AddRef() { return ++m_refCount; }
ULONG STDMETHODCALLTYPE WrappedVolume9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) delete this;
    return ref;
}

// ── Boilerplate ─────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedVolume9::GetDevice(IDirect3DDevice9** ppDevice) { return m_sysMemVol->GetDevice(ppDevice); }
HRESULT STDMETHODCALLTYPE WrappedVolume9::SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) { return m_sysMemVol->SetPrivateData(refguid, pData, SizeOfData, Flags); }
HRESULT STDMETHODCALLTYPE WrappedVolume9::GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) { return m_sysMemVol->GetPrivateData(refguid, pData, pSizeOfData); }
HRESULT STDMETHODCALLTYPE WrappedVolume9::FreePrivateData(REFGUID refguid) { return m_sysMemVol->FreePrivateData(refguid); }
HRESULT STDMETHODCALLTYPE WrappedVolume9::GetDesc(D3DVOLUME_DESC* pDesc) { return m_sysMemVol->GetDesc(pDesc); }

HRESULT STDMETHODCALLTYPE WrappedVolume9::GetContainer(REFIID riid, void** ppContainer) {
    if (!ppContainer) return E_POINTER;
    if (m_parent) return m_parent->QueryInterface(riid, ppContainer);
    return m_sysMemVol->GetContainer(riid, ppContainer);
}

HRESULT STDMETHODCALLTYPE WrappedVolume9::LockBox(D3DLOCKED_BOX* pLockedVolume, const D3DBOX* pBox, DWORD Flags) {
    return m_sysMemVol->LockBox(pLockedVolume, pBox, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedVolume9::UnlockBox() {
    HRESULT hr = m_sysMemVol->UnlockBox();
    
    //if the game successfully wrote 3D data, trigger the parent to push it to VRAM
    if (SUCCEEDED(hr) && m_parent) {
        m_parent->SyncToVRAM(); 
    }
    
    return hr;
}