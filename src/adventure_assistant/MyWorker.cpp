#include "MyWorker.hpp"

#include "AdventureWorkflow.hpp"
#include "Global.h"
#include "VirtualInput.hpp"

MyWorker &MyWorker::GetInstance()
{
    static MyWorker worker;
    return worker;
}

void MyWorker::Start(AdventureAssistant::RunConfig config)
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

    AdventureAssistant::Services services{virtual_input, *logger};
    AdventureAssistant::Runtime runtime{
        [this](const int milliseconds) { return SleepFor(milliseconds); },
        [this]() { return _running.load(); },
        [this]() { _running = false; },
    };

    AdventureAssistant::RunAdventureWorkflow(_config, services, runtime, loop_count);
}
