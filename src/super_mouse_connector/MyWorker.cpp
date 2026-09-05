#include "MyWorker.hpp"

#include "ClickerWorkflow.hpp"
#include "Global.h"

MyWorker &MyWorker::New()
{
    static MyWorker worker;
    return worker;
}

void MyWorker::SetRunConfig(SuperMouseConnector::RunConfig config)
{
    if (!IsRunning())
    {
        _config = config;
    }
}

void MyWorker::Start()
{
    Worker::Start();
}

void MyWorker::Start(SuperMouseConnector::RunConfig config)
{
    SetRunConfig(config);
    Start();
}

void MyWorker::inner_func()
{
    using namespace Global;

    SuperMouseConnector::Services services{virtual_input, *logger};
    SuperMouseConnector::Runtime runtime{
        [this](const int milliseconds) { return SleepFor(milliseconds); },
        [this]() { return _running.load(); },
        [this]() { _running = false; },
    };

    SuperMouseConnector::RunClickerWorkflow(_config, services, runtime);
}
