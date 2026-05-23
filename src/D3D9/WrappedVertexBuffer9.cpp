#include "src/D3D9/WrappedVertexBuffer9.hpp"
#include "src/logger.h"

WrappedVertexBuffer9::WrappedVertexBuffer9(IDirect3DDevice9Ex* device, IDirect3DVertexBuffer9* sysMemBuffer, IDirect3DVertexBuffer9* defaultBuffer)
    : m_device(device), m_sysMemBuffer(sysMemBuffer), m_defaultBuffer(defaultBuffer)
{
    if (m_device) m_device->AddRef();
}

WrappedVertexBuffer9::~WrappedVertexBuffer9() {
    if (m_sysMemBuffer)  m_sysMemBuffer->Release();
    if (m_defaultBuffer) m_defaultBuffer->Release();
    if (m_device)        m_device->Release();
}

// ── IUnknown ────────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;
    if (riid == IID_WrappedVertexBuffer9 || riid == IID_IDirect3DVertexBuffer9 || riid == IID_IDirect3DResource9 || riid == IID_IUnknown) {
        AddRef();
        *ppvObj = this;
        return S_OK;
    }
    return m_sysMemBuffer->QueryInterface(riid, ppvObj);
}
ULONG STDMETHODCALLTYPE WrappedVertexBuffer9::AddRef() { return ++m_refCount; }
ULONG STDMETHODCALLTYPE WrappedVertexBuffer9::Release() {
    ULONG ref = --m_refCount;
    if (ref == 0) delete this;
    return ref;
}

// ── Boilerplate ─────────────────────────────────────────────────────
HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::GetDevice(IDirect3DDevice9** ppDevice) { return m_sysMemBuffer->GetDevice(ppDevice); }
HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) { return m_sysMemBuffer->SetPrivateData(refguid, pData, SizeOfData, Flags); }
HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) { return m_sysMemBuffer->GetPrivateData(refguid, pData, pSizeOfData); }
HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::FreePrivateData(REFGUID refguid) { return m_sysMemBuffer->FreePrivateData(refguid); }
DWORD   STDMETHODCALLTYPE WrappedVertexBuffer9::SetPriority(DWORD PriorityNew) { return m_sysMemBuffer->SetPriority(PriorityNew); }
DWORD   STDMETHODCALLTYPE WrappedVertexBuffer9::GetPriority() { return m_sysMemBuffer->GetPriority(); }
void    STDMETHODCALLTYPE WrappedVertexBuffer9::PreLoad() { m_sysMemBuffer->PreLoad(); }
D3DRESOURCETYPE STDMETHODCALLTYPE WrappedVertexBuffer9::GetType() { return m_sysMemBuffer->GetType(); }
HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::GetDesc(D3DVERTEXBUFFER_DESC* pDesc) { return m_sysMemBuffer->GetDesc(pDesc); }


HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::Lock(UINT OffsetToLock, UINT SizeToLock, void** ppbData, DWORD Flags) {
    //cache the dimensions so we know exactly what to sync later
    m_lastOffset = OffsetToLock;
    m_lastSize = SizeToLock;
    
    //hand the CPU the safe system memory buffer
    return m_sysMemBuffer->Lock(OffsetToLock, SizeToLock, ppbData, Flags);
}

HRESULT STDMETHODCALLTYPE WrappedVertexBuffer9::Unlock() {
    //let the game finish writing to the RAM buffer
    HRESULT hr = m_sysMemBuffer->Unlock();

    //if it has a GPU twin, push the new vertices to vram
    if (SUCCEEDED(hr) && m_defaultBuffer) {
        void* pSrc = nullptr;
        void* pDest = nullptr;

        //determine actual copy size
        //if the game passed 0 it means entire buffer I think?
        UINT copySize = m_lastSize;
        if (copySize == 0) {
            D3DVERTEXBUFFER_DESC desc;
            m_sysMemBuffer->GetDesc(&desc);
            copySize = desc.Size;
        }

        //lock the RAM buffer (Read Only) and the VRAM buffer (Write)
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