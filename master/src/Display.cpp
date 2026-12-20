#include "Display.h"

#include <Arduino.h>
#include <cstdio>
#include <cstring>
#include <Wire.h>

#include "config/Pins.h"
#include "MenuController.h"

#ifndef DISPLAY_REFRESH_DIAGNOSTICS
#define DISPLAY_REFRESH_DIAGNOSTICS 0
#endif

namespace
{
constexpr uint8_t DisplayI2CAddress = 0x3C;
constexpr uint8_t StatusBarHeight = 16;
constexpr uint8_t WifiIconX = 92;
constexpr uint8_t SlaveIconX = 111;
constexpr uint8_t IconY = 1;
constexpr unsigned long MinimumRefreshIntervalMs = 200;

const char* GetStateText(bool state)
{
    return state ? "ON" : "OFF";
}

void FormatTimeText(const char* timeText, char (&formattedTime)[6])
{
    const bool validTime =
        timeText != nullptr &&
        timeText[0] >= '0' && timeText[0] <= '9' &&
        timeText[1] >= '0' && timeText[1] <= '9' &&
        timeText[2] == ':' &&
        timeText[3] >= '0' && timeText[3] <= '9' &&
        timeText[4] >= '0' && timeText[4] <= '9' &&
        timeText[5] == '\0' &&
        (timeText[0] - '0') * 10 + (timeText[1] - '0') < 24 &&
        (timeText[3] - '0') * 10 + (timeText[4] - '0') < 60;

    if (validTime)
    {
        std::memcpy(formattedTime, timeText, sizeof(formattedTime));
        return;
    }

    std::memcpy(formattedTime, "--:--", sizeof(formattedTime));
}
}

Display::Display()
    : u8g2(U8G2_R0, U8X8_PIN_NONE, Pins::DisplaySCL, Pins::DisplaySDA)
{
}

void Display::Initialize()
{
    hasRenderedFrame = false;
    u8g2.setI2CAddress(DisplayI2CAddress << 1);
    u8g2.setBusClock(400000);

    Wire.setTimeOut(20);
    const bool driverInitialized = u8g2.begin();

    Wire.beginTransmission(DisplayI2CAddress);
    const uint8_t addressStatus = Wire.endTransmission();
    initialized = driverInitialized && addressStatus == 0;

    if (!initialized)
    {
        Serial.println("Display initialization failed");
    }
}

