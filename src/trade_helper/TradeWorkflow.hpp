#pragma once

#include <functional>

#include "TradeSettings.hpp"

class Logger;
class VirtualInput;

namespace tesseract
{
class TessBaseAPI;
}

namespace TradeHelper
{

struct Services
{
    VirtualInput &input;
    Logger &logger;
    tesseract::TessBaseAPI &tess;
};

struct Runtime
{
    std::function<bool(int)> sleep_for;
    std::function<bool()> is_running;
    std::function<void()> stop;
};

void RunTradeWorkflow(const RunConfig &config, Services services, const Runtime &runtime);

} // namespace TradeHelper
