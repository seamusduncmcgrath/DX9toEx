#pragma once

#include <windows.h>
#include <d3d9.h>

class WrappedVolumeTexture9;

inline constexpr GUID IID_WrappedVolume9 = { 0xabcdef01, 0x2345, 0x6789, { 0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef } };

class WrappedVolume9 final : public IDirect3DVolume9 {
public:
    WrappedVolume9(IDirect3DDevice9Ex* device, WrappedVolumeTexture9* parent, IDirect3DVolume9* sysMemVol, IDirect3DVolume9* defaultVol);
    ~WrappedVolume9();

    IDirect3DVolume9* GetReal() const { return m_defaultVol ? m_defaultVol : m_sysMemVol; }

    // ── IUnknown ────────────────────────────────────────────────────
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObj) override;
    ULONG   STDMETHODCALLTYPE AddRef() override;
    ULONG   STDMETHODCALLTYPE Release() override;

    // ── IDirect3DVolume9 ────────────────────────────────────────────
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice9** ppDevice) override;
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) override;
    HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
    HRESULT STDMETHODCALLTYPE GetContainer(REFIID riid, void** ppContainer) override;
    HRESULT STDMETHODCALLTYPE GetDesc(D3DVOLUME_DESC* pDesc) override;
    HRESULT STDMETHODCALLTYPE LockBox(D3DLOCKED_BOX* pLockedVolume, const D3DBOX* pBox, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE UnlockBox() override;

private:
    IDirect3DDevice9Ex* m_device;
    WrappedVolumeTexture9* m_parent;
    IDirect3DVolume9* m_sysMemVol;
    IDirect3DVolume9* m_defaultVol;
    ULONG                  m_refCount{1};
};