#pragma once

#include <windows.h>

namespace TradeHelper
{

struct TradeSize
{
    int Width = 65;
    int Height = 22;
};

struct Positions
{
    POINT SearchButton{0, 0};
    POINT OCRZoneLeftTop{0, 0};
    POINT PurchaseButton{0, 0};
    POINT ConfirmCheckBox{0, 0};
    POINT FinallyPurchaseButton{0, 0};
    POINT PurchaseFailedPromptButton{0, 0};
};

struct Delays
{
    int ButtonHold[2] = {6, 10};
    int ConditionsDoNotMatch[2] = {2000, 2200};
    int WaitSearchResult[2] = {350, 400};
    int WaitPurchaseDialog[2] = {250, 280};
    int Confirm[2] = {90, 110};
    int PurchaseFailedPromptButton[2] = {500, 800};
    int FinalSleep[2] = {800, 1000};
};

struct TradeSettings
{
    TradeSize price_zone{};
    Positions positions{};
    Delays delays{};
    int total_purchase = 0;
    int maximum_price = 100;
    bool shutdown_after_completion = false;
};

struct RunConfig
{
    TradeSettings settings{};
};

} // namespace TradeHelper
