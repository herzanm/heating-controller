#include "ControlService.h"

ControlService::ControlService(const SystemConfig& config)
    : config(config)
{
}

void ControlService::Initialize(SystemState& state)
{
    state.mode1NP = SystemMode::Auto;
    state.manualDemand1NP = false;
    state.manualStart1NP = 0;
}

bool ControlService::SetMode1NP(
    SystemState& state,
    SystemMode mode,
    uint32_t now)
{
    if (mode != SystemMode::Auto && mode != SystemMode::Manual)
    {
        return false;
    }

    if (mode == SystemMode::Manual)
    {
        if (state.mode1NP == SystemMode::Manual)
        {
            return true;
        }

        state.manualDemand1NP = state.demand1NP;
        state.mode1NP = SystemMode::Manual;
        state.manualStart1NP = now;
        return true;
    }

    state.mode1NP = SystemMode::Auto;
    state.manualDemand1NP = false;
    state.manualStart1NP = 0;
    return true;
}

bool ControlService::SetManualDemand1NP(
    SystemState& state,
    bool demand,
    uint32_t now)
{
    if (state.mode1NP != SystemMode::Manual)
    {
        return false;
    }

    if (state.manualDemand1NP == demand)
    {
        return true;
    }

    if (demand)
    {
        state.manualStart1NP = now;
    }

    state.manualDemand1NP = demand;
    return true;
}

void ControlService::Update(SystemState& state, uint32_t now)
{
    if (state.mode1NP != SystemMode::Manual)
    {
        return;
    }

    const uint32_t elapsed = now - state.manualStart1NP;
    const uint64_t timeoutMs =
        static_cast<uint64_t>(config.manualModeTimeoutSec) * 1000ULL;
    if (static_cast<uint64_t>(elapsed) >= timeoutMs)
    {
        SetMode1NP(state, SystemMode::Auto, now);
    }
}
