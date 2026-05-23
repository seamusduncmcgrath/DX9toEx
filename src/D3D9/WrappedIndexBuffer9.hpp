#pragma once

#include <windows.h>
#include <d3d9.h>

inline constexpr GUID IID_WrappedIndexBuffer9 = { 0x88888888, 0x9999, 0xaaaa, { 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x11, 0x22, 0x33 } };

class WrappedIndexBuffer9 final : public IDirect3DIndexBuffer9 {
public:
    WrappedIndexBuffer9(IDirect3DDevice9Ex* device, IDirect3DIndexBuffer9* sysMemBuffer, IDirect3DIndexBuffer9* defaultBuffer);
    ~WrappedIndexBuffer9();

    IDirect3DIndexBuffer9* GetReal() const { return m_defaultBuffer ? m_defaultBuffer : m_sysMemBuffer; }

    // ── IUnknown ────────────────────────────────────────────────────
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObj) override;
    ULONG   STDMETHODCALLTYPE AddRef() override;
    ULONG   STDMETHODCALLTYPE Release() override;

    // ── IDirect3DResource9 ──────────────────────────────────────────
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice9** ppDevice) override;
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) override;
    HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
    DWORD   STDMETHODCALLTYPE SetPriority(DWORD PriorityNew) override;
    DWORD   STDMETHODCALLTYPE GetPriority() override;
    void    STDMETHODCALLTYPE PreLoad() override;
    D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override;

    // ── IDirect3DIndexBuffer9 ──────────────────────────────────────
    HRESULT STDMETHODCALLTYPE Lock(UINT OffsetToLock, UINT SizeToLock, void** ppbData, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE Unlock() override;
    HRESULT STDMETHODCALLTYPE GetDesc(D3DINDEXBUFFER_DESC* pDesc) override;

private:
    IDirect3DDevice9Ex* m_device;
    IDirect3DIndexBuffer9* m_sysMemBuffer;
    IDirect3DIndexBuffer9* m_defaultBuffer;
    ULONG                    m_refCount{1};

    UINT m_lastOffset{0};
    UINT m_lastSize{0};
};