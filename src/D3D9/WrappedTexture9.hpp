#pragma once
#include <windows.h>
#include <d3d9.h>

inline constexpr GUID IID_WrappedTexture9 = { 0x11111111, 0x2222, 0x3333, { 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb } };

class WrappedTexture9 final : public IDirect3DTexture9 {
public:
    WrappedTexture9(IDirect3DDevice9Ex* device, IDirect3DTexture9* sysMemTex, IDirect3DTexture9* defaultTex);
    ~WrappedTexture9();

    //used by SetTexture to unwrap and hand the correct texture to the GPU
    //if we have a default (VRAM) texture, return that. Otherwise, return the system/only texture
    IDirect3DBaseTexture9* GetReal() const { return m_defaultTex ? m_defaultTex : m_sysMemTex; }

    void SyncToVRAM();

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


    // ── IDirect3DBaseTexture9 ───────────────────────────────────────
    DWORD   STDMETHODCALLTYPE SetLOD(DWORD LODNew) override;
    DWORD   STDMETHODCALLTYPE GetLOD() override;
    DWORD   STDMETHODCALLTYPE GetLevelCount() override;
    HRESULT STDMETHODCALLTYPE SetAutoGenFilterType(D3DTEXTUREFILTERTYPE FilterType) override;
    D3DTEXTUREFILTERTYPE STDMETHODCALLTYPE GetAutoGenFilterType() override;
    void    STDMETHODCALLTYPE GenerateMipSubLevels() override;


    // ── IDirect3DTexture9 ───────────────────────────────────────────
    HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT Level, D3DSURFACE_DESC* pDesc) override;
    HRESULT STDMETHODCALLTYPE GetSurfaceLevel(UINT Level, IDirect3DSurface9** ppSurfaceLevel) override;
    HRESULT STDMETHODCALLTYPE LockRect(UINT Level, D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags) override;
    HRESULT STDMETHODCALLTYPE UnlockRect(UINT Level) override;
    HRESULT STDMETHODCALLTYPE AddDirtyRect(const RECT* pDirtyRect) override;

private:
    IDirect3DDevice9Ex* m_device;
    IDirect3DTexture9* m_sysMemTex;   //CPU accessible (or the only texture if not managed)
    IDirect3DTexture9* m_defaultTex;  //GPU accessible VRAM (nullptr if not managed)
    ULONG               m_refCount{1};
};