void Display::DrawHomeScreen(const SystemState& state, const char* timeText)
{
    if (!initialized)
    {
        return;
    }

    char formattedTime[6];
    FormatTimeText(timeText, formattedTime);

    const unsigned long nowMs = millis();
    const bool firstFrame = !hasRenderedFrame;
    const bool mode1NPChanged =
        firstFrame || state.mode1NP != lastDisplayedState.mode1NP;
    const bool mode2NPChanged =
        firstFrame || state.mode2NP != lastDisplayedState.mode2NP;
    const bool demand1NPChanged =
        firstFrame || state.demand1NP != lastDisplayedState.demand1NP;
    const bool demand2NPChanged =
        firstFrame || state.demand2NP != lastDisplayedState.demand2NP;
    const bool manualDemand1NPChanged =
        firstFrame || state.manualDemand1NP != lastDisplayedState.manualDemand1NP;
    const bool boilerChanged =
        firstFrame || state.boilerRelayRequested != lastDisplayedState.boilerRelayRequested;
    const bool pump1Changed =
        firstFrame || state.pump1RelayRequested != lastDisplayedState.pump1RelayRequested;
    const bool pump2Changed =
        firstFrame || state.pump2RelayRequested != lastDisplayedState.pump2RelayRequested;
    const bool wifiChanged =
        firstFrame || state.wifiConnected != lastDisplayedState.wifiConnected;
    const bool slaveChanged =
        firstFrame || state.slaveConnected != lastDisplayedState.slaveConnected;
    const bool timeChanged =
        firstFrame || std::strcmp(formattedTime, lastDisplayedTime) != 0;
    const bool displayedStateChanged =
        mode1NPChanged || mode2NPChanged || demand1NPChanged || demand2NPChanged ||
        manualDemand1NPChanged || boilerChanged || pump1Changed || pump2Changed ||
        wifiChanged || slaveChanged;

    if (hasRenderedFrame)
    {
        if (!lastFrameWasMenu && !displayedStateChanged && !timeChanged)
        {
            return;
        }

        if (nowMs - lastRefreshTimeMs < MinimumRefreshIntervalMs)
        {
            return;
        }
    }

    const unsigned long drawStartMs = nowMs;
    const unsigned long drawStartUs = micros();

    u8g2.clearBuffer();
    DrawStatusBar(state, formattedTime);
    DrawHeatingStatus(state);
    u8g2.sendBuffer();

    const unsigned long durationUs = micros() - drawStartUs;
    if (durationUs > maximumRefreshDurationUs)
    {
        maximumRefreshDurationUs = durationUs;
    }

    lastDisplayedState = state;
    std::memcpy(lastDisplayedTime, formattedTime, sizeof(lastDisplayedTime));
    lastRefreshTimeMs = drawStartMs;
    hasRenderedFrame = true;
    lastFrameWasMenu = false;

#if DISPLAY_REFRESH_DIAGNOSTICS
    Serial.printf(
        "OLED refresh: %lu us (max: %lu us); changed:",
        durationUs,
        maximumRefreshDurationUs);
    if (firstFrame)
    {
        Serial.print(" initial");
    }
    else
    {
        if (mode1NPChanged)
        {
            Serial.print(" mode1NP");
        }
        if (mode2NPChanged)
        {
            Serial.print(" mode2NP");
        }
        if (demand1NPChanged)
        {
            Serial.print(" demand1NP");
        }
        if (demand2NPChanged)
        {
            Serial.print(" demand2NP");
        }
        if (manualDemand1NPChanged)
        {
            Serial.print(" manualDemand1NP");
        }
        if (boilerChanged)
        {
            Serial.print(" boilerRelayRequested");
        }
        if (pump1Changed)
        {
            Serial.print(" pump1RelayRequested");
        }
        if (pump2Changed)
        {
            Serial.print(" pump2RelayRequested");
        }
        if (wifiChanged)
        {
            Serial.print(" wifiConnected");
        }
        if (slaveChanged)
        {
            Serial.print(" slaveConnected");
        }
        if (timeChanged)
        {
            Serial.print(" time");
        }
    }
    Serial.println();
#endif
}

void Display::DrawMenu(
    const SystemState& state,
    const MenuViewModel& view,
    const char* timeText)
{
    if (!initialized)
    {
        return;
    }

    char formattedTime[6];
    FormatTimeText(timeText, formattedTime);

    const unsigned long nowMs = millis();
    if (hasRenderedFrame &&
        lastFrameWasMenu &&
        IsStateUnchanged(state) &&
        std::strcmp(formattedTime, lastDisplayedTime) == 0 &&
        IsMenuUnchanged(view))
    {
        return;
    }

    if (hasRenderedFrame &&
        nowMs - lastRefreshTimeMs < MinimumRefreshIntervalMs)
    {
        return;
    }

    const unsigned long drawStartMs = nowMs;
    const unsigned long drawStartUs = micros();

    u8g2.clearBuffer();
    DrawStatusBar(state, formattedTime);
    DrawMenuContent(view);
    u8g2.sendBuffer();

    const unsigned long durationUs = micros() - drawStartUs;
    if (durationUs > maximumRefreshDurationUs)
    {
        maximumRefreshDurationUs = durationUs;
    }

    lastDisplayedState = state;
    std::memcpy(lastDisplayedTime, formattedTime, sizeof(lastDisplayedTime));
    std::snprintf(
        lastMenuTitle,
        sizeof(lastMenuTitle),
        "%s",
        view.title != nullptr ? view.title : "");
    lastMenuItemCount = view.itemCount > MenuViewModel::MaxItems
                            ? MenuViewModel::MaxItems
                            : view.itemCount;
    for (uint8_t index = 0; index < lastMenuItemCount; ++index)
    {
        std::snprintf(
            lastMenuItems[index],
            sizeof(lastMenuItems[index]),
            "%s",
            view.items[index] != nullptr ? view.items[index] : "");
    }
    std::snprintf(
        lastMenuMessage,
        sizeof(lastMenuMessage),
        "%s",
        view.message != nullptr ? view.message : "");
    lastMenuSelection = view.selectedIndex;
    lastMenuScrollOffset = view.scrollOffset;
    lastRefreshTimeMs = drawStartMs;
    hasRenderedFrame = true;
    lastFrameWasMenu = true;

#if DISPLAY_REFRESH_DIAGNOSTICS
    Serial.printf(
        "OLED refresh: %lu us (max: %lu us); changed: MENU %s\n",
        durationUs,
        maximumRefreshDurationUs,
        view.title != nullptr ? view.title : "");
#endif
}

