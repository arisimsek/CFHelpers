#pragma once

#include "OverviewWindow.hpp"

#include <windows.h>

#include "Debug.h"
#include "Global.h"
#include "Utils.h"

#include "MainWindow.hpp"

OverviewWindow &OverviewWindow::New()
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

    auto &main_window = MainWindow::New();
    // get platform native handle
    auto hwnd = static_cast<HWND>(ImGui::GetWindowViewport()->PlatformHandleRaw);
    // always on top
    //::SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    // active window
    //::SetForegroundWindow(hwnd);
    //::SetActiveWindow(hwnd);

    if (_screen_srv)
    {

        auto &fast_mode_ocr_zone_1 = main_window.GetFastModeRect(MainWindow::RectAspect::LEFT_TOP);
        auto &fast_mode_ocr_zone_2 = main_window.GetFastModeRect(MainWindow::RectAspect::RIGHT_BOTTOM);

        ImGui::Image(_screen_srv, ScreenSize);
        if (ImGui::IsItemClicked() && main_window.SettingFastMode())
        {
            Debug::Print("Click");
            if (fast_mode_ocr_zone_1.x < 0)
            {
                GetCursorPos(&fast_mode_ocr_zone_1);
            }
            else if (fast_mode_ocr_zone_2.x < 0)
            {
                GetCursorPos(&fast_mode_ocr_zone_2);
            }
        }

        if (fast_mode_ocr_zone_1.x >= 0 && fast_mode_ocr_zone_2.x < 0)
        {
            POINT cursor_pos;
            GetCursorPos(&cursor_pos);

            const ImVec2 lt = {static_cast<float>(fast_mode_ocr_zone_1.x), static_cast<float>(fast_mode_ocr_zone_1.y)};
            const ImVec2 rb = {static_cast<float>(cursor_pos.x), static_cast<float>(cursor_pos.y)};
            ImGui::GetWindowDrawList()->AddRect(lt, rb, IM_COL32(0, 255, 0, 255));
        }
        else if (fast_mode_ocr_zone_1.x >= 0 && fast_mode_ocr_zone_2.x >= 0)
        {
            const ImVec2 lt = {static_cast<float>(fast_mode_ocr_zone_1.x), static_cast<float>(fast_mode_ocr_zone_1.y)};
            const ImVec2 rb = {static_cast<float>(fast_mode_ocr_zone_2.x), static_cast<float>(fast_mode_ocr_zone_2.y)};
            ImGui::GetWindowDrawList()->AddRect(lt, rb, IM_COL32(0, 255, 0, 255));
        }

        static const ImVec2 text_size = ImGui::CalcTextSize("屏幕预览（通过左键点击设置鼠标位置）");
        ImGui::SetCursorScreenPos({(ScreenSize.x / 2.f) - (text_size.x / 2), 30.f});
        ImGui::Text("屏幕预览（通过左键点击设置鼠标位置）");
    }
    else
    {
        static const ImVec2 text_size = ImGui::CalcTextSize("加载图片失败（点击关闭）");
        static const ImVec2 cursor_pos{(ScreenSize.x / 2.f) - (text_size.x / 2),
                                       (ScreenSize.y / 2.f) - (text_size.y / 2)};
        ImGui::SetCursorScreenPos(cursor_pos);
        ImGui::Text("加载图片失败（点击关闭）");
    }

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
    ImGui::PopFont();

    return true;
}