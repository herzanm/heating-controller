#include <Arduino.h>

#include "config/Pins.h"
#include "models/SystemState.h"
#include "HeatingController.h"
#include "Relay.h"
#include "LED.h"
#include "Buttons.h"

HeatingController heatingController;
SystemState systemState;
Buttons buttons;
Relay boilerRelay(Pins::BoilerRelay, Pins::BoilerRelayError);
Relay pump1Relay(Pins::Pump1Relay, Pins::Pump1RelayError);
Relay pump2Relay(Pins::Pump2Relay, Pins::Pump2RelayError);
LED boilerOnLED(Pins::BoilerRunningLED);
LED boilerOffLED(Pins::BoilerIdleLED);
LED errorLED(Pins::ErrorLED);

void InitializePins()
{
  pinMode(Pins::Demand1NP, INPUT);
  pinMode(Pins::Demand2NP, INPUT);

  pinMode(Pins::DisplaySCL, OUTPUT);
  pinMode(Pins::DisplaySDA, OUTPUT);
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
  Serial.begin(115200);
  boilerRelay.Initialize();
  pump1Relay.Initialize();
  pump2Relay.Initialize();
  boilerOnLED.Initialize();
  boilerOffLED.Initialize();
  errorLED.Initialize();
  buttons.Initialize();
}

void loop()
{
  ReadInputs();
  heatingController.UpdateState(systemState);
  UpdateOutputs();
  UpdateLEDs();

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
}