#include "TradeWorkflow.hpp"

#include <algorithm>
#include <cstdlib>

#include <windows.h>

#include <tesseract/baseapi.h>

#include "Logger.hpp"
#include "Utils.h"
#include "VirtualInput.hpp"

namespace TradeHelper
{

namespace
{
bool SleepOrStop(const Runtime &runtime, const int milliseconds)
{
    return runtime.sleep_for(std::max(0, milliseconds));
}

bool ClickMouseButton(VirtualInput &virtual_input, const Runtime &runtime, const POINT &pos, const int hold_time)
{
    virtual_input.MouseMove(pos.x, pos.y);
    virtual_input.MouseButton(VI_MOUSE_LEFT_DOWN);
    const bool completed = SleepOrStop(runtime, hold_time);
    virtual_input.MouseButton(VI_MOUSE_LEFT_UP);
    return completed;
}

} // namespace

void RunTradeWorkflow(const RunConfig &config, Services services, const Runtime &runtime)
{
    auto &logger = services.logger;
    auto &virtual_input = services.input;
    auto &tess = services.tess;
    const auto &settings = config.settings;
    const auto &POS = settings.positions;
    const auto &DELAYS = settings.delays;
    const auto &PRICE_ZONE_SIZE = settings.price_zone;
    int Purchased = 0;

    auto GetDelayMS = [](const int range[2]) -> int { return Utils::GetRandomInt(range[0], range[1]); };
    auto StopWithMessage = [&](const char *message) {
        runtime.stop();
        logger.Write(message);
    };

    logger.Write("开始运行...");

    for (size_t i = 3; i > 0; --i)
    {
        logger.Write("{} 秒钟后开始, 请不要移动鼠标...", i);
        if (!SleepOrStop(runtime, 1000))
        {
            StopWithMessage("已停止.");
            return;
        }
    }

    HWND cf_hwnd = FindWindowW(nullptr, L"穿越火线");
    if (!cf_hwnd)
    {
        logger.Write("未找到游戏窗口");
    }
    else
    {
        SetForegroundWindow(cf_hwnd);
        SetActiveWindow(cf_hwnd);
    }

    while (runtime.is_running() && Purchased < settings.total_purchase)
    {
        const int ButtonHoldTime = GetDelayMS(DELAYS.ButtonHold);
        const int ConditionsDoNotMatchDelay = GetDelayMS(DELAYS.ConditionsDoNotMatch);
        const int WaitSearchResultTime = GetDelayMS(DELAYS.WaitSearchResult);
        const int WaitPurchaseDialogTime = GetDelayMS(DELAYS.WaitPurchaseDialog);
        const int ConfirmInterval = GetDelayMS(DELAYS.Confirm);
        const int PurchaseFailedPromptButtonInterval = GetDelayMS(DELAYS.PurchaseFailedPromptButton);
        const int FinalSleep = GetDelayMS(DELAYS.FinalSleep);

        if (!ClickMouseButton(virtual_input, runtime, POS.SearchButton, ButtonHoldTime))
        {
            StopWithMessage("已停止.");
            return;
        }

        if (!SleepOrStop(runtime, WaitSearchResultTime))
        {
            StopWithMessage("已停止.");
            return;
        }

        const long long price =
            Utils::RecognizeNumber(tess, POS.OCRZoneLeftTop.x, POS.OCRZoneLeftTop.y, PRICE_ZONE_SIZE.Width,
                                   PRICE_ZONE_SIZE.Height);
        if (price < 100)
        {
            logger.Write("识别失败, 开始下一轮...");
            if (!SleepOrStop(runtime, ConditionsDoNotMatchDelay))
            {
                StopWithMessage("已停止.");
                return;
            }
            continue;
        }

        if (price > settings.maximum_price)
        {
            logger.Write("{} 过于昂贵，开始下一轮...", price);
            if (!SleepOrStop(runtime, ConditionsDoNotMatchDelay))
            {
                StopWithMessage("已停止.");
                return;
            }
            continue;
        }

        if (!ClickMouseButton(virtual_input, runtime, POS.PurchaseButton, ButtonHoldTime))
        {
            StopWithMessage("已停止.");
            return;
        }

        if (!SleepOrStop(runtime, WaitPurchaseDialogTime))
        {
            StopWithMessage("已停止.");
            return;
        }

        if (!ClickMouseButton(virtual_input, runtime, POS.ConfirmCheckBox, ButtonHoldTime))
        {
            StopWithMessage("已停止.");
            return;
        }

        if (!SleepOrStop(runtime, ConfirmInterval))
        {
            StopWithMessage("已停止.");
            return;
        }

        if (!ClickMouseButton(virtual_input, runtime, POS.FinallyPurchaseButton, ButtonHoldTime))
        {
            StopWithMessage("已停止.");
            return;
        }

        if (!SleepOrStop(runtime, PurchaseFailedPromptButtonInterval))
        {
            StopWithMessage("已停止.");
            return;
        }

        if (!ClickMouseButton(virtual_input, runtime, POS.PurchaseFailedPromptButton, ButtonHoldTime))
        {
            StopWithMessage("已停止.");
            return;
        }

        Purchased += 1;
        logger.Write("购买成功 [{}/{}]", Purchased, settings.total_purchase);
        if (!SleepOrStop(runtime, FinalSleep))
        {
            StopWithMessage("已停止.");
            return;
        }
    }

    if (settings.shutdown_after_completion && runtime.is_running() && Purchased >= settings.total_purchase)
    {
        int ShutdownCountdown = 30;
        while (runtime.is_running())
        {
            if (ShutdownCountdown > 0)
            {
                logger.Write("{} 秒钟后关机...", ShutdownCountdown);
                ShutdownCountdown -= 1;
                if (!SleepOrStop(runtime, 1000))
                {
                    StopWithMessage("已取消定时关机.");
                    return;
                }
            }
            else
            {
                runtime.stop();
                system("shutdown -s -t 0");
                return;
            }
        }
        logger.Write("已取消定时关机.");
        runtime.stop();
    }
    else
    {
        StopWithMessage("已停止.");
    }
}

} // namespace TradeHelper
