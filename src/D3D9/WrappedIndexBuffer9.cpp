#include "src/D3D9/WrappedIndexBuffer9.hpp"
#include "src/logger.h"

//i feel like merging this and vertex buffers into one buffers file

WrappedIndexBuffer9::WrappedIndexBuffer9(IDirect3DDevice9Ex* device, IDirect3DIndexBuffer9* sysMemBuffer, IDirect3DIndexBuffer9* defaultBuffer)
    : m_device(device), m_sysMemBuffer(sysMemBuffer), m_defaultBuffer(defaultBuffer)
{
    if (m_device) m_device->AddRef();
}

WrappedIndexBuffer9::~WrappedIndexBuffer9() {
    if (m_sysMemBuffer)  m_sysMemBuffer->Release();
    if (m_defaultBuffer) m_defaultBuffer->Release();
    if (m_device)        m_device->Release();
}

// ── IUnknown ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;
    if (riid == IID_WrappedIndexBuffer9 || riid == IID_IDirect3DIndexBuffer9 || riid == IID_IDirect3DResource9 || riid == IID_IUnknown) {
        AddRef();
        *ppvObj = this;
        return S_OK;
    }
    return m_sysMemBuffer->QueryInterface(riid, ppvObj);
}
ULONG STDMETHODCALLTYPE WrappedIndexBuffer9::AddRef() { return ++m_refCount; }
ULONG STDMETHODCALLTYPE WrappedIndexBuffer9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) delete this;
    return ref;
}

// ── Boilerplate ─────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::GetDevice(IDirect3DDevice9** ppDevice) { return m_sysMemBuffer->GetDevice(ppDevice); }
HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) { return m_sysMemBuffer->SetPrivateData(refguid, pData, SizeOfData, Flags); }
HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) { return m_sysMemBuffer->GetPrivateData(refguid, pData, pSizeOfData); }
HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::FreePrivateData(REFGUID refguid) { return m_sysMemBuffer->FreePrivateData(refguid); }
DWORD   STDMETHODCALLTYPE WrappedIndexBuffer9::SetPriority(DWORD PriorityNew) { return m_sysMemBuffer->SetPriority(PriorityNew); }
DWORD   STDMETHODCALLTYPE WrappedIndexBuffer9::GetPriority() { return m_sysMemBuffer->GetPriority(); }
void    STDMETHODCALLTYPE WrappedIndexBuffer9::PreLoad() { m_sysMemBuffer->PreLoad(); }
D3DRESOURCETYPE STDMETHODCALLTYPE WrappedIndexBuffer9::GetType() { return m_sysMemBuffer->GetType(); }
HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::GetDesc(D3DINDEXBUFFER_DESC* pDesc) { return m_sysMemBuffer->GetDesc(pDesc); }


HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::Lock(UINT OffsetToLock, UINT SizeToLock, void** ppbData, DWORD Flags) {
    m_lastOffset = OffsetToLock;
    m_lastSize = SizeToLock;
    
    return m_sysMemBuffer->Lock(OffsetToLock, SizeToLock, ppbData, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedIndexBuffer9::Unlock() {
    HRESULT hr = m_sysMemBuffer->Unlock();

    if (SUCCEEDED(hr) && m_defaultBuffer) {
        void* pSrc = nullptr;
        void* pDest = nullptr;

        UINT copySize = m_lastSize;
        if (copySize == 0) {
            D3DINDEXBUFFER_DESC desc;
            m_sysMemBuffer->GetDesc(&desc);
            copySize = desc.Size;
        }

        if (SUCCEEDED(m_sysMemBuffer->Lock(m_lastOffset, copySize, &pSrc, D3DLOCK_READONLY))) {
            if (SUCCEEDED(m_defaultBuffer->Lock(m_lastOffset, copySize, &pDest, 0))) {
                
                memcpy(pDest, pSrc, copySize);
                
                m_defaultBuffer->Unlock();
            }
            m_sysMemBuffer->Unlock();
        }
    }

    return hr;
}