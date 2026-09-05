#pragma once

#include "AdventureSettings.hpp"
#include "Worker.hpp"

class MyWorker final : private Worker
{
  public:
    using Worker::IsRunning;
    using Worker::Stop;

    static MyWorker &GetInstance();
    void Start(AdventureAssistant::RunConfig config);

  private:
    using Worker::Worker;
    void inner_func() override;

    AdventureAssistant::RunConfig _config{};
    size_t loop_count = 0;
};
