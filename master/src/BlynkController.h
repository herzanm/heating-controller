#pragma once

#include <cstdint>

#include "ControlService.h"
#include "config/SystemConfig.h"
#include "models/SystemState.h"

class BlynkController
{
public:
    BlynkController(
        ControlService& controlService,
        const SystemConfig& config);

    void Initialize();
    void Update(SystemState& state, uint32_t now);

    bool EnqueueModeCommand(const char* value);
    bool EnqueueManualDemandCommand(const char* value);

private:
    enum class CommandType : uint8_t
    {
        Mode,
        ManualDemand
    };

    enum class RejectionReason : uint8_t
    {
        InvalidValue,
        QueueFull,
        AutoMode,
        InvalidState
    };

    struct RemoteCommand
    {
        CommandType type;
        bool value;
    };

    static constexpr uint8_t CommandQueueCapacity = 4;

    bool EnqueueCommand(CommandType type, const char* value);
    void MarkCommandRejected(RejectionReason reason);
    void ProcessPendingCommands(SystemState& state, uint32_t now);
    void PublishState(const SystemState& state, uint32_t now, bool forceFull);
    void ClearPendingCommands();
    uint16_t GetManualRemainingMinutes(
        const SystemState& state,
        uint32_t now) const;

    ControlService& controlService;
    const SystemConfig& config;
    RemoteCommand commandQueue[CommandQueueCapacity] = {};
    uint8_t queueHead = 0;
    uint8_t queueCount = 0;
    RejectionReason pendingRejectionReason = RejectionReason::InvalidValue;
    bool commandRejected = false;
    bool initialized = false;
    bool enabled = false;
    bool wifiWasConnected = false;
    bool cloudWasConnected = false;
    bool hasConnectAttempt = false;
    bool authenticationFailed = false;
    bool publishedStateValid = false;
    bool forceFullPublish = true;
    bool hasFullRefresh = false;
    uint32_t lastConnectAttemptMs = 0;
    uint32_t lastFullRefreshMs = 0;
    int32_t lastPublishedValues[8] = {};
};
