#pragma once

#include <cstdint>

#include "config/SystemConfig.h"
#include "models/SystemState.h"

class ControlService
{
public:
    explicit ControlService(const SystemConfig& config);

    void Initialize(SystemState& state);

    // Returns true when the request is valid and accepted. Repeated requests
    // are accepted without restarting the MANUAL timeout.
    bool SetMode1NP(SystemState& state, SystemMode mode, uint32_t now);

    // Manual demand can only be changed in MANUAL mode.
    bool SetManualDemand1NP(SystemState& state, bool demand, uint32_t now);

    void Update(SystemState& state, uint32_t now);

private:
    const SystemConfig& config;
};
