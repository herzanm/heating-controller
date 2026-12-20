#pragma once

#include <cstdint>

class TimeController
{
public:
    void Initialize();
    void Update(bool wifiConnected);

    bool IsTimeValid() const;
    bool GetTime(uint8_t& hours, uint8_t& minutes) const;

private:
    bool ntpInitialized = false;
    bool hadWifiConnection = false;
    bool timeValid = false;
    bool waitingForSync = false;
};
