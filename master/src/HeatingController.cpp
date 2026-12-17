#include <Arduino.h>

#include "HeatingController.h"
#include "config/Pins.h"

void HeatingController::InitializePins()
{
    pinMode(Pins::BoilerIdleLED, OUTPUT);
    pinMode(Pins::BoilerRelay, OUTPUT);
    pinMode(Pins::Pump1Relay, OUTPUT);
    pinMode(Pins::Pump2Relay, OUTPUT);
    pinMode(Pins::BoilerRelayError, INPUT);
    pinMode(Pins::Pump1RelayError, INPUT);
    pinMode(Pins::Pump2RelayError, INPUT);
    pinMode(Pins::Demand1NP, INPUT);
    pinMode(Pins::Demand2NP, INPUT);
}

void HeatingController::UpdateState(SystemState& state)
{
    state.pump1RelayRequested = state.demand1NP;
    state.pump2RelayRequested = state.demand2NP;

    state.boilerRelayRequested = state.pump1RelayRequested || state.pump2RelayRequested;
}