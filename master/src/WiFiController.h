#pragma once

#include <IPAddress.h>

class SystemConfig;

class WiFiController
{
public:
    void Initialize(const SystemConfig& config);
    void Update();

    bool IsConnected() const;
    IPAddress GetLocalIP() const;

private:
    void StartConnection();

    const SystemConfig* config = nullptr;
    unsigned long lastConnectionAttemptMs = 0;
    unsigned long connectionAttemptStartedMs = 0;
    bool connected = false;
    bool connectionAttemptActive = false;

    static constexpr unsigned long ReconnectIntervalMs = 10000;
    static constexpr unsigned long ConnectionAttemptTimeoutMs = 15000;
};
