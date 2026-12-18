#include <Arduino.h>

#include "HeatingController.h"
#include "config/Pins.h"

void HeatingController::UpdateState(SystemState& state)
{
    state.pump1RelayRequested = state.demand1NP;
    state.pump2RelayRequested = state.demand2NP;

    state.boilerRelayRequested = state.pump1RelayRequested || state.pump2RelayRequested;
}