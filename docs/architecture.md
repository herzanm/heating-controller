# Heating Controller Architecture

## Purpose

Heating Controller is a custom ESP32-based heating control system.

The goal is to create a reliable, maintainable and fault-tolerant heating control unit that can:

- control boiler operation
- control heating circulation pumps
- monitor heating demands
- support manual override mode
- provide local OLED UI
- provide future web/mobile interface
- support distributed I/O using ESP-NOW

The system must continue operating even if WiFi or Internet become unavailable.

---

# Hardware Overview

## MASTER Unit

Hardware:

- ESP32 DevKit
- SSD1306 OLED display
- 2x2 keypad
- Boiler relay
- Pump 1 relay
- Pump 2 relay
- Status LEDs
- WiFi connection
- ESP-NOW communication

Responsibilities:

- decide when heating should run
- control boiler
- control pumps
- monitor demand inputs
- communicate with slave units
- provide local GUI
- provide remote access through Blynk Cloud

MASTER contains all business logic.

---

## SLAVE Unit

Hardware:

- ESP32-C3 SuperMini
- 4-channel relay board
- 4 feedback inputs

Responsibilities:

- relay switching
- relay status reporting
- receive commands from MASTER

SLAVE contains no heating logic.

SLAVE acts as a remote I/O module only.

---

# Heating System

## Ground Floor (1NP)

One thermostat controls the entire floor.

Signal flow:

Thermostat
→ Receiver
→ MASTER demand input

Logic:

Demand active:

- Boiler ON
- Pump 1 ON

Demand inactive:

- Boiler OFF (if no other demand exists)
- Pump 1 OFF

---

## Upper Floor (2NP)

Four independent heating circuits.

Each room thermostat controls its own circuit through KL08.

MASTER receives overall heating demand from KL08.

Logic:

Demand active:

- Boiler ON
- Pump 2 ON

Demand inactive:

- Boiler OFF (if no other demand exists)
- Pump 2 OFF

---

# Boiler Logic

Current logic:

```cpp
boiler = demand1NP || demand2NP;
```

Meaning:

If any floor requests heating:

```cpp
boiler = true;
```

Otherwise:

```cpp
boiler = false;
```

---

# Per-Floor System Modes

Each floor has its own operating mode in `SystemState`:

```cpp
SystemMode mode1NP = SystemMode::Auto;
SystemMode mode2NP = SystemMode::Auto;
```

Both modes start in AUTO after every reboot. The current MASTER implementation supports
1NP MANUAL mode through `ControlService`; 2NP remains in AUTO.

## AUTO

The corresponding physical thermostat demand controls the floor.

## MANUAL

The user controls 1NP demand independently of its thermostat. When entering MANUAL,
`ControlService` copies the current physical demand into `manualDemand1NP`; the user can
then turn that demand ON or OFF. Returning to AUTO clears the manual demand and restores
physical thermostat control. The same service owns transition validation and timeout
expiration so local and future remote interfaces can share control behavior.

2NP manual control will be implemented later with SLAVE integration. Neither floor's
mode may directly control the shared boiler or pump relays; HeatingController remains
responsible for deriving outputs.

---

# Manual Mode Timeout

The 1NP MANUAL mode timeout uses `SystemConfig::manualModeTimeoutSec`:

```cpp
14400 seconds
```

(4 hours). `ControlService` tracks elapsed time using the existing
`SystemState::manualStart1NP` timestamp and wrap-safe unsigned `millis()` subtraction.
Turning manual demand ON restarts the timeout; turning it OFF does not. Menu activity
and physical thermostat changes do not affect it. 2NP timeout behavior is not implemented.

---

# Fault Detection

Relays have feedback inputs.

Every relay contains:

- control output
- feedback input

Fault detection must compare:

```cpp
requested state
```

versus

```cpp
actual relay state
```

Example:

Requested = ON

Actual = OFF

→ relay fault

## Relay State Model

Each relay must keep two independent values:

- `requestedState`: the state requested by MASTER
- `actualState`: the measured relay feedback state

The relay abstraction must define feedback polarity explicitly. Firmware must compare the
requested state with the actual state rather than treating a HIGH or LOW feedback value as
an error by itself.

Feedback should be debounced before a mismatch produces a fault. The implementation must
account for relay switching delay and must not generate a fault during the normal transition
between states.

---

# Startup and Communication Safety

Heating outputs must have a defined and fail-safe state during startup, reset, brownout,
watchdog recovery and loss of communication.

The initial target state for boiler and pump relays must be OFF. The SLAVE must also keep
all circuit relays OFF until it receives a valid command from MASTER.

On loss of ESP-NOW communication, MASTER must stop heating outputs or enter another
documented, conservative state. MASTER must not continue indefinitely with stale slave
circuit state.

If relay feedback is unavailable or invalid, the affected relay must be considered faulty.
Fault handling must prevent the system from reporting the relay as ON when it cannot verify
its actual state.

