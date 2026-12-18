#pragma once

#include <cstdint>

#include "Buttons.h"

struct MenuViewModel
{
    static constexpr uint8_t MaxItems = 4;

    const char* title;
    const char* items[MaxItems];
    uint8_t itemCount;
    uint8_t selectedIndex;
    uint8_t scrollOffset;
    const char* message;
};

class MenuController
{
public:
    void Initialize();
    bool HandleButton(Button button);
    bool IsHome() const;
    MenuViewModel GetViewModel(unsigned long uptimeSeconds);

private:
    enum class Screen : uint8_t
    {
        Home,
        MainMenu,
        ManualControl,
        OneNpDemand,
        TwoNpCircuits,
        Bedroom,
        Bathroom,
        KidsRoom,
        Office,
        Diagnostics,
        ActiveErrors,
        ErrorHistory,
        About,
        FirmwareVersion,
        Uptime,
        HardwareInfo
    };

    struct MenuItem
    {
        const char* label;
        Screen target;
    };

    struct ScreenDefinition
    {
        const char* title;
        const MenuItem* items;
        uint8_t itemCount;
    };

    struct NavigationEntry
    {
        Screen screen;
        uint8_t selectedIndex;
        uint8_t scrollOffset;
    };

    static constexpr uint8_t MaxMenuDepth = 5;
    static constexpr uint8_t VisibleItemCount = 3;

    static const ScreenDefinition& GetDefinition(Screen screen);
    bool EnterScreen(Screen screen);
    bool GoBack();
    void UpdateScrollPosition();
    const char* GetMessage(unsigned long uptimeSeconds);

    Screen currentScreen = Screen::Home;
    uint8_t selectedIndex = 0;
    uint8_t scrollOffset = 0;
    NavigationEntry navigationStack[MaxMenuDepth] = {};
    uint8_t navigationDepth = 0;
    char uptimeMessage[24] = {};
};
