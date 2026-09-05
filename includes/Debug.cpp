#include "Debug.h"

#include <chrono>
#include <filesystem>
#include <format>
#include <iostream>

namespace Debug
{

void MessageBox(HWND hwnd, const char *msg, std::source_location loc)
{
#ifdef _DEBUG
    auto local_time = std::chrono::current_zone()->to_local(std::chrono::system_clock::now());
    auto time_str = std::format("{:%Y-%m-%d %H:%M:%S}", local_time);
    auto file_name = std::filesystem::path{loc.file_name()}.filename().string();
    auto message = std::format("[{}] [{}:{}] {}\n", time_str, file_name, loc.line(), msg);
    MessageBoxA(hwnd, message.c_str(), "Debug", MB_ICONINFORMATION | MB_SYSTEMMODAL | MB_OK);
#endif
}

void MessageBox(HWND hwnd, const std::string &msg, std::source_location loc)
{
#ifdef _DEBUG
    auto local_time = std::chrono::current_zone()->to_local(std::chrono::system_clock::now());
    auto time_str = std::format("{:%Y-%m-%d %H:%M:%S}", local_time);
    auto file_name = std::filesystem::path{loc.file_name()}.filename().string();
    auto message = std::format("[{}] [{}:{}] {}\n", time_str, file_name, loc.line(), msg);
    MessageBoxA(hwnd, message.c_str(), "Debug", MB_ICONINFORMATION | MB_SYSTEMMODAL | MB_OK);
#endif
}

void Print(const char *msg, std::source_location loc)
{
#ifdef _DEBUG
    auto local_time = std::chrono::current_zone()->to_local(std::chrono::system_clock::now());
    auto time_str = std::format("{:%Y-%m-%d %H:%M:%S}", local_time);
    auto file_name = std::filesystem::path{loc.file_name()}.filename().string();

    std::cout << std::format("[{}] [{}:{}]", time_str, file_name, loc.line());
    std::cout << ' ';
    std::cout << msg << '\n';
#endif
}

void Print(const std::string &msg, std::source_location loc)
{
#ifdef _DEBUG
    auto local_time = std::chrono::current_zone()->to_local(std::chrono::system_clock::now());
    auto time_str = std::format("{:%Y-%m-%d %H:%M:%S}", local_time);
    auto file_name = std::filesystem::path{loc.file_name()}.filename().string();

    std::cout << std::format("[{}] [{}:{}]", time_str, file_name, loc.line());
    std::cout << ' ';
    std::cout << msg << '\n';
#endif
}

} // namespace Debug
