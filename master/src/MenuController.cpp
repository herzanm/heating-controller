#include "MenuController.h"

#include <cstdio>

namespace
{
constexpr uint8_t MenuViewItemCapacity = MenuViewModel::MaxItems;
}

void MenuController::Initialize()
{
    currentScreen = Screen::Home;
    selectedIndex = 0;
    scrollOffset = 0;
    navigationDepth = 0;
    uptimeMessage[0] = '\0';
}

bool MenuController::HandleButton(Button button)
{
    if (currentScreen == Screen::Home)
    {
        return button == Button::Ok && EnterScreen(Screen::MainMenu);
    }

    if (button == Button::Back)
    {
        return GoBack();
    }

    const ScreenDefinition& definition = GetDefinition(currentScreen);
    if (definition.itemCount == 0)
    {
        return false;
    }

    if (button == Button::Up)
    {
        const uint8_t previousSelection = selectedIndex;
        selectedIndex = selectedIndex == 0
                            ? definition.itemCount - 1
                            : selectedIndex - 1;
        UpdateScrollPosition();
        return selectedIndex != previousSelection;
    }

    if (button == Button::Down)
    {
        const uint8_t previousSelection = selectedIndex;
        selectedIndex = (selectedIndex + 1) % definition.itemCount;
        UpdateScrollPosition();
        return selectedIndex != previousSelection;
    }

    if (button == Button::Ok)
    {
        return EnterScreen(definition.items[selectedIndex].target);
    }

    return false;
}

bool MenuController::IsHome() const
{
    return currentScreen == Screen::Home;
}

MenuViewModel MenuController::GetViewModel(unsigned long uptimeSeconds)
{
    MenuViewModel view = {};
    const ScreenDefinition& definition = GetDefinition(currentScreen);

    view.title = definition.title;
    view.itemCount = definition.itemCount > MenuViewItemCapacity
                         ? MenuViewItemCapacity
                         : definition.itemCount;
    view.selectedIndex = selectedIndex;
    view.scrollOffset = scrollOffset;

    for (uint8_t index = 0; index < view.itemCount; ++index)
    {
        view.items[index] = definition.items[index].label;
    }

    view.message = GetMessage(uptimeSeconds);
    return view;
}

