#define BLYNK_TEMPLATE_ID "TMPL4nXLUKMEW"
#define BLYNK_TEMPLATE_NAME "HeatingController"
#define BLYNK_TIMEOUT_MS 1000UL
#define BLYNK_NO_DEFAULT_BANNER
#define NO_GLOBAL_BLYNK

#include <BlynkSimpleEsp32_SSL.h>

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <cstring>

#include "BlynkController.h"
#include "config/Secrets.h"

namespace
{
constexpr const char* BlynkServerHost = BLYNK_DEFAULT_DOMAIN;
constexpr uint16_t BlynkServerPort = BLYNK_DEFAULT_PORT_SSL;
constexpr uint32_t BlynkRetryIntervalMs = 10000;
constexpr uint32_t BlynkConnectTimeoutMs = 2000;
constexpr uint32_t TcpConnectTimeoutMs = 250;
constexpr uint32_t SocketReadTimeoutMs = 250;
constexpr uint32_t TlsHandshakeTimeoutSeconds = 1;
constexpr uint32_t FullRefreshIntervalMs = 300000;
constexpr uint32_t RemainingMinuteMs = 60000;
constexpr uint8_t VirtualPinCount = 8;

enum class TransportResult : uint8_t
{
    NotAttempted,
    DnsFailed,
    TcpFailed,
    TlsFailed,
    SecureConnected
};

class BoundedBlynkTransport
    : public BlynkArduinoClientGen<WiFiClientSecure>
{
    using Base = BlynkArduinoClientGen<WiFiClientSecure>;

public:
    explicit BoundedBlynkTransport(WiFiClientSecure& client)
        : Base(client)
    {
    }

    void setRootCA(const char* rootCA)
    {
        this->rootCA = rootCA;
        client->setCACert(rootCA);
    }

    bool connect()
    {
        lastResult = TransportResult::NotAttempted;
        lastErrorCode = 0;
        lastErrorText[0] = '\0';

        IPAddress address;
        const char* host = domain;
        if (host != nullptr)
        {
            const int dnsResult = Network.hostByName(host, address);
            if (dnsResult != 1)
            {
                Serial.println("[Blynk] DNS: failure");
                lastResult = TransportResult::DnsFailed;
                lastErrorCode = dnsResult;
                return false;
            }
            Serial.println("[Blynk] DNS: success");
        }
        else
        {
            address = addr;
        }

        client->setHandshakeTimeout(TlsHandshakeTimeoutSeconds);
        isConn = host != nullptr
                     ? client->connect(
                           address,
                           port,
                           host,
                           rootCA,
                           nullptr,
                           nullptr) == 1
                     : client->connect(address, port) == 1;
        if (isConn)
        {
            Serial.println("[Blynk] TCP connection: success");
            lastResult = TransportResult::SecureConnected;
            return true;
        }

        lastErrorCode = client->lastError(
            lastErrorText,
            sizeof(lastErrorText));
        if (lastErrorCode == -1)
        {
            WiFiClient tcpProbe;
            tcpProbe.setConnectionTimeout(TcpConnectTimeoutMs);
            const bool tcpReachable = tcpProbe.connect(address, port) == 1;
            tcpProbe.stop();
            Serial.printf(
                "[Blynk] TCP probe: %s\n",
                tcpReachable ? "success" : "failure");
            Serial.printf(
                "[Blynk] TCP connection: %s\n",
                tcpReachable ? "success" : "failure");
            lastResult = tcpReachable
                             ? TransportResult::TlsFailed
                             : TransportResult::TcpFailed;
        }
        else
        {
            lastResult = TransportResult::TlsFailed;
        }
        return false;
    }

    TransportResult GetLastResult() const
    {
        return lastResult;
    }

    int GetLastErrorCode() const
    {
        return lastErrorCode;
    }

    const char* GetLastErrorText() const
    {
        return lastErrorText;
    }

private:
    const char* rootCA = nullptr;
    TransportResult lastResult = TransportResult::NotAttempted;
    int lastErrorCode = 0;
    char lastErrorText[96] = {};
};

WiFiClientSecure blynkWifiClient;
BoundedBlynkTransport blynkTransport(blynkWifiClient);
BlynkWifi<BoundedBlynkTransport> BlynkRemote(blynkTransport);
BlynkController* activeBlynkController = nullptr;
}

