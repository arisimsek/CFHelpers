#pragma once

#include "ClickerSettings.hpp"
#include "Worker.hpp"

class MyWorker final : private Worker
{
  public:
    using Worker::IsRunning;
    using Worker::Stop;

    static MyWorker &New();
    void SetRunConfig(SuperMouseConnector::RunConfig config);
    void Start();
    void Start(SuperMouseConnector::RunConfig config);

  private:
    using Worker::Worker;
    void inner_func() override;

    SuperMouseConnector::RunConfig _config{};
};
