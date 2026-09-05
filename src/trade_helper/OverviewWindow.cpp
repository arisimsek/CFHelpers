#include "OverviewWindow.hpp"

#include "Debug.h"
#include "Global.h"
#include "Utils.h"

#include "MainWindow.hpp"

OverviewWindow &OverviewWindow::GetInstance()
{
    static OverviewWindow ow;
    return ow;
}

OverviewWindow::operator bool() const
{
    return _show;
}

void OverviewWindow::RefreshShaderResourceView()
{
    if (_screen_srv != nullptr)
    {
        _screen_srv->Release();
        _screen_srv = nullptr;
    }
    _screen_srv = Utils::GetScreenTexture(Global::pd3dDevice);
}

void OverviewWindow::Show()
{
    RefreshShaderResourceView();
    _show = true;

    Debug::Print("Show overview window.");
}

void OverviewWindow::Hide()
{
    if (_screen_srv != nullptr)
    {
        _screen_srv->Release();
        _screen_srv = nullptr;
    }
    _show = false;

    Debug::Print("Hide overview window.");
}

bool OverviewWindow::Draw()
{
    const ImVec2 ScreenSize = {static_cast<float>(GetSystemMetrics(SM_CXSCREEN)),
                               static_cast<float>(GetSystemMetrics(SM_CYSCREEN))};

    ImGui::PushFont(Global::font_simhei_large);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 5.f);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 1.0f, 0.0f, .5f));
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize(ScreenSize);
    ImGui::Begin("屏幕预览", &_show, _wnd_flags);

    const auto &main_window = MainWindow::GetInstance();
    // get platform native handle
    auto hwnd = static_cast<HWND>(ImGui::GetWindowViewport()->PlatformHandleRaw);
    // always on top
    ::SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    // active window
    ::SetForegroundWindow(hwnd);
    ::SetActiveWindow(hwnd);

    if (_screen_srv)
    {
        ImGui::Image(_screen_srv, ScreenSize);

        static const ImVec2 text_size = ImGui::CalcTextSize("屏幕预览窗口，通过单击选择所需位置：");
        ImGui::SetCursorScreenPos({(ScreenSize.x / 2.f) - (text_size.x / 2), 30.f});
        ImGui::Text("屏幕预览窗口，通过单击选择所需位置：");
    }
    else
    {
        static const ImVec2 text_size = ImGui::CalcTextSize("获取图片失败，请关闭；");
        static const ImVec2 cursor_pos{(ScreenSize.x / 2.f) - (text_size.x / 2),
                                       (ScreenSize.y / 2.f) - (text_size.y / 2)};
        ImGui::SetCursorScreenPos(cursor_pos);
        ImGui::Text("获取图片失败，请关闭；");
    }

    // if setting the OCR recognition area, a rectangular preview box should be drawn to assist the user
    if (main_window.IsSettingPriceZone())
    {
        POINT mouse_pos;
        GetCursorPos(&mouse_pos);
        const ImVec2 &price_zone = main_window.GetPriceZoneSize();
        const ImVec2 left_top = {static_cast<float>(mouse_pos.x) - 1.5f, static_cast<float>(mouse_pos.y) - 1.5f};
        const ImVec2 right_bottom = {static_cast<float>(mouse_pos.x) + price_zone.x + 1.5f,
                                     static_cast<float>(mouse_pos.y) + price_zone.y + 1.5f};
        ImGui::GetWindowDrawList()->AddRect(left_top, right_bottom, IM_COL32(0, 255, 0, 255));
    }
    // else if (MainWindow::Setting)

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
    ImGui::PopFont();

    return true;
}