const MenuController::ScreenDefinition& MenuController::GetDefinition(Screen screen)
{
    static const MenuItem mainItems[] = {
        {"MANUAL CONTROL", Screen::ManualControl},
        {"DIAGNOSTICS", Screen::Diagnostics},
        {"ABOUT", Screen::About}
    };
    static const MenuItem manualItems[] = {
        {"1NP DEMAND", Screen::OneNpDemand},
        {"2NP CIRCUITS", Screen::TwoNpCircuits}
    };
    static const MenuItem circuitItems[] = {
        {"BEDROOM", Screen::Bedroom},
        {"BATHROOM", Screen::Bathroom},
        {"KIDS ROOM", Screen::KidsRoom},
        {"OFFICE", Screen::Office}
    };
    static const MenuItem diagnosticsItems[] = {
        {"ACTIVE ERRORS", Screen::ActiveErrors},
        {"ERROR HISTORY", Screen::ErrorHistory}
    };
    static const MenuItem aboutItems[] = {
        {"FIRMWARE VERSION", Screen::FirmwareVersion},
        {"UPTIME", Screen::Uptime},
        {"HARDWARE INFO", Screen::HardwareInfo}
    };

    static const ScreenDefinition homeDefinition = {"HOME", nullptr, 0};
    static const ScreenDefinition mainDefinition = {
        "MAIN MENU", mainItems, sizeof(mainItems) / sizeof(mainItems[0])};
    static const ScreenDefinition manualDefinition = {
        "MANUAL CONTROL", manualItems, sizeof(manualItems) / sizeof(manualItems[0])};
    static const ScreenDefinition oneNpDefinition = {"1NP DEMAND", nullptr, 0};
    static const ScreenDefinition circuitsDefinition = {
        "2NP CIRCUITS", circuitItems, sizeof(circuitItems) / sizeof(circuitItems[0])};
    static const ScreenDefinition bedroomDefinition = {"BEDROOM", nullptr, 0};
    static const ScreenDefinition bathroomDefinition = {"BATHROOM", nullptr, 0};
    static const ScreenDefinition kidsRoomDefinition = {"KIDS ROOM", nullptr, 0};
    static const ScreenDefinition officeDefinition = {"OFFICE", nullptr, 0};
    static const ScreenDefinition diagnosticsDefinition = {
        "DIAGNOSTICS", diagnosticsItems, sizeof(diagnosticsItems) / sizeof(diagnosticsItems[0])};
    static const ScreenDefinition activeErrorsDefinition = {"ACTIVE ERRORS", nullptr, 0};
    static const ScreenDefinition errorHistoryDefinition = {"ERROR HISTORY", nullptr, 0};
    static const ScreenDefinition aboutDefinition = {
        "ABOUT", aboutItems, sizeof(aboutItems) / sizeof(aboutItems[0])};
    static const ScreenDefinition firmwareDefinition = {"FIRMWARE VERSION", nullptr, 0};
    static const ScreenDefinition uptimeDefinition = {"UPTIME", nullptr, 0};
    static const ScreenDefinition hardwareDefinition = {"HARDWARE INFO", nullptr, 0};

    switch (screen)
    {
    case Screen::Home:
        return homeDefinition;
    case Screen::MainMenu:
        return mainDefinition;
    case Screen::ManualControl:
        return manualDefinition;
    case Screen::OneNpDemand:
        return oneNpDefinition;
    case Screen::TwoNpCircuits:
        return circuitsDefinition;
    case Screen::Bedroom:
        return bedroomDefinition;
    case Screen::Bathroom:
        return bathroomDefinition;
    case Screen::KidsRoom:
        return kidsRoomDefinition;
    case Screen::Office:
        return officeDefinition;
    case Screen::Diagnostics:
        return diagnosticsDefinition;
    case Screen::ActiveErrors:
        return activeErrorsDefinition;
    case Screen::ErrorHistory:
        return errorHistoryDefinition;
    case Screen::About:
        return aboutDefinition;
    case Screen::FirmwareVersion:
        return firmwareDefinition;
    case Screen::Uptime:
        return uptimeDefinition;
    case Screen::HardwareInfo:
        return hardwareDefinition;
    }

    return homeDefinition;
}

bool MenuController::EnterScreen(Screen screen)
{
    if (navigationDepth >= MaxMenuDepth)
    {
        return false;
    }

    navigationStack[navigationDepth++] = {
        currentScreen,
        selectedIndex,
        scrollOffset
    };

    currentScreen = screen;
    selectedIndex = 0;
    scrollOffset = 0;
    return true;
}

bool MenuController::GoBack()
{
    if (navigationDepth == 0)
    {
        return false;
    }

    const NavigationEntry& previous = navigationStack[--navigationDepth];
    currentScreen = previous.screen;
    selectedIndex = previous.selectedIndex;
    scrollOffset = previous.scrollOffset;
    return true;
}

void MenuController::UpdateScrollPosition()
{
    const uint8_t itemCount = GetDefinition(currentScreen).itemCount;
    if (itemCount <= VisibleItemCount)
    {
        scrollOffset = 0;
        return;
    }

    if (selectedIndex < scrollOffset)
    {
        scrollOffset = selectedIndex;
    }
    else if (selectedIndex >= scrollOffset + VisibleItemCount)
    {
        scrollOffset = selectedIndex - VisibleItemCount + 1;
    }
}

const char* MenuController::GetMessage(unsigned long uptimeSeconds)
{
    switch (currentScreen)
    {
    case Screen::OneNpDemand:
    case Screen::Bedroom:
    case Screen::Bathroom:
    case Screen::KidsRoom:
    case Screen::Office:
    case Screen::ActiveErrors:
    case Screen::ErrorHistory:
        return "NOT IMPLEMENTED";
    case Screen::FirmwareVersion:
        return "N/A";
    case Screen::Uptime:
        std::snprintf(uptimeMessage, sizeof(uptimeMessage), "%lu seconds", uptimeSeconds);
        return uptimeMessage;
    case Screen::HardwareInfo:
        return "ESP32 SSD1306 128x64";
    default:
        return nullptr;
    }
}
