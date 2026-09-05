#pragma once

#include <windows.h>
#include <d3d11.h>
#include <imgui.h>

#include "VirtualInput.hpp"
#include "Hotkey.hpp"
#include "MyWorker.hpp"
#include "Logger.hpp"

namespace Global
{

// Data
constexpr auto ApplicationName = "超级连点器";
constexpr auto ApplicationNameW = L"超级连点器";
extern float MainScale;
extern HWND hwnd;
extern int HotkeyID;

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
extern Hotkey& hotkey_manager;
extern MyWorker& worker;
extern Logger *logger;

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
