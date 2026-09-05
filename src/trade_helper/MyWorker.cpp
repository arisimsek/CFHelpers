#include "MyWorker.hpp"

#include "Global.h"
#include "TradeWorkflow.hpp"

MyWorker &MyWorker::New()
{
    static MyWorker worker;
    return worker;
}

void MyWorker::Start(TradeHelper::RunConfig config)
{
    if (IsRunning())
    {
        Debug::Print("Worker thread is already running.");
        return;
    }

    _config = config;
    Worker::Start();
}

void MyWorker::inner_func()
{
    using namespace Global;

    TradeHelper::Services services{virtual_input, *logger, tess};
    TradeHelper::Runtime runtime{
        [this](const int milliseconds) { return SleepFor(milliseconds); },
        [this]() { return _running.load(); },
        [this]() { _running = false; },
    };

    TradeHelper::RunTradeWorkflow(_config, services, runtime);
}