BLYNK_WRITE(V0)
{
    if (activeBlynkController != nullptr)
    {
        activeBlynkController->EnqueueModeCommand(param.asStr());
    }
}

BLYNK_WRITE(V1)
{
    if (activeBlynkController != nullptr)
    {
        activeBlynkController->EnqueueManualDemandCommand(param.asStr());
    }
}

BlynkController::BlynkController(
    ControlService& controlService,
    const SystemConfig& config)
    : controlService(controlService),
      config(config)
{
}

void BlynkController::Initialize()
{
    activeBlynkController = this;
    initialized = true;

    const char* authToken = Secrets::BLYNK_AUTH_TOKEN;
    if (authToken == nullptr ||
        authToken[0] == '\0' ||
        std::strcmp(authToken, "YOUR_BLYNK_AUTH_TOKEN") == 0)
    {
        Serial.println("[Blynk] Auth token not configured");
        return;
    }

    blynkWifiClient.setConnectionTimeout(TcpConnectTimeoutMs);
    blynkWifiClient.setTimeout(SocketReadTimeoutMs);
    BlynkRemote.config(
        authToken,
        BlynkServerHost,
        BlynkServerPort);
    Serial.printf("[Blynk] Host: %s\n", BlynkServerHost);
    Serial.printf(
        "[Blynk] Port: %u\n",
        static_cast<unsigned int>(BlynkServerPort));
    enabled = true;
}

