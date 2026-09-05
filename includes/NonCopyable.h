#pragma once

class NonCopyable
{
  protected:
    NonCopyable() = default;
    ~NonCopyable() = default;

  public:
    NonCopyable(NonCopyable &&) = delete;
    NonCopyable(const NonCopyable &) = delete;
    NonCopyable &operator=(const NonCopyable &) = delete;
};