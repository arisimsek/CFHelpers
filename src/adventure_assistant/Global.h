#pragma once
#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include <tesseract/baseapi.h>

#include "Logger.hpp"
#include "VirtualInput.hpp"

namespace Global
{

// Data
constexpr auto ApplicationName = "探险模式自动插卡助手";
constexpr auto ApplicationNameW = L"探险模式自动插卡助手";
extern float MainScale;
extern HWND hwnd;

// Render data
extern ID3D11Device *pd3dDevice;
extern ID3D11DeviceContext *pd3dDeviceContext;
extern IDXGISwapChain *pSwapChain;
extern bool SwapChainOccluded;
extern UINT ResizeWidth;
extern UINT ResizeHeight;
extern ID3D11RenderTargetView *mainRenderTargetView;

namespace RenderHelper
{
extern void CreateRenderTarget();

extern bool CreateDeviceD3D(HWND hWnd);

extern void CleanupRenderTarget();

extern void CleanupDeviceD3D();
} // namespace RenderHelper

// Instance
extern VirtualInput& virtual_input;
extern Logger* logger;
extern tesseract::TessBaseAPI tess;

// Fonts
extern ImFont *font_segoeui;
extern ImFont *font_simhei;
extern ImFont *font_simhei_large;

#ifdef _DEBUG
extern bool show_demo_window;
extern bool show_debug_window;
extern bool show_debug_log_window;
extern bool show_style_editor_window;
extern bool show_about_window;
#endif

} // namespace Global
