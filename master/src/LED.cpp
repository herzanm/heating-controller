#include <Arduino.h>
#include "LED.h"

LED::LED(uint8_t pin)
    : pin(pin), isOn(false)
{
}

void LED::Initialize()
{
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    isOn = false;
}

void LED::TurnOn()
{
    SetState(true);
}

void LED::TurnOff()
{
    SetState(false);
}

void LED::SetState(bool state)
{
    if (isOn == state)
    {
        return;
    }

    digitalWrite(pin, state ? HIGH : LOW);
    isOn = state;
}

bool LED::IsOn() const
{
    return isOn;
}
