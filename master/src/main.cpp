#include <Arduino.h>

#include "config/Pins.h"
#include "models/SystemState.h"
#include "HeatingController.h"
#include "Relay.h"

HeatingController heatingController;
SystemState systemState;
Relay boilerRelay(Pins::BoilerRelay, Pins::BoilerRelayError);
Relay pump1Relay(Pins::Pump1Relay, Pins::Pump1RelayError);
Relay pump2Relay(Pins::Pump2Relay, Pins::Pump2RelayError);

void InitializePins()
{
  pinMode(Pins::BoilerIdleLED, OUTPUT);
  pinMode(Pins::BoilerRunningLED, OUTPUT);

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

void setup()
{
  InitializePins();
  Serial.begin(115200);
  boilerRelay.Initialize();
  pump1Relay.Initialize();
  pump2Relay.Initialize();
}

void loop()
{
  ReadInputs();
  heatingController.UpdateState(systemState);
  UpdateOutputs();
}