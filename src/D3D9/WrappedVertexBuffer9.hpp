#pragma once

#include <windows.h>
#include <d3d9.h>

inline constexpr GUID IID_WrappedVertexBuffer9 = { 0x44444444, 0x5555, 0x6666, { 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee } };

class WrappedVertexBuffer9 final : public IDirect3DVertexBuffer9 {
public:
    WrappedVertexBuffer9(IDirect3DDevice9Ex* device, IDirect3DVertexBuffer9* sysMemBuffer, IDirect3DVertexBuffer9* defaultBuffer);
    ~WrappedVertexBuffer9();

    IDirect3DVertexBuffer9* GetReal() const { return m_defaultBuffer ? m_defaultBuffer : m_sysMemBuffer; }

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

    // ── IDirect3DVertexBuffer9 ──────────────────────────────────────
    HRESULT STDMETHODCALLTYPE Lock(UINT OffsetToLock, UINT SizeToLock, void** ppbData, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE Unlock() override;
    HRESULT STDMETHODCALLTYPE GetDesc(D3DVERTEXBUFFER_DESC* pDesc) override;

private:
    IDirect3DDevice9Ex* m_device;
    IDirect3DVertexBuffer9* m_sysMemBuffer;
    IDirect3DVertexBuffer9* m_defaultBuffer;
    ULONG                    m_refCount{1};

    UINT m_lastOffset{0};
    UINT m_lastSize{0};
};