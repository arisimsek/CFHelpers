#pragma once

#include <functional>

#include "ClickerSettings.hpp"

class Logger;
class VirtualInput;

namespace SuperMouseConnector
{

struct Services
{
    VirtualInput &input;
    Logger &logger;
};

struct Runtime
{
    std::function<bool(int)> sleep_for;
    std::function<bool()> is_running;
    std::function<void()> stop;
};

void RunClickerWorkflow(const RunConfig &config, Services services, const Runtime &runtime);

} // namespace SuperMouseConnector