void Display::DrawStatusBar(const SystemState& state, const char* timeText)
{
    u8g2.setFont(u8g2_font_5x7_tf);

    const char* mode1NPText = state.mode1NP == SystemMode::Manual ? "MAN" : "AUT";
    const char* mode2NPText = state.mode2NP == SystemMode::Manual ? "MAN" : "AUT";
    char modeText[8];
    std::snprintf(modeText, sizeof(modeText), "%s|%s", mode1NPText, mode2NPText);

    static const char* const modeCombinations[] = {
        "AUT|AUT",
        "AUT|MAN",
        "MAN|AUT",
        "MAN|MAN"
    };
    constexpr uint16_t ClockGap = 4;
    uint16_t widestModeWidth = 0;
    for (const char* combination : modeCombinations)
    {
        const uint16_t width = u8g2.getStrWidth(combination);
        if (width > widestModeWidth)
        {
            widestModeWidth = width;
        }
    }

    const uint16_t timeWidth = u8g2.getStrWidth(timeText);
    const uint16_t clockRegionStart = widestModeWidth + ClockGap;
    const uint16_t clockRegionEnd = WifiIconX - ClockGap;
    const uint16_t clockRegionWidth = clockRegionEnd - clockRegionStart;
    const uint16_t clockX = clockRegionWidth >= timeWidth
                                ? clockRegionStart + (clockRegionWidth - timeWidth) / 2
                                : clockRegionStart;

    u8g2.drawStr(0, 9, modeText);
    u8g2.drawStr(clockX, 9, timeText);

    DrawWifiIcon(state.wifiConnected);
    DrawSlaveIcon(state.slaveConnected);

    u8g2.drawHLine(0, StatusBarHeight - 1, 128);
}

void Display::DrawHeatingStatus(const SystemState& state)
{
    u8g2.setFont(u8g2_font_6x10_tf);

    const bool effectiveDemand1NP =
        state.mode1NP == SystemMode::Manual
            ? state.manualDemand1NP
            : state.demand1NP;

    u8g2.drawStr(2, 25, "1NP");
    u8g2.drawStr(78, 25, GetStateText(effectiveDemand1NP));

    u8g2.drawStr(2, 34, "2NP");
    u8g2.drawStr(78, 34, GetStateText(state.demand2NP));

    u8g2.drawStr(2, 43, "BOILER");
    u8g2.drawStr(78, 43, GetStateText(state.boilerRelayRequested));

    u8g2.drawStr(2, 52, "PUMP1");
    u8g2.drawStr(78, 52, GetStateText(state.pump1RelayRequested));

    u8g2.drawStr(2, 61, "PUMP2");
    u8g2.drawStr(78, 61, GetStateText(state.pump2RelayRequested));
}

void Display::DrawMenuContent(const MenuViewModel& view)
{
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(2, 24, view.title != nullptr ? view.title : "");
    u8g2.drawHLine(0, 27, 128);

    if (view.oneNpDetails)
    {
        u8g2.setFont(u8g2_font_6x10_tf);

        if (view.selectedIndex == 0)
        {
            u8g2.drawBox(0, 28, 128, 11);
            u8g2.setDrawColor(0);
            u8g2.drawStr(4, 37, view.modeLine);
            u8g2.setDrawColor(1);
        }
        else
        {
            u8g2.drawStr(4, 37, view.modeLine);
        }

        u8g2.drawStr(4, 48, view.thermostatLine);

        if (view.selectedIndex == 1)
        {
            u8g2.drawBox(0, 50, 128, 11);
            u8g2.setDrawColor(0);
            u8g2.drawStr(4, 59, view.demandLine);
            u8g2.setDrawColor(1);
        }
        else
        {
            u8g2.drawStr(4, 59, view.demandLine);
        }
        return;
    }

    if (view.message != nullptr)
    {
        u8g2.drawStr(2, 45, view.message);
        return;
    }

    u8g2.setFont(u8g2_font_6x10_tf);
    const uint8_t itemCount = view.itemCount > MenuViewModel::MaxItems
                                  ? MenuViewModel::MaxItems
                                  : view.itemCount;

    for (uint8_t row = 0; row < 3; ++row)
    {
        const uint8_t itemIndex = view.scrollOffset + row;
        if (itemIndex >= itemCount)
        {
            break;
        }

        const uint8_t rowY = 29 + row * 11;
        const char* label = view.items[itemIndex] != nullptr
                                ? view.items[itemIndex]
                                : "";
        if (itemIndex == view.selectedIndex)
        {
            u8g2.drawBox(0, rowY, 128, 11);
            u8g2.setDrawColor(0);
            u8g2.drawStr(4, rowY + 9, label);
            u8g2.setDrawColor(1);
        }
        else
        {
            u8g2.drawStr(4, rowY + 9, label);
        }
    }
}

