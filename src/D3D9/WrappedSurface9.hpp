#pragma once

#include <windows.h>
#include <d3d9.h>

inline constexpr GUID IID_WrappedSurface9 = { 0xfedcba98, 0x7654, 0x3210, { 0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef } };


class WrappedSurface9 final : public IDirect3DSurface9 {
public:
    WrappedSurface9(IDirect3DDevice9Ex* device, IDirect3DBaseTexture9* parent, IDirect3DSurface9* sysMemSur, IDirect3DSurface9* defaultSur);
    ~WrappedSurface9();

    IDirect3DSurface9* GetReal() const { return m_defaultSur ? m_defaultSur : m_sysMemSur; }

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

    // ── IDirect3DSurface9 ───────────────────────────────────────────
    HRESULT STDMETHODCALLTYPE GetContainer(REFIID riid, void** ppContainer) override;
    HRESULT STDMETHODCALLTYPE GetDesc(D3DSURFACE_DESC* pDesc) override;
    HRESULT STDMETHODCALLTYPE LockRect(D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE UnlockRect() override;
    HRESULT STDMETHODCALLTYPE GetDC(HDC* phdc) override;
    HRESULT STDMETHODCALLTYPE ReleaseDC(HDC hdc) override;

private:
    IDirect3DDevice9Ex* m_device;
    IDirect3DBaseTexture9* m_parent;
    IDirect3DSurface9* m_sysMemSur;
    IDirect3DSurface9* m_defaultSur;
    ULONG               m_refCount{1};
};