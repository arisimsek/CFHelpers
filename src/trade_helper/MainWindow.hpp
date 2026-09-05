#pragma once

#include <d3d11.h>
#include <imgui.h>

#include "NonCopyable.h"
#include "TradeSettings.hpp"

class MainWindow: public NonCopyable
{
  public:
    static MainWindow &GetInstance();

    explicit operator bool() const;
    [[nodiscard]] bool IsSettingPriceZone() const;
    [[nodiscard]] ImVec2 GetPriceZoneSize() const;
    [[nodiscard]] TradeHelper::RunConfig MakeRunConfig() const;

    bool Draw();

  private:
    MainWindow() = default;
    ~MainWindow();

    bool _show = true;
    ImGuiWindowFlags _wnd_flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                                  ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                  ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_MenuBar;
    TradeHelper::TradeSettings _settings{};

    bool _setting_price_zone = false;
    ID3D11ShaderResourceView *_price_zone_overview_srv = nullptr;
    long long _ocr_result = 0;
    bool _first_loop = true;
};