void Display::DrawWifiIcon(bool connected)
{
    u8g2.drawLine(WifiIconX, IconY + 3, WifiIconX + 6, IconY);
    u8g2.drawLine(WifiIconX + 6, IconY, WifiIconX + 12, IconY + 3);
    u8g2.drawLine(WifiIconX + 2, IconY + 6, WifiIconX + 6, IconY + 4);
    u8g2.drawLine(WifiIconX + 6, IconY + 4, WifiIconX + 10, IconY + 6);
    u8g2.drawDisc(WifiIconX + 6, IconY + 10, 1);

    if (!connected)
    {
        u8g2.drawLine(WifiIconX + 1, IconY, WifiIconX + 11, IconY + 11);
    }
}

void Display::DrawSlaveIcon(bool connected)
{
    u8g2.drawVLine(SlaveIconX + 4, IconY + 3, 8);
    u8g2.drawLine(SlaveIconX + 2, IconY + 5, SlaveIconX + 4, IconY + 3);
    u8g2.drawLine(SlaveIconX + 4, IconY + 3, SlaveIconX + 6, IconY + 5);

    u8g2.drawVLine(SlaveIconX + 9, IconY + 1, 8);
    u8g2.drawLine(SlaveIconX + 7, IconY + 7, SlaveIconX + 9, IconY + 9);
    u8g2.drawLine(SlaveIconX + 9, IconY + 9, SlaveIconX + 11, IconY + 7);

    if (!connected)
    {
        u8g2.drawLine(SlaveIconX, IconY, SlaveIconX + 12, IconY + 12);
    }
}

bool Display::IsStateUnchanged(const SystemState& state) const
{
    return state.mode1NP == lastDisplayedState.mode1NP &&
           state.mode2NP == lastDisplayedState.mode2NP &&
           state.manualDemand1NP == lastDisplayedState.manualDemand1NP &&
           state.demand1NP == lastDisplayedState.demand1NP &&
           state.demand2NP == lastDisplayedState.demand2NP &&
           state.boilerRelayRequested == lastDisplayedState.boilerRelayRequested &&
           state.pump1RelayRequested == lastDisplayedState.pump1RelayRequested &&
           state.pump2RelayRequested == lastDisplayedState.pump2RelayRequested &&
           state.wifiConnected == lastDisplayedState.wifiConnected &&
           state.slaveConnected == lastDisplayedState.slaveConnected;
}

bool Display::IsMenuUnchanged(const MenuViewModel& view) const
{
    const uint8_t itemCount = view.itemCount > MenuViewModel::MaxItems
                                  ? MenuViewModel::MaxItems
                                  : view.itemCount;
    if (!lastFrameWasMenu ||
        lastMenuItemCount != itemCount ||
        lastMenuSelection != view.selectedIndex ||
        lastMenuScrollOffset != view.scrollOffset ||
        std::strcmp(lastMenuTitle, view.title != nullptr ? view.title : "") != 0 ||
        std::strcmp(lastMenuMessage, view.message != nullptr ? view.message : "") != 0)
    {
        return false;
    }

    for (uint8_t index = 0; index < itemCount; ++index)
    {
        if (std::strcmp(
                lastMenuItems[index],
                view.items[index] != nullptr ? view.items[index] : "") != 0)
        {
            return false;
        }
    }

    return true;
}
