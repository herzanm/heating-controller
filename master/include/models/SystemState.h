#pragma once

#include "SystemModes.h"

struct CircuitState
{
    bool requestedHeating = false;
    bool relayState = false;
};

struct SystemState
{
    // Inputs
    bool demand1NP = false;
    bool demand2NP = false;

    // Outputs
    bool boilerRelayRequested = false;
    bool pump1RelayRequested = false;
    bool pump2RelayRequested = false;

    // Slave
    bool slaveConnected = false;

    CircuitState circuitBedroom;
    CircuitState circuitKidsroom;
    CircuitState circuitOffice;
    CircuitState circuitBathroom;

    // System
    SystemMode mode1NP = SystemMode::Auto;
    SystemMode mode2NP = SystemMode::Auto;
    bool manualDemand1NP = false;
    uint32_t manualStart1NP = 0;
    bool wifiConnected = false;

    unsigned long uptimeSeconds = 0;
};