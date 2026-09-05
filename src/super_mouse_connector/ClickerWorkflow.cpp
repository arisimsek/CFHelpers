#include "ClickerWorkflow.hpp"

#include <algorithm>

#include "Logger.hpp"
#include "Utils.h"
#include "VirtualInput.hpp"

namespace SuperMouseConnector
{

namespace
{
bool SleepOrStop(const Runtime &runtime, const int milliseconds)
{
    return runtime.sleep_for(std::max(0, milliseconds));
}

int GetHoldTime(const ClickerSettings &settings)
{
    int hold_time = settings.mouse_button_hold_time;
    if (settings.is_mouse_button_hold_time_jittered)
    {
        hold_time += Utils::GetRandomInt(0, 3);
    }
    return std::max(0, hold_time);
}

int GetInterval(const ClickerSettings &settings)
{
    if (settings.is_mouse_click_interval_randomized)
    {
        auto min_interval = settings.mouse_click_interval_randomized_min;
        auto max_interval = settings.mouse_click_interval_randomized_max;
        if (min_interval > max_interval)
        {
            std::swap(min_interval, max_interval);
        }
        return std::max(0, Utils::GetRandomInt(min_interval, max_interval));
    }

    int interval = settings.mouse_click_interval;
    if (settings.is_mouse_click_interval_jittered)
    {
        interval += Utils::GetRandomInt(0, 50);
    }
    return std::max(0, interval);
}

} // namespace

void RunClickerWorkflow(const RunConfig &config, Services services, const Runtime &runtime)
{
    auto &logger = services.logger;
    auto &virtual_input = services.input;
    const auto &settings = config.settings;

    auto StopWithMessage = [&](const char *message) {
        runtime.stop();
        logger.Write(message);
    };

    logger.Empty();
    logger.Write("开始运行.");

    for (size_t i = 3; i > 0; --i)
    {
        logger.Write("{} 秒钟后开始...", i);
        if (!SleepOrStop(runtime, 1000))
        {
            StopWithMessage("停止运行.");
            return;
        }
    }

    const int VI_MOUSE_BUTTON_DOWN = settings.mouse_button;
    const int VI_MOUSE_BUTTON_UP = VI_MOUSE_BUTTON_DOWN << 1;

    while (runtime.is_running())
    {
        virtual_input.MouseButton(VI_MOUSE_BUTTON_DOWN);
        if (!SleepOrStop(runtime, GetHoldTime(settings)))
        {
            virtual_input.MouseButton(VI_MOUSE_BUTTON_UP);
            StopWithMessage("停止运行.");
            return;
        }

        virtual_input.MouseButton(VI_MOUSE_BUTTON_UP);
        if (!SleepOrStop(runtime, GetInterval(settings)))
        {
            StopWithMessage("停止运行.");
            return;
        }
    }

    StopWithMessage("停止运行.");
}

} // namespace SuperMouseConnector
