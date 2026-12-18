#pragma once

#include <cstdint>
#include <U8g2lib.h>

#include "models/SystemState.h"

struct MenuViewModel;

class Display
{
public:
    Display();

    void Initialize();
    void DrawHomeScreen(const SystemState& state, const char* timeText = "--:--");
    void DrawMenu(
        const SystemState& state,
        const MenuViewModel& view,
        const char* timeText = "--:--");

private:
    void DrawStatusBar(const SystemState& state, const char* timeText);
    void DrawHeatingStatus(const SystemState& state);
    void DrawMenuContent(const MenuViewModel& view);
    void DrawWifiIcon(bool connected);
    bool IsStateUnchanged(const SystemState& state) const;
    bool IsMenuUnchanged(const MenuViewModel& view) const;
    void DrawSlaveIcon(bool connected);

    U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
    SystemState lastDisplayedState;
    char lastDisplayedTime[6] = {'-', '-', ':', '-', '-', '\0'};
    char lastMenuTitle[24] = {};
    char lastMenuItems[4][24] = {};
    char lastMenuMessage[32] = {};
    uint8_t lastMenuItemCount = 0;
    uint8_t lastMenuSelection = 0;
    uint8_t lastMenuScrollOffset = 0;
    unsigned long lastRefreshTimeMs = 0;
    unsigned long maximumRefreshDurationUs = 0;
    bool initialized = false;
    bool hasRenderedFrame = false;
    bool lastFrameWasMenu = false;
};
