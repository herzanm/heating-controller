#include <Arduino.h>

#include "HeatingController.h"
#include "config/Pins.h"

void HeatingController::UpdateState(SystemState& state)
{
    const bool effectiveDemand1NP =
        state.mode1NP == SystemMode::Manual
            ? state.manualDemand1NP
            : state.demand1NP;

    state.pump1RelayRequested = effectiveDemand1NP;
    state.pump2RelayRequested = state.demand2NP;

    state.boilerRelayRequested = state.pump1RelayRequested || state.pump2RelayRequested;
}