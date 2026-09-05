#pragma once
#include <deque>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>

class Logger
{
  public:
    // Disable copy and move constructor and assignment operator
    Logger(Logger &&) = delete;
    Logger(const Logger &) = delete;
    Logger &operator=(const Logger &) = delete;

    ~Logger() = default;

    static Logger *GetInstance()
    {
        static Logger instance{};
        return &instance;
    }

    void Write(const char *msg)
    {
        if (msg_.size() >= 300)
            msg_.pop_front();
        msg_.emplace_back(msg);
    }

    void Write(std::string &&msg)
    {
        if (msg_.size() >= 300)
            msg_.pop_front();
        msg_.emplace_back(std::forward<std::string>(msg));
    }

    void Write(const std::string &msg)
    {
        if (msg_.size() >= 300)
            msg_.pop_front();
        msg_.push_back(msg);
    }

    void Write(const std::string_view &msg)
    {
        if (msg_.size() >= 300)
            msg_.pop_front();
        msg_.emplace_back(msg.data(), msg.size());
    }

    template <typename... T>
    void Write(const std::format_string<T...> &fmt, T&&... args)
    {
        Write(std::vformat(fmt.get(), std::make_format_args(args...)));
    }

    void Empty()
    {
        msg_.clear();
    }

    [[nodiscard]] const std::deque<std::string> &GetMessageList() const
    {
        return msg_;
    }

  private:
    Logger() = default;
    std::deque<std::string> msg_;
};
