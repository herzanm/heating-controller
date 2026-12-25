#include <Arduino.h>

#include "config/Pins.h"
#include "config/SystemConfig.h"
#include "models/SystemState.h"
#include "HeatingController.h"
#include "ControlService.h"
#include "BlynkController.h"
#include "Relay.h"
#include "LED.h"
#include "Buttons.h"
#include "Display.h"
#include "MenuController.h"
#include "WiFiController.h"
#include "TimeController.h"

HeatingController heatingController;
SystemState systemState;
SystemConfig systemConfig;
ControlService controlService(systemConfig);
BlynkController blynkController(controlService, systemConfig);
Buttons buttons;
Display display;
MenuController menuController;
WiFiController wifiController;
TimeController timeController;
Relay boilerRelay(Pins::BoilerRelay, Pins::BoilerRelayError);
Relay pump1Relay(Pins::Pump1Relay, Pins::Pump1RelayError);
Relay pump2Relay(Pins::Pump2Relay, Pins::Pump2RelayError);
LED boilerOnLED(Pins::BoilerRunningLED);
LED boilerOffLED(Pins::BoilerIdleLED);
LED errorLED(Pins::ErrorLED);
unsigned long lastDisplayUpdate = 0;

constexpr unsigned long DisplayRefreshIntervalMs = 200;

void InitializePins()
{
  pinMode(Pins::Demand1NP, INPUT);
  pinMode(Pins::Demand2NP, INPUT);
}

void ReadInputs()
{
  systemState.demand1NP = digitalRead(Pins::Demand1NP) == HIGH;

  systemState.demand2NP = digitalRead(Pins::Demand2NP) == HIGH;
}

void UpdateOutputs()
{
  if (systemState.boilerRelayRequested)
  {
    boilerRelay.TurnOn();
  }
  else
  {
    boilerRelay.TurnOff();
  }

  if (systemState.pump1RelayRequested)
  {
    pump1Relay.TurnOn();
  }
  else
  {
    pump1Relay.TurnOff();
  }

  if (systemState.pump2RelayRequested)
  {
    pump2Relay.TurnOn();
  }
  else
  {
    pump2Relay.TurnOff();
  }
}

void UpdateLEDs()
{
  // Boiler LEDs indicate the requested state, not verified relay feedback.
  boilerOnLED.SetState(systemState.boilerRelayRequested);
  boilerOffLED.SetState(!systemState.boilerRelayRequested);

  // Fault detection is not implemented; an OFF error LED does not mean fault-free.
  errorLED.TurnOff();
}

void setup()
{
  InitializePins();
  controlService.Initialize(systemState);
  Serial.begin(115200);
  boilerRelay.Initialize();
  pump1Relay.Initialize();
  pump2Relay.Initialize();
  boilerOnLED.Initialize();
  boilerOffLED.Initialize();
  errorLED.Initialize();
  buttons.Initialize();
  menuController.Initialize(systemConfig.menuInactivityTimeoutMs);
  display.Initialize();
  wifiController.Initialize(systemConfig);
  timeController.Initialize();
  blynkController.Initialize();
}

void loop()
{
  ReadInputs();
  const uint32_t controlNow = static_cast<uint32_t>(millis());
  controlService.Update(systemState, controlNow);
  heatingController.UpdateState(systemState);
  UpdateOutputs();
  UpdateLEDs();
  wifiController.Update();
  systemState.wifiConnected = wifiController.IsConnected();
  timeController.Update(systemState.wifiConnected);

  buttons.Update();

  const Button pressed = buttons.ConsumePressed();
  switch (pressed)
  {
  case Button::Up:
    Serial.println("UP");
    break;
  case Button::Down:
    Serial.println("DOWN");
    break;
  case Button::Ok:
    Serial.println("OK");
    break;
  case Button::Back:
    Serial.println("BACK");
    break;
  case Button::None:
    break;
  }

  menuController.HandleButton(
      pressed,
      systemState,
      controlService,
      static_cast<uint32_t>(millis()));

  const unsigned long now = millis();
  menuController.Update(static_cast<uint32_t>(now));
  if (now - lastDisplayUpdate >= DisplayRefreshIntervalMs)
  {
    lastDisplayUpdate = now;
    char timeText[6] = "--:--";
    uint8_t hours = 0;
    uint8_t minutes = 0;
    if (timeController.GetTime(hours, minutes))
    {
      timeText[0] = '0' + (hours / 10);
      timeText[1] = '0' + (hours % 10);
      timeText[2] = ':';
      timeText[3] = '0' + (minutes / 10);
      timeText[4] = '0' + (minutes % 10);
      timeText[5] = '\0';
    }

    if (menuController.IsHome())
    {
      display.DrawHomeScreen(systemState, timeText);
    }
    else
    {
      const MenuViewModel viewModel =
          menuController.GetViewModel(
              millis() / 1000UL,
              systemState);
      display.DrawMenu(systemState, viewModel, timeText);
    }
  }

  blynkController.Update(
      systemState,
      static_cast<uint32_t>(millis()));
}