#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <chrono>
#include <format>
#include <cassert>

#include <windows.h>
#include <windowsx.h>

#include <d3d11.h>
#include <tesseract/baseapi.h>

#include "Debug.h"
#include "Global.h"
#include "Logger.hpp"
#include "Utils.h"

#include "MainWindow.hpp"
#include "OverviewWindow.hpp"

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Win32 message handler
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SETTINGCHANGE:
        // dark mode adapt
        if (wcscmp(reinterpret_cast<const wchar_t *>(lParam), L"ImmersiveColorSet") == 0)
        {
            if (Utils::IsDarkModeEnabled())
            {
                Debug::Print("System is in dark mode, switching to dark theme...");
                ImGui::StyleColorsDark();
            }
            else
            {
                Debug::Print("System is in light mode, switching to light theme...");
                ImGui::StyleColorsLight();
            }
        }
        return 0;

    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        Global::ResizeWidth = static_cast<UINT>(LOWORD(lParam)); // Queue resize
        Global::ResizeHeight = static_cast<UINT>(HIWORD(lParam));
        return 0;

    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;

    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    default:
        return ::DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

int main(const int argc, char *argv[])
{
    // Make process DPI aware and obtain main monitor scale
    ImGui_ImplWin32_EnableDpiAwareness();
    Global::MainScale =
        ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));

    // Create application window
    const WNDCLASSEXW wc = {sizeof(wc),
                            CS_CLASSDC,
                            WndProc,
                            0L,
                            0L,
                            GetModuleHandle(nullptr),
                            nullptr,
                            nullptr,
                            nullptr,
                            nullptr,
                            Global::ApplicationNameW,
                            nullptr};
    ::RegisterClassExW(&wc);
    Global::hwnd = ::CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, Global::ApplicationNameW, WS_OVERLAPPEDWINDOW,
                                     0, 0, 300, 300, nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize Direct3D
    if (!Global::RenderHelper::CreateDeviceD3D(Global::hwnd))
    {
        Global::RenderHelper::CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show the window
    ::ShowWindow(Global::hwnd, SW_HIDE);
    ::UpdateWindow(Global::hwnd);

    try
    {
        // Initialize logger
        Global::logger = Logger::GetInstance();

        // Initialize tesseract
        if (Global::tess.Init("./tesseract_traineddata", "numbers", tesseract::OEM_LSTM_ONLY) != 0)
        {
            throw std::runtime_error("Failed to initialize tesseract.");
        }
    }
    catch (const std::exception &e)
    {
        ::MessageBoxA(Global::hwnd, e.what(), "Error", MB_OK);
        Debug::Print(e.what());
        Global::RenderHelper::CleanupDeviceD3D();
        ::DestroyWindow(Global::hwnd);
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return -1;
    }

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
    io.ConfigViewportsNoAutoMerge = true;
    io.ConfigDebugHighlightIdConflicts = false;

    // Setup Dear ImGui style
    Utils::IsDarkModeEnabled() ? ImGui::StyleColorsDark() : ImGui::StyleColorsLight();

    // Setup scaling
    ImGuiStyle &style = ImGui::GetStyle();
    style.ScaleAllSizes(Global::MainScale);
    style.FontScaleDpi = Global::MainScale;
    io.ConfigDpiScaleFonts = true;
    io.ConfigDpiScaleViewports = true;

    // When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular
    // ones.
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(Global::hwnd);
    ImGui_ImplDX11_Init(Global::pd3dDevice, Global::pd3dDeviceContext);

    // Load Fonts
    style.FontSizeBase = 18.0f;
    Global::font_segoeui = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\segoeui.ttf)");
    Global::font_simhei = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\simhei.ttf)", 16.0f);
    //Global::font_simhei_large = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\simhei.ttf)", 32.0f);
    if (Global::font_simhei == nullptr || Global::font_simhei_large == nullptr)
    {
        Global::font_simhei = io.Fonts->AddFontFromFileTTF(R"(./fonts/simhei.ttf)", 16.0f);
        Global::font_simhei_large = io.Fonts->AddFontFromFileTTF(R"(./fonts/simhei.ttf)", 32.0f);
    }
    assert(Global::font_simhei != nullptr);
    assert(Global::font_simhei_large != nullptr);

    // background color
    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

    // Windows
    MainWindow &main_window = MainWindow::GetInstance();
    OverviewWindow &overview_window = OverviewWindow::GetInstance();

    // Main loop
    bool done = false;
    while (!done)
    {
        // Poll and handle messages (inputs, window resize, etc.)
        // See the WndProc() function below for our to dispatch events to the Win32 backend.
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
            {
                done = true;
            }
        }

        if (done || !main_window)
        {
            break;
        }

        // Handle window being minimized or screen locked
        if (Global::SwapChainOccluded && Global::pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
        {
            ::Sleep(10);
            continue;
        }
        Global::SwapChainOccluded = false;

        // Handle window resize (we don't resize directly in the WM_SIZE handler)
        if (Global::ResizeWidth != 0 && Global::ResizeHeight != 0)
        {
            Global::RenderHelper::CleanupRenderTarget();
            Global::pSwapChain->ResizeBuffers(0, Global::ResizeWidth, Global::ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            Global::ResizeWidth = Global::ResizeHeight = 0;
            Global::RenderHelper::CreateRenderTarget();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        {
            // Main window
            if (main_window)
            {
                if (!main_window.Draw())
                {
                    done = true;
                }
            }

            // Overview window
            if (overview_window)
            {
                (void)overview_window.Draw();
            }

#ifdef _DEBUG

            // Demo window
            if (Global::show_demo_window)
            {
                ImGui::ShowDemoWindow();
            }

            // Debug window
            if (Global::show_debug_window)
            {
                ImGui::ShowMetricsWindow();
            }

            // Debug log window
            if (Global::show_debug_log_window)
            {
                ImGui::ShowDebugLogWindow();
            }

            // Style editor window
            if (Global::show_style_editor_window)
            {
                ImGui::ShowStyleEditor();
            }

            // Font selector window
            if (Global::show_about_window)
            {
                ImGui::ShowAboutWindow();
            }

#endif
        }

        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = {clear_color.x * clear_color.w, clear_color.y * clear_color.w,
                                                 clear_color.z * clear_color.w, clear_color.w};
        Global::pd3dDeviceContext->OMSetRenderTargets(1, &Global::mainRenderTargetView, nullptr);
        Global::pd3dDeviceContext->ClearRenderTargetView(Global::mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Update and Render additional Platform Windows
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }

        // Present
        HRESULT hr = Global::pSwapChain->Present(1, 0); // Present with vsync
        Global::SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    Global::tess.End();

    Global::RenderHelper::CleanupDeviceD3D();
    ::DestroyWindow(Global::hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}
