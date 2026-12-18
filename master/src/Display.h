#pragma once

#include <U8g2lib.h>

#include "models/SystemState.h"

class Display
{
public:
    Display();

    void Initialize();
    void DrawHomeScreen(const SystemState& state, const char* timeText = "--:--");

private:
    void DrawStatusBar(const SystemState& state, const char* timeText);
    void DrawHeatingStatus(const SystemState& state);
    void DrawWifiIcon(bool connected);
    void DrawSlaveIcon(bool connected);

    U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
    SystemState lastDisplayedState;
    char lastDisplayedTime[6] = {'-', '-', ':', '-', '-', '\0'};
    unsigned long lastRefreshTimeMs = 0;
    unsigned long maximumRefreshDurationUs = 0;
    bool initialized = false;
    bool hasRenderedFrame = false;
};
