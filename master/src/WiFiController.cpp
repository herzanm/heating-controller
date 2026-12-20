#include "WiFiController.h"

#include <Arduino.h>
#include <WiFi.h>

#include "config/SystemConfig.h"

void WiFiController::Initialize(const SystemConfig& systemConfig)
{
    config = &systemConfig;
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.mode(WIFI_STA);
    // Future ESP-NOW peers must use the station WiFi channel selected by the AP.

    Serial.println("[WiFi] Initializing station");
    StartConnection();
}

void WiFiController::Update()
{
    const bool currentlyConnected =
        WiFi.status() == WL_CONNECTED;

    if (currentlyConnected)
    {
        if (!connected)
        {
            connected = true;
            connectionAttemptActive = false;
            Serial.println("[WiFi] Connected");
            Serial.print("[WiFi] IP: ");
            Serial.println(WiFi.localIP());
        }
        return;
    }

    if (connected)
    {
        connected = false;
        connectionAttemptActive = false;
        lastConnectionAttemptMs = millis();
        Serial.println("[WiFi] Disconnected");
    }

    if (connectionAttemptActive)
    {
        const unsigned long attemptElapsedMs =
            millis() - connectionAttemptStartedMs;
        if (attemptElapsedMs >= ConnectionAttemptTimeoutMs)
        {
            WiFi.disconnect(false, false);
            connectionAttemptActive = false;
            lastConnectionAttemptMs = millis();
        }
        return;
    }

    if (config != nullptr)
    {
        const unsigned long sinceLastAttemptMs =
            millis() - lastConnectionAttemptMs;
        if (lastConnectionAttemptMs == 0 ||
            sinceLastAttemptMs >= ReconnectIntervalMs)
        {
            Serial.println("[WiFi] Reconnecting...");
            StartConnection();
        }
    }
}

bool WiFiController::IsConnected() const
{
    return connected;
}

IPAddress WiFiController::GetLocalIP() const
{
    return WiFi.localIP();
}

void WiFiController::StartConnection()
{
    if (config == nullptr)
    {
        return;
    }

    const unsigned long now = millis();
    WiFi.begin(config->WIFI_SSID, config->WIFI_PASSWORD);
    lastConnectionAttemptMs = now;
    connectionAttemptStartedMs = now;
    connectionAttemptActive = true;
    Serial.println("[WiFi] Connecting...");
}