void BlynkController::Update(SystemState& state, uint32_t now)
{
    if (!initialized || !enabled)
    {
        return;
    }

    if (!state.wifiConnected)
    {
        if (cloudWasConnected || BlynkRemote.connected())
        {
            BlynkRemote.disconnect();
            Serial.println("[Blynk] Disconnected");
        }

        cloudWasConnected = false;
        wifiWasConnected = false;
        hasConnectAttempt = false;
        publishedStateValid = false;
        forceFullPublish = true;
        ClearPendingCommands();
        return;
    }

    if (!wifiWasConnected)
    {
        wifiWasConnected = true;
        hasConnectAttempt = false;
    }

    if (BlynkRemote.connected())
    {
        BlynkRemote.run();
        if (!BlynkRemote.connected())
        {
            if (cloudWasConnected)
            {
                Serial.println("[Blynk] Disconnected");
            }
            cloudWasConnected = false;
            hasConnectAttempt = true;
            lastConnectAttemptMs = now;
            publishedStateValid = false;
            forceFullPublish = true;
            ClearPendingCommands();
            return;
        }

        if (!cloudWasConnected)
        {
            cloudWasConnected = true;
            ClearPendingCommands();
            forceFullPublish = true;
            Serial.println("[Blynk] Connected");
        }

        ProcessPendingCommands(state, now);
        PublishState(state, now, forceFullPublish || commandRejected);
        forceFullPublish = false;
        commandRejected = false;
        pendingRejectionReason = RejectionReason::InvalidValue;
        return;
    }

    if (cloudWasConnected)
    {
        cloudWasConnected = false;
        publishedStateValid = false;
        forceFullPublish = true;
        ClearPendingCommands();
        Serial.println("[Blynk] Disconnected");
        lastConnectAttemptMs = now;
        hasConnectAttempt = true;
        return;
    }

    if (authenticationFailed)
    {
        return;
    }

    if (hasConnectAttempt &&
        static_cast<uint32_t>(now - lastConnectAttemptMs) <
            BlynkRetryIntervalMs)
    {
        return;
    }

    hasConnectAttempt = true;
    lastConnectAttemptMs = now;
    Serial.println("[Blynk] Connecting");

    // The library's hostname resolution is synchronous and has no timeout.
    const uint32_t attemptStartedMs = static_cast<uint32_t>(millis());
    if (!BlynkRemote.connect(BlynkConnectTimeoutMs))
    {
        const uint32_t attemptElapsedMs =
            static_cast<uint32_t>(millis()) - attemptStartedMs;
        if (BlynkRemote.isTokenInvalid())
        {
            authenticationFailed = true;
            Serial.printf(
                "[Blynk] Authentication failed after %lu ms (server rejected token)\n",
                static_cast<unsigned long>(attemptElapsedMs));
        }
        else
        {
            switch (blynkTransport.GetLastResult())
            {
            case TransportResult::DnsFailed:
                Serial.printf(
                    "[Blynk] DNS resolution failed after %lu ms (error %d)\n",
                    static_cast<unsigned long>(attemptElapsedMs),
                    blynkTransport.GetLastErrorCode());
                break;
            case TransportResult::TcpFailed:
                Serial.printf(
                    "[Blynk] TCP connection failed after %lu ms\n",
                    static_cast<unsigned long>(attemptElapsedMs));
                break;
            case TransportResult::TlsFailed:
                Serial.printf(
                    "[Blynk] TLS handshake failed after %lu ms (error %d: %s)\n",
                    static_cast<unsigned long>(attemptElapsedMs),
                    blynkTransport.GetLastErrorCode(),
                    blynkTransport.GetLastErrorText());
                break;
            case TransportResult::SecureConnected:
                Serial.printf(
                    "[Blynk] Protocol connection failed after %lu ms (login was not accepted)\n",
                    static_cast<unsigned long>(attemptElapsedMs));
                break;
            case TransportResult::NotAttempted:
                Serial.printf(
                    "[Blynk] Protocol connection failed after %lu ms (transport was not attempted)\n",
                    static_cast<unsigned long>(attemptElapsedMs));
                break;
            }
        }
        BlynkRemote.disconnect();
        return;
    }

    const uint32_t attemptElapsedMs =
        static_cast<uint32_t>(millis()) - attemptStartedMs;
    cloudWasConnected = true;
    ClearPendingCommands();
    forceFullPublish = true;
    Serial.printf(
        "[Blynk] Connected after %lu ms\n",
        static_cast<unsigned long>(attemptElapsedMs));
    PublishState(state, now, true);
    forceFullPublish = false;
}

bool BlynkController::EnqueueModeCommand(const char* value)
{
    return EnqueueCommand(CommandType::Mode, value);
}

bool BlynkController::EnqueueManualDemandCommand(const char* value)
{
    return EnqueueCommand(CommandType::ManualDemand, value);
}

bool BlynkController::EnqueueCommand(CommandType type, const char* value)
{
    if (value == nullptr)
    {
        MarkCommandRejected(RejectionReason::InvalidValue);
        return false;
    }

    bool requestedValue;
    if (std::strcmp(value, "0") == 0)
    {
        requestedValue = false;
    }
    else if (std::strcmp(value, "1") == 0)
    {
        requestedValue = true;
    }
    else
    {
        MarkCommandRejected(RejectionReason::InvalidValue);
        return false;
    }

    if (queueCount >= CommandQueueCapacity)
    {
        MarkCommandRejected(RejectionReason::QueueFull);
        return false;
    }

    const uint8_t tail =
        static_cast<uint8_t>((queueHead + queueCount) % CommandQueueCapacity);
    commandQueue[tail] = {type, requestedValue};
    ++queueCount;
    return true;
}

void BlynkController::MarkCommandRejected(RejectionReason reason)
{
    commandRejected = true;
    pendingRejectionReason = reason;
}

