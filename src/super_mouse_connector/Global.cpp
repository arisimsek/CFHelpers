#include "Global.h"

#include <filesystem>

namespace Global
{

// Data
float MainScale = 1.0f;
HWND hwnd = nullptr;
int HotkeyID = 1;

// Render data
ID3D11Device *pd3dDevice = nullptr;
ID3D11DeviceContext *pd3dDeviceContext = nullptr;
IDXGISwapChain *pSwapChain = nullptr;
bool SwapChainOccluded = false;
UINT ResizeWidth = 0;
UINT ResizeHeight = 0;
ID3D11RenderTargetView *mainRenderTargetView = nullptr;

namespace RenderHelper
{
void CreateRenderTarget()
{
    ID3D11Texture2D *pBackBuffer;
    pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &mainRenderTargetView);
    pBackBuffer->Release();
}

bool CreateDeviceD3D(HWND hWnd)
{
    // Setup swap chain
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    // createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
    D3D_FEATURE_LEVEL featureLevel;
    constexpr D3D_FEATURE_LEVEL featureLevelArray[2] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_0,
    };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
                                                featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &pSwapChain, &pd3dDevice,
                                                &featureLevel, &pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) // Try high-performance WARP software driver if hardware is not available.
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags,
                                            featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &pSwapChain, &pd3dDevice,
                                            &featureLevel, &pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupRenderTarget()
{
    if (mainRenderTargetView)
    {
        mainRenderTargetView->Release();
        mainRenderTargetView = nullptr;
    }
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (pSwapChain)
    {
        pSwapChain->Release();
        pSwapChain = nullptr;
    }
    if (pd3dDeviceContext)
    {
        pd3dDeviceContext->Release();
        pd3dDeviceContext = nullptr;
    }
    if (pd3dDevice)
    {
        pd3dDevice->Release();
        pd3dDevice = nullptr;
    }
}
} // namespace RenderHelper

// Instance
VirtualInput &virtual_input = VirtualInput::New();
Hotkey &hotkey_manager = Hotkey::New(hwnd, []() -> LRESULT {
    try
    {
        auto &worker = MyWorker::New();
        worker.IsRunning() ? worker.Stop() : worker.Start();
        return TRUE;
    }
    catch (const std::exception &e)
    {
        Debug::Print(e.what());
        return FALSE;
    }
});
MyWorker &worker = MyWorker::New();
Logger *logger = nullptr;

// Fonts
ImFont *font_segoeui = nullptr;
ImFont *font_simhei = nullptr;
ImFont *font_simhei_large = nullptr;

#ifdef _DEBUG
bool show_demo_window = false;
bool show_debug_window = false;
bool show_debug_log_window = false;
bool show_style_editor_window = false;
bool show_about_window = false;
#endif

} // namespace Global
