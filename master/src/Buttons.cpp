#include "Buttons.h"

#include <Arduino.h>
#include <Keypad.h>

#include "config/Pins.h"

namespace
{
constexpr byte Rows = 2;
constexpr byte Columns = 2;
constexpr unsigned int DebounceTimeMs = 50;

char keys[Rows][Columns] = {
    {'U', 'O'},
    {'D', 'B'}
};

byte rowPins[Rows] = {Pins::ButtonR1, Pins::ButtonR2};
byte columnPins[Columns] = {Pins::ButtonL1, Pins::ButtonL2};
}

void Buttons::Initialize()
{
    static Keypad initializedKeypad(
        makeKeymap(keys),
        rowPins,
        columnPins,
        Rows,
        Columns);

    initializedKeypad.setDebounceTime(DebounceTimeMs);
    keypad = &initializedKeypad;
    lastPressed = Button::None;
}

void Buttons::Update()
{
    if (keypad == nullptr)
    {
        return;
    }

    const char key = keypad->getKey();
    if (key == NO_KEY || lastPressed != Button::None)
    {
        return;
    }

    switch (key)
    {
    case 'U':
        lastPressed = Button::Up;
        break;
    case 'D':
        lastPressed = Button::Down;
        break;
    case 'O':
        lastPressed = Button::Ok;
        break;
    case 'B':
        lastPressed = Button::Back;
        break;
    default:
        break;
    }
}

Button Buttons::ConsumePressed()
{
    const Button pressed = lastPressed;
    lastPressed = Button::None;
    return pressed;
}
