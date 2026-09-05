#pragma once

#include <windows.h>

namespace AdventureAssistant
{

struct AdventureSettings
{
    POINT boss_card_pos{0, 0};
    POINT summon_button_pos{0, 0};

    int button_click_interval_ms = 296;
    int after_summoning_wait_time_ms = 4721;
    int estimated_kill_time_ms = 9810;
    int boss_death_cooldown_ms = 5150;

    bool use_burst_skill = true;
    bool no_summon = false;
};

struct RunConfig
{
    AdventureSettings settings{};
};

} // namespace AdventureAssistant
