#include "Relay.h"
#include <Arduino.h>

Relay::Relay(uint8_t relayPin, uint8_t errorPin)
    : relayPin(relayPin), errorPin(errorPin)
{}

void Relay::Initialize() const
{
    digitalWrite(relayPin, LOW);
    digitalWrite(errorPin, LOW);
    pinMode(relayPin, OUTPUT);
    pinMode(errorPin, INPUT);
}

void Relay::TurnOn() const
{
    digitalWrite(relayPin, HIGH);
}

void Relay::TurnOff() const
{
    digitalWrite(relayPin, LOW);
}

bool Relay::GetRequiredState() const
{
    return digitalRead(relayPin) == HIGH;
}

bool Relay::GetErrorPinState() const
{
    return digitalRead(errorPin) == HIGH;
}

bool Relay::HasError() const
{
    return GetRequiredState() && GetErrorPinState();
}
