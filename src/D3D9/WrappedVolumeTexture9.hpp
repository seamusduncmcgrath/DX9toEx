#pragma once

#include <windows.h>
#include <d3d9.h>

inline constexpr GUID IID_WrappedVolumeTexture9 = { 0x33333333, 0x4444, 0x5555, { 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd } };

class WrappedVolumeTexture9 final : public IDirect3DVolumeTexture9 {
public:
    WrappedVolumeTexture9(IDirect3DDevice9Ex* device, IDirect3DVolumeTexture9* sysMemTex, IDirect3DVolumeTexture9* defaultTex);
    ~WrappedVolumeTexture9();

    IDirect3DBaseTexture9* GetReal() const { return m_defaultTex ? m_defaultTex : m_sysMemTex; }
    
    void SyncToVRAM();

    // ── IUnknown ────────────────────────────────────────────────────
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObj) override;
    ULONG   STDMETHODCALLTYPE AddRef() override;
    ULONG   STDMETHODCALLTYPE Release() override;

    // ── IDirect3DResource9 / BaseTexture (Standard Forwards) ────────
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice9** ppDevice) override;
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID refguid, const void* pData, DWORD SizeOfData, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID refguid, void* pData, DWORD* pSizeOfData) override;
    HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID refguid) override;
    DWORD   STDMETHODCALLTYPE SetPriority(DWORD PriorityNew) override;
    DWORD   STDMETHODCALLTYPE GetPriority() override;
    void    STDMETHODCALLTYPE PreLoad() override;
    D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override;
    DWORD   STDMETHODCALLTYPE SetLOD(DWORD LODNew) override;
    DWORD   STDMETHODCALLTYPE GetLOD() override;
    DWORD   STDMETHODCALLTYPE GetLevelCount() override;
    HRESULT STDMETHODCALLTYPE SetAutoGenFilterType(D3DTEXTUREFILTERTYPE FilterType) override;
    D3DTEXTUREFILTERTYPE STDMETHODCALLTYPE GetAutoGenFilterType() override;
    void    STDMETHODCALLTYPE GenerateMipSubLevels() override;

    // ── IDirect3DVolumeTexture9 ─────────────────────────────────────
    HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT Level, D3DVOLUME_DESC* pDesc) override;
    HRESULT STDMETHODCALLTYPE GetVolumeLevel(UINT Level, IDirect3DVolume9** ppVolumeLevel) override;
    HRESULT STDMETHODCALLTYPE LockBox(UINT Level, D3DLOCKED_BOX* pLockedVolume, const D3DBOX* pBox, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE UnlockBox(UINT Level) override;
    HRESULT STDMETHODCALLTYPE AddDirtyBox(const D3DBOX* pDirtyBox) override;
private:
    IDirect3DDevice9Ex* m_device;
    IDirect3DVolumeTexture9* m_sysMemTex;   
    IDirect3DVolumeTexture9* m_defaultTex;  
    ULONG                     m_refCount{1};
};