void BlynkController::ProcessPendingCommands(
    SystemState& state,
    uint32_t now)
{
    while (queueCount > 0)
    {
        const RemoteCommand command = commandQueue[queueHead];
        queueHead = static_cast<uint8_t>(
            (queueHead + 1) % CommandQueueCapacity);
        --queueCount;

        bool accepted = false;
        bool changed = false;
        if (command.type == CommandType::Mode)
        {
            const SystemMode requestedMode =
                command.value ? SystemMode::Manual : SystemMode::Auto;
            changed = state.mode1NP != requestedMode;
            accepted =
                controlService.SetMode1NP(state, requestedMode, now);
            if (accepted && changed)
            {
                Serial.printf(
                    "[Blynk] Mode 1NP -> %s\n",
                    command.value ? "MANUAL" : "AUTO");
            }
        }
        else
        {
            changed = state.manualDemand1NP != command.value;
            accepted =
                controlService.SetManualDemand1NP(state, command.value, now);
            if (accepted && changed)
            {
                Serial.printf(
                    "[Blynk] Manual Demand 1NP -> %s\n",
                    command.value ? "ON" : "OFF");
            }
        }

        if (!accepted)
        {
            commandRejected = true;
            pendingRejectionReason =
                state.mode1NP == SystemMode::Auto &&
                        command.type == CommandType::ManualDemand
                    ? RejectionReason::AutoMode
                    : RejectionReason::InvalidState;
        }
    }

    if (commandRejected)
    {
        switch (pendingRejectionReason)
        {
        case RejectionReason::InvalidValue:
            Serial.println("[Blynk] Command rejected: invalid value");
            break;
        case RejectionReason::QueueFull:
            Serial.println("[Blynk] Command rejected: queue full");
            break;
        case RejectionReason::AutoMode:
            Serial.println("[Blynk] Command rejected: AUTO mode");
            break;
        case RejectionReason::InvalidState:
            Serial.println("[Blynk] Command rejected: invalid state");
            break;
        }
    }
}

void BlynkController::PublishState(
    const SystemState& state,
    uint32_t now,
    bool forceFull)
{
    int32_t values[VirtualPinCount] = {};
    values[0] = state.mode1NP == SystemMode::Manual ? 1 : 0;
    values[1] = state.manualDemand1NP ? 1 : 0;
    values[2] = state.demand1NP ? 1 : 0;
    values[3] = state.demand2NP ? 1 : 0;
    values[4] = state.boilerRelayRequested ? 1 : 0;
    values[5] = state.pump1RelayRequested ? 1 : 0;
    values[6] = state.pump2RelayRequested ? 1 : 0;
    values[7] = GetManualRemainingMinutes(state, now);

    const bool refreshDue =
        !hasFullRefresh ||
        static_cast<uint32_t>(now - lastFullRefreshMs) >=
            FullRefreshIntervalMs;
    const bool fullPublish =
        forceFull || !publishedStateValid || refreshDue;

    for (uint8_t pin = 0; pin < VirtualPinCount; ++pin)
    {
        if (fullPublish || values[pin] != lastPublishedValues[pin])
        {
            BlynkRemote.virtualWrite(pin, values[pin]);
            lastPublishedValues[pin] = values[pin];
        }
    }

    publishedStateValid = true;
    if (fullPublish)
    {
        lastFullRefreshMs = now;
        hasFullRefresh = true;
    }
}

void BlynkController::ClearPendingCommands()
{
    queueHead = 0;
    queueCount = 0;
    commandRejected = false;
    pendingRejectionReason = RejectionReason::InvalidValue;
}

uint16_t BlynkController::GetManualRemainingMinutes(
    const SystemState& state,
    uint32_t now) const
{
    if (state.mode1NP != SystemMode::Manual)
    {
        return 0;
    }

    const uint32_t elapsedMs = now - state.manualStart1NP;
    const uint64_t timeoutMs =
        static_cast<uint64_t>(config.manualModeTimeoutSec) * 1000ULL;
    if (static_cast<uint64_t>(elapsedMs) >= timeoutMs)
    {
        return 0;
    }

    const uint64_t remainingMs = timeoutMs - elapsedMs;
    uint64_t remainingMinutes =
        (remainingMs + RemainingMinuteMs - 1) / RemainingMinuteMs;
    if (remainingMinutes > 240)
    {
        remainingMinutes = 240;
    }
    return static_cast<uint16_t>(remainingMinutes);
}
