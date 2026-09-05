#include "MainWindow.hpp"

#include "Debug.h"
#include "Global.h"
#include "MouseHook.h"

#include "MyWorker.hpp"
#include "OverviewWindow.hpp"

MainWindow &MainWindow::New()
{
    static MainWindow mw{};
    return mw;
}

void MainWindow::SetAlwaysOnTop(HWND win32_hwnd, HWND imgui_hwnd)
{
    SetWindowPos(win32_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    SetWindowPos(imgui_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

void MainWindow::UnsetAlwaysOnTop(HWND win32_hwnd, HWND imgui_hwnd)
{
    SetWindowPos(win32_hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    SetWindowPos(imgui_hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

MainWindow::operator bool() const
{
    return _show;
}

bool MainWindow::SettingFastMode() const
{
    return _setting_fast_mode;
}

AdventureAssistant::RunConfig MainWindow::MakeRunConfig() const
{
    return AdventureAssistant::RunConfig{_settings};
}

bool MainWindow::InGameFloatingWindowEnabled() const
{
    return _in_game_floating_window;
}

POINT &MainWindow::GetFastModeRect(MainWindow::RectAspect ra)
{
    switch (ra)
    {
    case MainWindow::RectAspect::LEFT_TOP:
        return _fast_mode_ocr_zone_1;
    case MainWindow::RectAspect::RIGHT_BOTTOM:
        return _fast_mode_ocr_zone_2;
    }

    return _fast_mode_ocr_zone_1;
}

bool MainWindow::Draw()
{
    ImGui::PushFont(Global::font_simhei);

    static auto &worker = MyWorker::GetInstance();
    static auto &overview_window = OverviewWindow::New();
    static const ImVec2 sc_center = {static_cast<float>(GetSystemMetrics(SM_CXSCREEN)) / 2.f,
                                     static_cast<float>(GetSystemMetrics(SM_CYSCREEN)) / 2.f};
    static constexpr ImVec2 half = {.5f, .5f};
    ImGui::SetNextWindowPos(sc_center, ImGuiCond_FirstUseEver, half);
    ImGui::Begin(Global::ApplicationName, &_show, _wnd_flags);

    auto hwnd = static_cast<HWND>(ImGui::GetWindowViewport()->PlatformHandleRaw);
    float width = 150.f * Global::MainScale;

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
            if (ImGui::MenuItem("始终置顶", nullptr, &_always_on_top, !_in_game_floating_window))
            {
                if (_always_on_top)
                {
                    SetAlwaysOnTop(Global::hwnd, hwnd);
                    SetAlwaysOnTop(Global::hwnd, hwnd);
                }
                else
                {
                    UnsetAlwaysOnTop(Global::hwnd, hwnd);
                    UnsetAlwaysOnTop(Global::hwnd, hwnd);
                }

                Global::logger->Write("置顶此窗口: {}", _always_on_top ? "已启用" : "已禁用");
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("设置"))
        {
            if (ImGui::MenuItem("使用爆裂技能", nullptr, &_settings.use_burst_skill))
            {
                Global::logger->Write("使用爆裂技能: {}", _settings.use_burst_skill ? "是" : "否");
            }

            // in game floating windows depend on the imgui window always being at the top
            // imgui windows depend on the win32 form always being at the top
            if (ImGui::MenuItem("游戏内悬浮窗", nullptr, &_in_game_floating_window))
            {
                if (_in_game_floating_window)
                {
                    // find game window
                    _game_hwnd = FindWindowW(nullptr, L"穿越火线");
                    if (_game_hwnd)
                    {
                        // set win32 form always on top
                        SetAlwaysOnTop(Global::hwnd, hwnd);
                        // set imgui window always on top
                        _always_on_top = true;
                    }
                    else
                    {
                        // disable in game floating window
                        _in_game_floating_window = false;
                        Global::logger->Write("请确认游戏是否已启动.");
                    }
                }
                else
                {
                    DWORD flags = NULL;
                    // close game window handle
                    if (GetHandleInformation(nullptr, &flags) == TRUE)
                    {
                        CloseHandle(_game_hwnd);
                    }
                    _game_hwnd = nullptr;
                    // keep imgui window always on top, do nothing...
                }

                Global::logger->Write("游戏内悬浮窗: {}", _in_game_floating_window ? "已启用" : "已禁用");
            }

            if (ImGui::MenuItem("蹭卡模式", nullptr, &_settings.no_summon))
            {
                Global::logger->Write("蹭卡模式: {}", _settings.no_summon ? "是" : "否");
            }

            if (ImGui::MenuItem("极速模式", nullptr, &_fast_mode))
            {
                Global::logger->Write("极速模式: {}", _fast_mode ? "是" : "否");
            }

            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

    {
        if (_fast_mode && !overview_window && _fast_mode_ocr_zone_1.x < 0)
        {
            _setting_fast_mode = true;
            // hide current window
            ShowWindow(hwnd, SW_HIDE);
            // show new screen capture
            overview_window.Show();
        }
        else if (_setting_fast_mode && _fast_mode_ocr_zone_1.x >= 0 && _fast_mode_ocr_zone_2.x >= 0)
        {
            _setting_fast_mode = false;

            // show current window
            ShowWindow(hwnd, SW_SHOW);
            // show new screen capture
            overview_window.Hide();
        }
    }

    ImGui::BeginDisabled(_settings.no_summon);
    ImGui::SeparatorText("鼠标位置");
    {
        static bool _update_boss_card_pos = false;
        if (ImGui::Button("设置BOSS卡位置", {width, 0}) && !worker.IsRunning() && !_update_boss_card_pos)
        {
            Debug::Print("Start to capture boss card position...");

            // hide current window
            ShowWindow(hwnd, SW_HIDE);
            // show new screen capture
            overview_window.Show();
            // mark to capture the next mouse click position
            _update_boss_card_pos = true;
            // detect next mouse click
            MouseHook::DetectNextClick();
        }

        // when successfully capturing mouse clicks...
        if (_update_boss_card_pos && MouseHook::DetectedClick())
        {
            Debug::Print("Boss card position captured.");

            // avoid multiple call
            _update_boss_card_pos = false;
            // close overview window
            overview_window.Hide();
            // show current window
            ShowWindow(hwnd, SW_SHOW);
            // update mouse position
            MouseHook::GetDetectedClickPosition(&_settings.boss_card_pos);
        }
        ImGui::SameLine();
        ImGui::Text("当前已设置为: (%ld, %ld)", _settings.boss_card_pos.x, _settings.boss_card_pos.y);
    }
    {
        static bool _update_summon_button_pos = false;
        if (ImGui::Button("设置召唤按钮位置", {width, 0}) && !worker.IsRunning() && !_update_summon_button_pos)
        {
            Debug::Print("Start to capture summon boss buttons position...");

            ShowWindow(hwnd, SW_HIDE);
            overview_window.Show();
            _update_summon_button_pos = true;
            MouseHook::DetectNextClick();
        }

        if (_update_summon_button_pos && MouseHook::DetectedClick())
        {
            Debug::Print("Summon boss buttons position captured.");

            _update_summon_button_pos = false;
            overview_window.Hide();
            ShowWindow(hwnd, SW_SHOW);
            MouseHook::GetDetectedClickPosition(&_settings.summon_button_pos);
        }

        ImGui::SameLine();
        ImGui::Text("当前已设置为: (%ld, %ld)", _settings.summon_button_pos.x, _settings.summon_button_pos.y);
    }
    ImGui::EndDisabled();

    ImGui::SeparatorText("延迟设置");
    {
        ImGui::SetNextItemWidth(width);
        ImGui::BeginDisabled(_settings.no_summon);
        ImGui::InputInt("召唤按钮点击间隔(ms)", &_settings.button_click_interval_ms);
        ImGui::EndDisabled();

        ImGui::SetNextItemWidth(width);
        ImGui::InputInt("召唤后等待时间(ms)", &_settings.after_summoning_wait_time_ms);

        ImGui::SetNextItemWidth(width);
        ImGui::InputInt("预计击杀时间(ms)", &_settings.estimated_kill_time_ms);

        ImGui::SetNextItemWidth(width);
        ImGui::InputInt("BOSS死亡冷却时间(ms)", &_settings.boss_death_cooldown_ms);
    }

    ImGui::SeparatorText("日志");
    if (ImGui::BeginListBox("##LOG", ImVec2(-FLT_MIN, 13 * ImGui::GetTextLineHeightWithSpacing())))
    {
        static int selected = 0;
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

    if (const ImVec2 btn_size = {ImGui::GetContentRegionAvail().x, ImGui::CalcTextSize("关闭").y * 3};
        ImGui::Button(worker.IsRunning() ? "关闭" : "开启", btn_size))
    {
        worker.IsRunning() ? worker.Stop() : worker.Start(MakeRunConfig());
    }

    ImGui::End();
    ImGui::PopFont();

    // in game floating window
    if (_in_game_floating_window && _game_hwnd)
    {
        ImVec2 floating_windos_pos;
        {
            RECT rect;
            GetClientRect(_game_hwnd, &rect);
            floating_windos_pos = {0, static_cast<float>(rect.bottom) / 2.f + 150.f};

            POINT pt{static_cast<long>(floating_windos_pos.x), static_cast<long>(floating_windos_pos.y)};
            ClientToScreen(_game_hwnd, &pt);
            floating_windos_pos.x = static_cast<float>(pt.x);
            floating_windos_pos.y = static_cast<float>(pt.y);
        }

        ImGui::PushFont(Global::font_simhei);
        ImGui::SetNextWindowPos(floating_windos_pos);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.f, 4.f));
        ImGui::Begin("##InGameFloatingWindow", &_in_game_floating_window,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiItemFlags_NoNav |
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDecoration |
                         ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar |
                         ImGuiWindowFlags_NoDocking);

        if (ImGui::Button(worker.IsRunning() ? " 关闭 " : " 开启 "))
        {
            worker.IsRunning() ? worker.Stop() : worker.Start(MakeRunConfig());
        }

        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopFont();
    }

    return true;
}
