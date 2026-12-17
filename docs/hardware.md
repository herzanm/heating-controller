# Hardware Documentation

---

# MASTER

## Controller

ESP32 DevKit

Responsibilities:

- Heating logic
- Boiler control
- Pump control
- User interface
- Communication

---

## Inputs

### Ground Floor Heating Demand

Signal Source:

Thermostat receiver

Function:

Indicates heating demand from 1NP.

---

### Upper Floor Heating Demand

Signal Source:

KL08 controller

Function:

Indicates heating demand from 2NP.

---

## Outputs

### Boiler Relay

Function:

Starts boiler operation.

---

### Pump 1 Relay

Function:

Controls ground floor circulation pump.

---

### Pump 2 Relay

Function:

Controls upper floor circulation pump.

---

## User Interface

### OLED Display

Display Type:

SSD1306

Connection:

I2C

Pin assignments:

Use `master/include/config/Pins.h` as the source of truth. This document does not duplicate
GPIO numbers.

---

### Keypad

Buttons:

- UP
- DOWN
- OK
- BACK

Configuration:

The keypad wiring must be documented as either a 2x2 matrix or four direct inputs.
Record the final wiring in `master/include/config/Pins.h` and keep this hardware document
limited to the role and electrical requirements of the buttons.

---

## Status LEDs

Current LEDs:

- Boiler ON
- Boiler OFF
- Error

Future:

- WiFi status
- Slave status

---

# SLAVE

## Controller

ESP32-C3 SuperMini

Responsibilities:

- Relay switching
- Feedback monitoring

---

## Relay Outputs

Relay 1

Circuit Control

---

Relay 2

Circuit Control

---

Relay 3

Circuit Control

---

Relay 4

Circuit Control

---

## Feedback Inputs

Feedback 1

Relay state verification

---

Feedback 2

Relay state verification

---

Feedback 3

Relay state verification

---

Feedback 4

Relay state verification

---

# Communication

Protocol:

ESP-NOW

Topology:

MASTER
↔
SLAVE

---

# Pin Definitions

Source of truth:

```cpp
Pins.h
```

This document describes hardware roles and electrical expectations but does not duplicate
GPIO assignments. Pins must only be maintained in `master/include/config/Pins.h` and
`slave/include/config/Pins.h`.

---

# Relay Electrical and Feedback Requirements

For every relay output, the firmware must document and test:

- active-high or active-low output polarity
- active-high or active-low feedback polarity
- expected feedback state while the relay is OFF
- expected feedback state while the relay is ON
- relay switching delay
- debounce time and mismatch threshold
- pull-up or pull-down configuration for each feedback input

Relay feedback inputs must represent actual relay or contact state. An output pin state
must not be used as a substitute for feedback.

Boot and reset behavior of relay boards must be verified because GPIO levels during ESP32
startup can activate or deactivate relays. Hardware or board-level default states must be
chosen to keep boiler and pump outputs OFF unless deliberately enabled.

Before energizing heating loads, verify:

- feedback wiring
- relay board supply voltage
- optocoupler or transistor polarity
- isolation between ESP32 logic and mains loads
- maximum switching current

---

# SLAVE GPIO and Startup

The ESP32-C3 SuperMini must not hardcode GPIO numbers outside `slave/include/config/Pins.h`.

GPIO assignments must be checked against:

- C3 boot and strapping pins
- USB-JTAG pins
- flash pins
- existing board modules
- relay and feedback electrical loads

The SLAVE must drive all relay outputs OFF during setup before enabling ESP-NOW or processing
commands. GPIO 8 must not be used as an undocumented standalone test output.

---

# Keypad

The hardware must use one consistent keypad description:

- 2x2 matrix keypad with row and column wiring, or
- four direct button inputs.

The final design and pin wiring must be recorded in `Pins.h` and in this document. The
button names must match the firmware names:

- UP
- DOWN
- OK
- BACK