---

# Boiler and Pump Sequencing

Boiler and pump changes must follow a single, documented sequence:

1. Activate the required circulation pump.
2. Activate the boiler.
3. On shutdown, deactivate the boiler.
4. Then apply any configured pump post-run time.

Minimum boiler ON and OFF times must be implemented consistently or clearly marked as
not implemented. Pump post-run behavior must be explicitly configured before use.

In each floor's AUTO mode, its physical thermostat or KL08 demand remains the source of
truth. Each floor's MANUAL demand must expire independently after `14400` seconds and
return that floor to AUTO behavior.

---

# ESP-NOW Protocol

ESP-NOW communication is local-only and must not be required for the basic heating logic
to remain structurally independent of WiFi or Internet availability.

The protocol must document:

- packet format and schema version
- MASTER-to-SLAVE relay command packets
- SLAVE-to-MASTER status and relay feedback packets
- heartbeat interval
- peer discovery and peer registration
- stale-data timeout
- packet validation
- retransmission or acknowledgement responsibility
- behavior on invalid, duplicate or outdated packets

MASTER must track the last valid status time from each slave. A slave whose status is stale
must be marked disconnected and all dependent circuit outputs must enter the fail-safe
state.

The first implementation should use one MASTER and one SLAVE peer. Multiple slave units
may be supported later without changing MASTER heating decisions.

---

# Communication Architecture

MASTER ↔ SLAVE

Protocol:

```text
ESP-NOW
```

Reason:

- independent of WiFi infrastructure
- low latency
- high reliability
- no router dependency

---

# WiFi Usage

WiFi is used only for:

- Blynk Cloud monitoring and remote control
- future web interface

Heating operation must not depend on WiFi.

`BlynkController` uses the connection managed by `WiFiController` and delegates
remote 1NP commands to `ControlService`. Cloud state is not restored on connection;
the MASTER publishes its current state instead. Loss of WiFi or Blynk Cloud must not
change local heating behavior.

System must continue operating when:

- WiFi is disconnected
- Internet is unavailable
- router is offline

---

# Software Architecture

## MASTER

```text
master/
│
├── src/
│
├── include/
│   ├── config/
│   └── models/
│
└── lib/
```

---

## SLAVE

```text
slave/
│
├── src/
│
├── include/
│   └── config/
│
└── lib/
```

---

# Configuration

Hardware definitions belong only in:

```cpp
Pins.h
```

Pin numbers must never be hardcoded elsewhere.

---

# Current Models

## CircuitState

```cpp
struct CircuitState
{
    bool requestedHeating = false;
    bool relayState = false;
};
```

requestedHeating

Represents heating request.

relayState

Represents actual measured output state.

---

## SystemState

Contains runtime information only.

Examples:

- demand states
- relay states
- relay requested states
- relay actual states
- relay fault states
- connection status
- independent `mode1NP` and `mode2NP` operating modes
- slave last-seen time
- manual mode expiry time
- uptime

SystemState must never contain configuration.

---

## SystemConfig

Contains configurable values only.

Examples:

- timeout values
- display settings
- WiFi credentials
- future user settings

SystemConfig must never contain runtime state.

Persistent configuration values must be validated on startup. Invalid or missing values
must use documented defaults. Runtime state such as mode expiry, demand, feedback,
connectivity and fault history must never be stored in SystemConfig.

---

# OLED GUI

## Home Screen

```text
AUT|AUT    --:--       WiFi icon  Slave icon
--------------------------------------------
1NP        ON/OFF
2NP        ON/OFF
BOILER     ON/OFF
PUMP1      ON/OFF
PUMP2      ON/OFF
```

The time remains `--:--` until a real clock source is available. The connection icons
are crossed out while WiFi or the SLAVE is disconnected. Boiler and pump values show
requested states, not verified relay feedback.

The status mode text shows the independent 1NP and 2NP modes in that order.

---

## Main Menu

```text
> MANUAL CONTROL
  DIAGNOSTICS
  ABOUT
```

---

## Manual Menu

```text
> 1NP DEMAND
  2NP CIRCUITS

2NP CIRCUITS:
  BEDROOM
  BATHROOM
  KIDS ROOM
  OFFICE
```

DIAGNOSTICS contains ACTIVE ERRORS and ERROR HISTORY. ABOUT contains FIRMWARE VERSION,
UPTIME and HARDWARE INFO. Manual controls and diagnostic screens are placeholders until
their respective application logic is implemented.

---

# Design Principles

1. MASTER contains all system intelligence.
2. SLAVE acts only as remote I/O.
3. Reliability is more important than optimization.
4. Prefer clarity over abstraction.
5. Avoid premature optimization.
6. Avoid unnecessary frameworks.
7. Use classes for hardware abstractions.
8. Keep configuration separate from runtime state.
9. Hardware must continue operating without Internet.
10. Every architectural decision should favor maintainability and serviceability.