#pragma once

#include "VirtualInput.hpp"

namespace SuperMouseConnector
{

struct ClickerSettings
{
    int mouse_button = VI_MOUSE_LEFT_DOWN;

    int mouse_button_hold_time = 6;
    bool is_mouse_button_hold_time_jittered = false;
    int mouse_click_interval = 100;
    bool is_mouse_click_interval_jittered = false;
    bool is_mouse_click_interval_randomized = false;
    int mouse_click_interval_randomized_min = 100;
    int mouse_click_interval_randomized_max = 200;
};

struct RunConfig
{
    ClickerSettings settings{};
};

} // namespace SuperMouseConnector
