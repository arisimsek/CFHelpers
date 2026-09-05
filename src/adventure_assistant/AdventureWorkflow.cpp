#include "AdventureWorkflow.hpp"

#include <algorithm>

#include <windows.h>

#include "Logger.hpp"
#include "Utils.h"
#include "VirtualInput.hpp"

namespace AdventureAssistant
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

void RunAdventureWorkflow(const RunConfig &config, Services services, const Runtime &runtime, size_t &loop_count)
{
    auto &logger = services.logger;
    auto &virtual_input = services.input;
    const auto &settings = config.settings;

    auto StopWithMessage = [&](const char *message) {
        runtime.stop();
        logger.Write(message);
    };

    logger.Empty();
    logger.Write("开始运行...");

    for (size_t i = 5; i > 0; --i)
    {
        logger.Write("{} 秒钟后开始, 请将光标移入游戏...", i);
        if (!SleepOrStop(runtime, 1000))
        {
            StopWithMessage("停止运行.");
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

    while (runtime.is_running())
    {
        POINT BossCard = settings.boss_card_pos;
        BossCard.x += Utils::GetRandomInt(0, 30);
        BossCard.y += Utils::GetRandomInt(0, 50);

        POINT SummonButton = settings.summon_button_pos;
        SummonButton.x += Utils::GetRandomInt(0, 30);
        SummonButton.y += Utils::GetRandomInt(0, 10);

        const int ButtonHoldTime = 6 + Utils::GetRandomInt(0, 7);
        const int ButtonClickInterval = settings.button_click_interval_ms + Utils::GetRandomInt(0, 50);
        const int AfterSummoningWaitTime = settings.after_summoning_wait_time_ms + Utils::GetRandomInt(0, 400);
        const int UseBurstSkillDelay = Utils::GetRandomInt(300, 700);
        int EstimatedKillTime = settings.estimated_kill_time_ms + Utils::GetRandomInt(0, 100);
        const int BossDeathCooldown = settings.boss_death_cooldown_ms + Utils::GetRandomInt(0, 100);

        if (!settings.no_summon)
        {
            logger.Write("召唤 BOSS ...");
            virtual_input.PressCharacterKey('E');

            if (!SleepOrStop(runtime, ButtonClickInterval))
            {
                StopWithMessage("停止运行.");
                return;
            }

            if (!ClickMouseButton(virtual_input, runtime, BossCard, ButtonHoldTime))
            {
                StopWithMessage("停止运行.");
                return;
            }

            if (!SleepOrStop(runtime, ButtonClickInterval))
            {
                StopWithMessage("停止运行.");
                return;
            }

            if (!ClickMouseButton(virtual_input, runtime, SummonButton, ButtonHoldTime))
            {
                StopWithMessage("停止运行.");
                return;
            }

            if (!SleepOrStop(runtime, ButtonClickInterval))
            {
                StopWithMessage("停止运行.");
                return;
            }
        }

        logger.Write("换弹...");
        virtual_input.PressCharacterKey('R');

        logger.Write("等待 BOSS 出现...");
        if (!SleepOrStop(runtime, AfterSummoningWaitTime))
        {
            StopWithMessage("停止运行.");
            return;
        }

        logger.Write("开始射击...");
        virtual_input.MouseButton(VI_MOUSE_LEFT_DOWN);

        if (settings.use_burst_skill)
        {
            logger.Write("释放爆裂技能...");
            if (!SleepOrStop(runtime, UseBurstSkillDelay))
            {
                virtual_input.MouseButton(VI_MOUSE_LEFT_UP);
                StopWithMessage("停止运行.");
                return;
            }
            EstimatedKillTime = std::max(0, EstimatedKillTime - UseBurstSkillDelay);
            virtual_input.PressCharacterKey('F');
        }

        if (!SleepOrStop(runtime, EstimatedKillTime))
        {
            virtual_input.MouseButton(VI_MOUSE_LEFT_UP);
            StopWithMessage("停止运行.");
            return;
        }

        logger.Write("停止射击...");
        virtual_input.MouseButton(VI_MOUSE_LEFT_UP);

        logger.Write("等待 BOSS 死亡冷却.");
        if (!SleepOrStop(runtime, BossDeathCooldown))
        {
            StopWithMessage("停止运行.");
            return;
        }

        logger.Write("[已完成 {} 轮]", ++loop_count);
    }

    StopWithMessage("停止运行.");
}

} // namespace AdventureAssistant
