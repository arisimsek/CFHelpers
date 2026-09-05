#pragma once

#include <windows.h>

#include <source_location>
#include <string>

namespace Debug
{

void MessageBox(HWND hwnd, const char *msg, std::source_location loc = std::source_location::current());

void MessageBox(HWND hwnd, const std::string &msg, std::source_location loc = std::source_location::current());

void Print(const char *msg, std::source_location loc = std::source_location::current());

void Print(const std::string &msg, std::source_location loc = std::source_location::current());

} // namespace Debug
