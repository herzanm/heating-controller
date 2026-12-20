#include "TimeController.h"

#include <Arduino.h>
#include <ctime>

namespace
{
constexpr char PragueTimezone[] =
    "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr char NtpServerPrimary[] = "pool.ntp.org";
constexpr char NtpServerSecondary[] = "time.google.com";
constexpr int MinimumValidYear = 2020 - 1900;
}

void TimeController::Initialize()
{
    ntpInitialized = false;
    hadWifiConnection = false;
    timeValid = false;
    waitingForSync = false;
    Serial.println("[Time] Waiting for synchronization");
}

void TimeController::Update(bool wifiConnected)
{
    if (wifiConnected)
    {
        if (!ntpInitialized || !hadWifiConnection)
        {
            configTzTime(
                PragueTimezone,
                NtpServerPrimary,
                NtpServerSecondary);
            ntpInitialized = true;
            waitingForSync = true;

            if (!timeValid)
            {
                Serial.println("[Time] NTP initialized");
            }
            else
            {
                Serial.println("[Time] Resynchronizing");
            }
        }
        hadWifiConnection = true;
    }
    else
    {
        hadWifiConnection = false;
    }

    time_t now = 0;
    struct tm localTime = {};
    time(&now);

    if (now > 0 && localtime_r(&now, &localTime) &&
        localTime.tm_year >= MinimumValidYear)
    {
        if (!timeValid)
        {
            timeValid = true;
            waitingForSync = false;
            Serial.println("[Time] Synchronized");
            Serial.printf(
                "[Time] Local time: %02d:%02d\n",
                localTime.tm_hour,
                localTime.tm_min);
        }
        else if (waitingForSync)
        {
            waitingForSync = false;
            Serial.println("[Time] Resynchronized");
            Serial.printf(
                "[Time] Local time: %02d:%02d\n",
                localTime.tm_hour,
                localTime.tm_min);
        }
    }
    else
    {
        timeValid = false;
    }
}

bool TimeController::IsTimeValid() const
{
    return timeValid;
}

bool TimeController::GetTime(uint8_t& hours, uint8_t& minutes) const
{
    if (!timeValid)
    {
        return false;
    }

    time_t now = 0;
    struct tm localTime = {};
    time(&now);

    if (now <= 0 || !localtime_r(&now, &localTime))
    {
        return false;
    }

    hours = static_cast<uint8_t>(localTime.tm_hour);
    minutes = static_cast<uint8_t>(localTime.tm_min);
    return true;
}
