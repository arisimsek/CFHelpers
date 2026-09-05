#include "MainWindow.hpp"
#include "Global.h"
#include "MouseHook.h"
#include "Utils.h"

#include "OverviewWindow.hpp"

MainWindow &MainWindow::GetInstance()
{
    static MainWindow mw;
    return mw;
}

MainWindow::~MainWindow()
{
    if (_price_zone_overview_srv != nullptr)
    {
        _price_zone_overview_srv->Release();
        _price_zone_overview_srv = nullptr;
    }
}

MainWindow::operator bool() const
{
    return _show;
}

bool MainWindow::IsSettingPriceZone() const
{
    return _setting_price_zone;
}

ImVec2 MainWindow::GetPriceZoneSize() const
{
    return {static_cast<float>(_settings.price_zone.Width), static_cast<float>(_settings.price_zone.Height)};
}

TradeHelper::RunConfig MainWindow::MakeRunConfig() const
{
    return TradeHelper::RunConfig{_settings};
}

bool MainWindow::Draw()
{
    ImGui::PushFont(Global::font_simhei);

    static auto &overview_window = OverviewWindow::GetInstance();
    static const ImVec2 sc_center = {static_cast<float>(GetSystemMetrics(SM_CXSCREEN)) / 2.f,
                                     static_cast<float>(GetSystemMetrics(SM_CYSCREEN)) / 2.f};
    static constexpr ImVec2 half = {.5f, .5f};
    ImGui::SetNextWindowPos(sc_center, ImGuiCond_FirstUseEver, half);
    ImGui::Begin(Global::ApplicationName, &_show, _wnd_flags);

    const ImGuiViewport *viewport = ImGui::GetWindowViewport();
    const ImVec2 wnd_center = viewport->GetCenter();
    auto hwnd = static_cast<HWND>(viewport->PlatformHandleRaw);

    // issues displaying task icons
    if (_first_loop)
    {
        _first_loop = false;

        // always on top
        SetWindowPos(Global::hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        // focus window
        SetActiveWindow(hwnd);
    }

    float width = 190.f * Global::MainScale;

    static bool mw_update_ocr_zone = false;
    {
        if (mw_update_ocr_zone)
        {
            ImGui::OpenPopup("修改 OCR 识别区大小");
            mw_update_ocr_zone = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        static ImVec2 wnd_size = {300.f * Global::MainScale, 0};
        ImGui::SetNextWindowSize(wnd_size);
        if (ImGui::BeginPopupModal("修改 OCR 识别区大小", nullptr,
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::SetNextItemWidth(150.f);
            ImGui::InputInt("宽度", &_settings.price_zone.Width);

            ImGui::SetNextItemWidth(150.f);
            ImGui::InputInt("高度", &_settings.price_zone.Height);

            ImGui::NewLine();
            if (ImGui::Button(" 确定 "))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    static bool mw_delay_settings = false;
    {
        if (mw_delay_settings)
        {
            ImGui::OpenPopup("延时调整");
            mw_delay_settings = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        static ImVec2 wnd_size = {300.f * Global::MainScale, 0};
        ImGui::SetNextWindowSize(wnd_size);
        if (ImGui::BeginPopupModal("延时调整", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt2("左键按下抬起", _settings.delays.ButtonHold);
            ImGui::SetItemTooltip("调整鼠标左键按下的时间（保持默认即可）");

            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt2("条件不符时延迟", _settings.delays.ConditionsDoNotMatch);
            ImGui::SetItemTooltip("当识别价格失败/过于昂贵时，再次搜索的间隔。");

            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt2("等待搜索结果", _settings.delays.WaitSearchResult);
            ImGui::SetItemTooltip("点击搜索按钮后，搜索结果并不是瞬间出现的，所以需要设置一个延时。");

            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt2("等待购买对话框", _settings.delays.WaitPurchaseDialog);
            ImGui::SetItemTooltip("点击购买按钮后，购买对话框并不是瞬间出现的，所以需要设置一个延时。");

            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt2("打勾延迟", _settings.delays.Confirm);
            ImGui::SetItemTooltip(
                "打勾确认购买后，等待一会。\n\n注意：较小的值可能会导致鼠标点击信号被游戏的输入防抖机制过滤。");

            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt2("购买失败后确定按钮", _settings.delays.PurchaseFailedPromptButton);
            ImGui::SetItemTooltip("购买失败会弹提示框，所以需要设置一个延时，等待提示框弹出后点击确定按钮。\n\n注意：此"
                                  "选项非必要保持默认即可");

            ImGui::SetNextItemWidth(130.f);
            ImGui::InputInt2("完成购买后", _settings.delays.FinalSleep);
            ImGui::SetItemTooltip("购买完成后等待一会。\n\n注意：较小的值抢的更快，但风险也更高。");

            if (ImGui::Button(" 关闭 "))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    ImGui::BeginDisabled(Global::worker.IsRunning());

    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("首选项"))
        {
            static bool always_on_top = true;
            if (ImGui::MenuItem("始终置顶此窗口", nullptr, &always_on_top))
            {
                if (always_on_top)
                {
                    SetWindowPos(Global::hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                }
                else
                {
                    SetWindowPos(Global::hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                }
            }

            if (ImGui::MenuItem("调整OCR区域大小"))
            {
                mw_update_ocr_zone = true;
            }

            if (ImGui::MenuItem("调整延时"))
            {
                mw_delay_settings = true;
            }

            ImGui::MenuItem("完成后关机", nullptr, &_settings.shutdown_after_completion);

            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

    ImGui::SeparatorText("鼠标位置");
    {
        static bool set_search_button_pos = false;
        if (ImGui::Button("搜索按钮位置", {width, 0}) && !Global::worker.IsRunning() && !set_search_button_pos)
        {
            Debug::Print("Start to capture search button position...");

            // hide current window
            ShowWindow(hwnd, SW_HIDE);
            // show new screen capture
            overview_window.Show();
            // mark to capture the next mouse click position
            set_search_button_pos = true;
            // detect next mouse click
            MouseHook::DetectNextClick();
        }

        // when successfully capturing mouse clicks...
        if (set_search_button_pos && MouseHook::DetectedClick())
        {
            Debug::Print("Search button position captured.");

            // avoid multiple call
            set_search_button_pos = false;
            // close overview window
            overview_window.Hide();
            // show current window
            ShowWindow(hwnd, SW_SHOW);
            // update mouse position
            MouseHook::GetDetectedClickPosition(&_settings.positions.SearchButton);
        }
        ImGui::SameLine();
        ImGui::Text("(%ld, %ld)", _settings.positions.SearchButton.x, _settings.positions.SearchButton.y);
    }

    {
        if (ImGui::Button("设置 OCR 识别区域", {width, 0}) && !Global::worker.IsRunning() && !_setting_price_zone)
        {
            Debug::Print("Start to capture price zone position...");

            ShowWindow(hwnd, SW_HIDE);
            overview_window.Show();
            _setting_price_zone = true;
            MouseHook::DetectNextClick();
        }

        if (_setting_price_zone && MouseHook::DetectedClick())
        {
            Debug::Print("Price zone position captured.");

            _setting_price_zone = false;
            overview_window.Hide();
            ShowWindow(hwnd, SW_SHOW);
            MouseHook::GetDetectedClickPosition(&_settings.positions.OCRZoneLeftTop);

            if (_price_zone_overview_srv != nullptr)
            {
                _price_zone_overview_srv->Release();
                _price_zone_overview_srv = nullptr;
            }
            _price_zone_overview_srv =
                Utils::GetScreenTexture(Global::pd3dDevice, _settings.positions.OCRZoneLeftTop.x,
                                        _settings.positions.OCRZoneLeftTop.y, _settings.price_zone.Width,
                                        _settings.price_zone.Height);
            _ocr_result = Utils::RecognizeNumber(Global::tess, _settings.positions.OCRZoneLeftTop.x,
                                                 _settings.positions.OCRZoneLeftTop.y, _settings.price_zone.Width,
                                                 _settings.price_zone.Height);
        }

        ImGui::SameLine();
        ImGui::Text("(%ld, %ld)", _settings.positions.OCRZoneLeftTop.x, _settings.positions.OCRZoneLeftTop.y);
    }

    {
        static bool set_purchase_button_pos = false;
        if (ImGui::Button("设置购买按钮位置", {width, 0}) && !Global::worker.IsRunning() && !set_purchase_button_pos)
        {
            Debug::Print("Start to capture purchase button position...");

            ShowWindow(hwnd, SW_HIDE);
            overview_window.Show();
            set_purchase_button_pos = true;
            MouseHook::DetectNextClick();
        }

        if (set_purchase_button_pos && MouseHook::DetectedClick())
        {
            Debug::Print("Purchase button position captured.");

            set_purchase_button_pos = false;
            overview_window.Hide();
            ShowWindow(hwnd, SW_SHOW);
            MouseHook::GetDetectedClickPosition(&_settings.positions.PurchaseButton);
        }

        ImGui::SameLine();
        ImGui::Text("(%ld, %ld)", _settings.positions.PurchaseButton.x, _settings.positions.PurchaseButton.y);
    }

    {
        static bool set_confirm_checkbox_pos = false;
        if (ImGui::Button("复选框位置", {width, 0}) && !Global::worker.IsRunning() && !set_confirm_checkbox_pos)
        {
            Debug::Print("Start to capture confirm checkbox position...");

            ShowWindow(hwnd, SW_HIDE);
            overview_window.Show();
            set_confirm_checkbox_pos = true;
            MouseHook::DetectNextClick();
        }

        if (set_confirm_checkbox_pos && MouseHook::DetectedClick())
        {
            Debug::Print("Confirm checkbox position captured.");

            set_confirm_checkbox_pos = false;
            overview_window.Hide();
            ShowWindow(hwnd, SW_SHOW);
            MouseHook::GetDetectedClickPosition(&_settings.positions.ConfirmCheckBox);
        }

        ImGui::SameLine();
        ImGui::Text("(%ld, %ld)", _settings.positions.ConfirmCheckBox.x, _settings.positions.ConfirmCheckBox.y);
    }

    {
        static bool set_purchase_button_pos = false;
        if (ImGui::Button("最终购买按钮位置", {width, 0}) && !Global::worker.IsRunning() &&
            !set_purchase_button_pos)
        {
            Debug::Print("Start to capture finally purchase button position...");

            ShowWindow(hwnd, SW_HIDE);
            overview_window.Show();
            set_purchase_button_pos = true;
            MouseHook::DetectNextClick();
        }

        if (set_purchase_button_pos && MouseHook::DetectedClick())
        {
            Debug::Print("Finally purchase button position captured.");

            set_purchase_button_pos = false;
            overview_window.Hide();
            ShowWindow(hwnd, SW_SHOW);
            MouseHook::GetDetectedClickPosition(&_settings.positions.FinallyPurchaseButton);
        }

        ImGui::SameLine();
        ImGui::Text("(%ld, %ld)", _settings.positions.FinallyPurchaseButton.x,
                    _settings.positions.FinallyPurchaseButton.y);
    }

    {
        static bool set_purchase_failed_prompt_button_pos = false;
        if (ImGui::Button("失败提示按钮位置", {width, 0}) && !Global::worker.IsRunning() &&
            !set_purchase_failed_prompt_button_pos)
        {
            Debug::Print("Start to capture purchase failed button position...");

            ShowWindow(hwnd, SW_HIDE);
            overview_window.Show();
            set_purchase_failed_prompt_button_pos = true;
            MouseHook::DetectNextClick();
        }

        if (set_purchase_failed_prompt_button_pos && MouseHook::DetectedClick())
        {
            Debug::Print("Purchase failed prompt confirm button position captured.");

            set_purchase_failed_prompt_button_pos = false;
            overview_window.Hide();
            ShowWindow(hwnd, SW_SHOW);
            MouseHook::GetDetectedClickPosition(&_settings.positions.PurchaseFailedPromptButton);
        }

        ImGui::SameLine();
        ImGui::Text("(%ld, %ld)", _settings.positions.PurchaseFailedPromptButton.x,
                    _settings.positions.PurchaseFailedPromptButton.y);
    }

    ImGui::SeparatorText("OCR预览区");
    {
        ImGui::Text("区域：");
        ImGui::SameLine();
        if (_price_zone_overview_srv)
        {
            ImGui::Image(_price_zone_overview_srv, GetPriceZoneSize());
        }
        else
        {
            ImGui::Text("请设置识别区");
        }

        ImGui::SameLine();

        if (_ocr_result < 100)
        {
            ImGui::Text("识别失败");
        }
        else
        {
            ImGui::Text("结果：%lld", _ocr_result);
        }
    }

    ImGui::SeparatorText("设置价格与数量");
    {
        ImGui::SetNextItemWidth(width);
        ImGui::InputInt("购买数量", &_settings.total_purchase);
        ImGui::SetNextItemWidth(width);
        ImGui::InputInt("最高价格", &_settings.maximum_price);
    }

    ImGui::EndDisabled();

    ImGui::SeparatorText("日志");
    {
        if (ImGui::BeginListBox("##LOG", {-FLT_MIN, 7 * ImGui::GetTextLineHeightWithSpacing()}))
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
    }

    {
        const ImVec2 btn_size = {300.f * Global::MainScale, ImGui::CalcTextSize("停止").y * 3};
        if (Global::worker.IsRunning())
        {
            if (ImGui::Button("停止", btn_size))
            {
                Global::worker.Stop();
            }
        }
        else
        {
            if (ImGui::Button("开始", btn_size))
            {
                Global::worker.Start(MakeRunConfig());
            }
        }
    }

    ImGui::End();
    ImGui::PopFont();

    return true;
}
