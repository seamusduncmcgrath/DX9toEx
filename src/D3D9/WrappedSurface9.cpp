#include "src/D3D9/WrappedSurface9.hpp"
#include "src/logger.h"
#include "src/D3D9/WrappedTexture9.hpp"
#include "src/D3D9/WrappedCubeTexture9.hpp"

WrappedSurface9::WrappedSurface9(IDirect3DDevice9Ex* device, IDirect3DBaseTexture9* parent, IDirect3DSurface9* sysMemSur, IDirect3DSurface9* defaultSur)
    : m_device(device), m_parent(parent), m_sysMemSur(sysMemSur), m_defaultSur(defaultSur)
{
    if (m_device) m_device->AddRef();
}

WrappedSurface9::~WrappedSurface9() {
    if (m_sysMemSur)  m_sysMemSur->Release();
    if (m_defaultSur) m_defaultSur->Release();
    if (m_device)     m_device->Release();
}

// ── IUnknown ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedSurface9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;

    //respond to our wrapper GUID
    if (riid == IID_WrappedSurface9 || riid == IID_IDirect3DSurface9 || riid == IID_IDirect3DResource9 || riid == IID_IUnknown)
    {
        AddRef();
        *ppvObj = this; //return the wrapper itself
        return S_OK;
    }

    return m_sysMemSur->QueryInterface(riid, ppvObj);
}

ULONG STDMETHODCALLTYPE WrappedSurface9::AddRef() { return ++m_refCount; }

ULONG STDMETHODCALLTYPE WrappedSurface9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) delete this;
    return ref;
}

// ── IDirect3DResource9, pure forwards ──────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedSurface9::GetDevice(IDirect3DDevice9** ppDevice) { return m_sysMemSur->GetDevice(ppDevice); }
HRESULT STDMETHODCALLTYPE WrappedSurface9::SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) { return m_sysMemSur->SetPrivateData(refguid, pData, SizeOfData, Flags); }
HRESULT STDMETHODCALLTYPE WrappedSurface9::GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) { return m_sysMemSur->GetPrivateData(refguid, pData, pSizeOfData); }
HRESULT STDMETHODCALLTYPE WrappedSurface9::FreePrivateData(REFGUID refguid) { return m_sysMemSur->FreePrivateData(refguid); }
DWORD   STDMETHODCALLTYPE WrappedSurface9::SetPriority(DWORD PriorityNew) { return m_sysMemSur->SetPriority(PriorityNew); }
DWORD   STDMETHODCALLTYPE WrappedSurface9::GetPriority() { return m_sysMemSur->GetPriority(); }
void    STDMETHODCALLTYPE WrappedSurface9::PreLoad() { m_sysMemSur->PreLoad(); }
D3DRESOURCETYPE STDMETHODCALLTYPE WrappedSurface9::GetType() { return m_sysMemSur->GetType(); }

// ── IDirect3DSurface9 ───────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedSurface9::GetContainer(REFIID riid, void** ppContainer) {
    if (!ppContainer) return E_POINTER;

    //have the parent handle the cast and COM AddRef itself
    if (m_parent)
    {
        return m_parent->QueryInterface(riid, ppContainer);
    }
    return m_sysMemSur->GetContainer(riid, ppContainer);
}

HRESULT STDMETHODCALLTYPE WrappedSurface9::GetDesc(D3DSURFACE_DESC* pDesc) {
    return m_sysMemSur->GetDesc(pDesc);
}

HRESULT STDMETHODCALLTYPE WrappedSurface9::LockRect(D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags) {
    //game locks the system memory surface to write the video frame
    return m_sysMemSur->LockRect(pLockedRect, pRect, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedSurface9::UnlockRect() {
    HRESULT hr = m_sysMemSur->UnlockRect();

    if (SUCCEEDED(hr)) {
        //If this surface is part of a texture, we use UpdateTexture on the parent
        if (m_parent) {
            D3DRESOURCETYPE type = m_parent->GetType();

            if (type == D3DRTYPE_TEXTURE) {
                static_cast<WrappedTexture9*>(m_parent)->SyncToVRAM();
            }
            else if (type == D3DRTYPE_CUBETEXTURE) {
                static_cast<WrappedCubeTexture9*>(m_parent)->SyncToVRAM();
            }
        }
        //If it has no parent, use UpdateSurface safely
        else if (m_defaultSur) {
            logger::trace("WrappedSurface9: Pushing surface with no parent to VRAM");
            m_device->UpdateSurface(m_sysMemSur, nullptr, m_defaultSur, nullptr);
        }
    }
    
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedSurface9::GetDC(HDC* phdc) {
    return m_sysMemSur->GetDC(phdc);
}

HRESULT STDMETHODCALLTYPE WrappedSurface9::ReleaseDC(HDC hdc) {
    return m_sysMemSur->ReleaseDC(hdc);
}