#include "Display.h"

#include <Arduino.h>
#include <cstring>
#include <Wire.h>

#include "config/Pins.h"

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
    const bool modeChanged =
        firstFrame || state.mode != lastDisplayedState.mode;
    const bool demand1NPChanged =
        firstFrame || state.demand1NP != lastDisplayedState.demand1NP;
    const bool demand2NPChanged =
        firstFrame || state.demand2NP != lastDisplayedState.demand2NP;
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
        modeChanged || demand1NPChanged || demand2NPChanged || boilerChanged ||
        pump1Changed || pump2Changed || wifiChanged || slaveChanged;

    if (hasRenderedFrame)
    {
        if (!displayedStateChanged && !timeChanged)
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
        if (modeChanged)
        {
            Serial.print(" mode");
        }
        if (demand1NPChanged)
        {
            Serial.print(" demand1NP");
        }
        if (demand2NPChanged)
        {
            Serial.print(" demand2NP");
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

void Display::DrawStatusBar(const SystemState& state, const char* timeText)
{
    u8g2.setFont(u8g2_font_5x7_tf);

    const char* modeText = state.mode == SystemMode::Manual ? "MANUAL" : "AUTO";
    u8g2.drawStr(0, 9, modeText);
    u8g2.drawStr(45, 9, timeText);

    DrawWifiIcon(state.wifiConnected);
    DrawSlaveIcon(state.slaveConnected);

    u8g2.drawHLine(0, StatusBarHeight - 1, 128);
}

void Display::DrawHeatingStatus(const SystemState& state)
{
    u8g2.setFont(u8g2_font_6x10_tf);

    u8g2.drawStr(2, 25, "1NP");
    u8g2.drawStr(78, 25, GetStateText(state.demand1NP));

    u8g2.drawStr(2, 34, "2NP");
    u8g2.drawStr(78, 34, GetStateText(state.demand2NP));

    u8g2.drawStr(2, 43, "BOILER");
    u8g2.drawStr(78, 43, GetStateText(state.boilerRelayRequested));

    u8g2.drawStr(2, 52, "PUMP1");
    u8g2.drawStr(78, 52, GetStateText(state.pump1RelayRequested));

    u8g2.drawStr(2, 61, "PUMP2");
    u8g2.drawStr(78, 61, GetStateText(state.pump2RelayRequested));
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

