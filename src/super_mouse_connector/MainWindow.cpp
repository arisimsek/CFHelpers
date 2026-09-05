#include "MainWindow.hpp"

#include "Global.h"
#include "LowLevelMouseHook.hpp"

MainWindow &MainWindow::GetInstance()
{
    static MainWindow mw;
    return mw;
}

MainWindow::operator bool() const
{
    return _show;
}

SuperMouseConnector::RunConfig MainWindow::MakeRunConfig() const
{
    return SuperMouseConnector::RunConfig{_settings};
}

bool MainWindow::Draw()
{
    ImGui::PushFont(Global::font_simhei);

    static const ImVec2 sc_center = {static_cast<float>(GetSystemMetrics(SM_CXSCREEN)) / 2.f,
                                     static_cast<float>(GetSystemMetrics(SM_CYSCREEN)) / 2.f};
    static constexpr ImVec2 half = {.5f, .5f};
    ImGui::SetNextWindowPos(sc_center, ImGuiCond_FirstUseEver, half);
    ImGui::SetNextWindowSize({300.f, 0});
    ImGui::Begin(Global::ApplicationName, &_show, _wnd_flags);

    const ImGuiViewport *viewport = ImGui::GetWindowViewport();
    auto hwnd = static_cast<HWND>(viewport->PlatformHandleRaw);
    const ImVec2 wnd_center = viewport->GetCenter();

    if (!Global::worker.IsRunning())
    {
        Global::worker.SetRunConfig(MakeRunConfig());
    }

    // issues displaying task icons
    if (_first_loop)
    {
        _first_loop = false;
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
        SetForegroundWindow(hwnd);
        SetActiveWindow(hwnd);
    }

    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("首选项"))
        {
            if (ImGui::MenuItem("始终置顶", nullptr, &_always_on_top))
            {
                if (_always_on_top)
                {
                    SetWindowPos(Global::hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                }
                else
                {
                    SetWindowPos(Global::hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                    SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                }
            }

            if (ImGui::MenuItem("修改快捷键"))
                _mw_modify_hotkey = true;

            ImGui::EndMenu();
        }

#ifdef _DEBUG
        if (ImGui::BeginMenu("调试"))
        {
            ImGui::MenuItem("Demo", nullptr, &Global::show_demo_window);
            ImGui::MenuItem("Debug", nullptr, &Global::show_debug_window);
            ImGui::MenuItem("Debug Log", nullptr, &Global::show_debug_log_window);
            ImGui::MenuItem("Style Editor", nullptr, &Global::show_style_editor_window);
            ImGui::MenuItem("About", nullptr, &Global::show_about_window);
            ImGui::EndMenu();
        }
#endif

        if (ImGui::BeginMenu(" ", false))
        {
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu(Global::hotkey_manager.GetHotkeyNameText().c_str(), false))
        {
            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

    ImGui::SeparatorText("延迟设置");
    {
        float width = 150.f * Global::MainScale;

        ImGui::SetNextItemWidth(width);
        ImGui::InputInt("按下抬起", &_settings.mouse_button_hold_time);

        ImGui::SetNextItemWidth(width);
        ImGui::InputInt("单次点击", &_settings.mouse_click_interval);
    }

    ImGui::SeparatorText("连点按键");
    {
        ImGui::RadioButton("左键", &_settings.mouse_button, VI_MOUSE_LEFT_DOWN);
        ImGui::SameLine();
        ImGui::RadioButton("中键", &_settings.mouse_button, VI_MOUSE_MIDDLE_DOWN);
        ImGui::SameLine();
        ImGui::RadioButton("右键", &_settings.mouse_button, VI_MOUSE_RIGHT_DOWN);
    }

    ImGui::SeparatorText("反检测");
    {
        if (_settings.is_mouse_click_interval_randomized)
        {
            ImGui::Checkbox("完全随机的点击间隔", &_settings.is_mouse_click_interval_randomized);
            ImGui::Text("随机时间范围");
            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt("##mouse_click_interval_randomized_min", &_settings.mouse_click_interval_randomized_min);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt("##mouse_click_interval_randomized_max", &_settings.mouse_click_interval_randomized_max);
        }
        else
        {
            ImGui::Checkbox("按下与抬起抖动", &_settings.is_mouse_button_hold_time_jittered);
            ImGui::Checkbox("点击间隔抖动", &_settings.is_mouse_click_interval_jittered);
            ImGui::Checkbox("完全随机的点击间隔", &_settings.is_mouse_click_interval_randomized);
        }
    }

    ImGui::SeparatorText("消息");
    if (ImGui::BeginListBox("##LOG", ImVec2(-FLT_MIN, 8 * ImGui::GetTextLineHeightWithSpacing())))
    {
        static int selected = -1;
        const auto &msg = Global::logger->GetMessageList();
        for (int i = 0; i < msg.size(); ++i)
        {
            if (ImGui::Selectable(msg[i].c_str(), selected == i))
            {
                selected = i;
            }
        }

        // if the user scrolls the content, it will not scroll to the bottom by default
        if (ImGui::GetScrollMaxY() - ImGui::GetScrollY() < 10.0f)
        {
            ImGui::SetScrollHereY(1.0f);
        }

        ImGui::EndListBox();
    }

    // 修改快捷键
    {
        static int hotkey_type = static_cast<int>(Hotkey::Type::CombinationKey);
        static int mouse_button = static_cast<int>(Hotkey::MouseXButton::NIL);
        static bool use_ctrl = true;
        static bool use_alt = false;
        static bool use_shift = true;
        static size_t char_key = 20;
        static size_t fn_key = 0;

        if (_mw_modify_hotkey)
        {
            ImGui::OpenPopup("修改快捷键");
            _mw_modify_hotkey = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        if (ImGui::BeginPopupModal("修改快捷键", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
        {
            ImGui::SeparatorText("快捷键类型");

            ImGui::RadioButton("鼠标侧键", &hotkey_type, static_cast<int>(Hotkey::Type::MouseXButton));
            ImGui::SameLine();
            ImGui::RadioButton("组合键", &hotkey_type, static_cast<int>(Hotkey::Type::CombinationKey));
            ImGui::SameLine();
            ImGui::RadioButton("功能键", &hotkey_type, static_cast<int>(Hotkey::Type::FunctionKey));

            ImGui::SeparatorText("快捷键设置");

            switch (static_cast<Hotkey::Type>(hotkey_type))
            {
            case Hotkey::Type::MouseXButton: {
                ImGui::RadioButton("侧键1", &mouse_button, static_cast<int>(Hotkey::MouseXButton::SideKey1));
                ImGui::SameLine();
                ImGui::RadioButton("侧键2", &mouse_button, static_cast<int>(Hotkey::MouseXButton::SideKey2));
                break;
            }

            case Hotkey::Type::CombinationKey: {
                ImGui::Checkbox("Ctrl", &use_ctrl);
                ImGui::SameLine();
                ImGui::Checkbox("Alt", &use_alt);
                ImGui::SameLine();
                ImGui::Checkbox("Shift", &use_shift);

                ImGui::SameLine();
                if (ImGui::BeginCombo("##字符键列表", Hotkey::CharKeyList[char_key], ImGuiComboFlags_WidthFitPreview))
                {
                    for (size_t i = 0; i < 36; ++i)
                    {
                        bool is_selected = char_key == i;

                        if (ImGui::Selectable(Hotkey::CharKeyList[i], is_selected))
                            char_key = i;

                        if (is_selected)
                            ImGui::SetItemDefaultFocus();
                    }

                    ImGui::EndCombo();
                }

                break;
            }

            case Hotkey::Type::FunctionKey: {
                if (ImGui::BeginCombo("##功能键列表", Hotkey::FnKeyList[fn_key], ImGuiComboFlags_WidthFitPreview))
                {
                    for (size_t i = 0; i < 12; ++i)
                    {
                        bool is_selected = fn_key == i;

                        if (ImGui::Selectable(Hotkey::FnKeyList[i], is_selected))
                            fn_key = i;

                        if (is_selected)
                            ImGui::SetItemDefaultFocus();
                    }

                    ImGui::EndCombo();
                }

                break;
            }

            case Hotkey::Type::NIL:
            default:
                break;
            }

            ImGui::NewLine();

            if (ImGui::Button("应用"))
            {
                switch (static_cast<Hotkey::Type>(hotkey_type))
                {
                case Hotkey::Type::MouseXButton: {
                    Global::hotkey_manager.Reset();
                    LLMouseHook::InstallHook([](int nCode, WPARAM wParam, LPARAM lParam) -> LRESULT {
                        const auto *mouse_struct = reinterpret_cast<MSLLHOOKSTRUCT *>(lParam);
                        if (wParam == WM_XBUTTONUP)
                        {
                            if (HIWORD(mouse_struct->mouseData) == mouse_button)
                            {
                                using namespace Global;
                                worker.IsRunning() ? worker.Stop() : worker.Start();
                            }
                            return TRUE;
                        }

                        return FALSE;
                    });
                    break;
                }

                case Hotkey::Type::CombinationKey: {
                    if (!Global::hotkey_manager.SetCombinationKey(use_ctrl, use_alt, use_shift, char_key))
                    {
                        Debug::Print("[Hotkey::SetCombinationKey] Failed");
                        MessageBoxW(Global::hwnd, L"快捷键设置失败.", L"遇到错误",
                                    MB_ICONERROR | MB_SYSTEMMODAL | MB_OK);
                    }
                    break;
                }

                case Hotkey::Type::FunctionKey: {
                    if (!Global::hotkey_manager.SetFunctionKey(fn_key))
                    {
                        Debug::Print("[Hotkey::SetFunctionKey] Failed");
                        MessageBoxW(Global::hwnd, L"快捷键设置失败.", L"遇到错误",
                                    MB_ICONERROR | MB_SYSTEMMODAL | MB_OK);
                    }
                    break;
                }

                case Hotkey::Type::NIL:
                    break;
                }

                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("退出"))
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
    }

    ImGui::End();
    ImGui::PopFont();

    return true;
}
