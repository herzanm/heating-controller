# Roadmap

This document contains the planned development roadmap for the Heating Controller project.

---

# Phase 1 - Foundation

Goal:

Create stable software architecture and hardware abstraction layers.

Status:

✅ In Progress

Tasks:

- [x] Create GitHub repository
- [x] Setup PlatformIO
- [x] Setup MASTER project
- [x] Setup SLAVE project
- [x] Create architecture documentation
- [x] Create SystemState model
- [x] Create SystemConfig model
- [x] Create SystemMode definitions
- [x] Create pin definitions
- [ ] Complete Relay class implementation
- [ ] Implement relay feedback monitoring
- [ ] Create hardware tests
- [ ] Define requested/actual relay state behavior

---

# Phase 2 - Heating Core

Goal:

Create a fully working heating controller without UI.

Tasks:

- [ ] HeatingController class
- [ ] Boiler control logic
- [ ] Pump control logic
- [ ] Demand signal monitoring
- [x] Manual mode logic
- [x] Manual mode timeout
- [ ] Fault detection
- [ ] Runtime diagnostics
- [ ] Boiler and pump fail-safe startup/shutdown logic

Result:

System can fully operate heating hardware.

---

# Phase 3 - OLED User Interface

Goal:

Create local user interface.

Tasks:

- [ ] Display abstraction
- [ ] Screen manager
- [ ] Main screen
- [ ] Status screen
- [ ] Manual mode screen
- [ ] Settings screen
- [ ] Error screen
- [ ] Navigation framework
- [ ] Keypad driver

Result:

System is fully operable without PC.

---

# Phase 4 - Slave Communication

Goal:

Integrate remote relay controller.

Tasks:

- [ ] ESP-NOW driver
- [ ] Communication protocol
- [ ] Discovery mechanism
- [ ] Slave status monitoring
- [ ] Circuit control
- [ ] Circuit diagnostics
- [ ] Connection watchdog
- [ ] ESP-NOW heartbeat and stale-state timeout

Result:

MASTER can control all heating circuits.

---

# Phase 5 - Diagnostics

Goal:

Improve reliability.

Tasks:

- [ ] Relay diagnostics
- [ ] Pump diagnostics
- [ ] Communication diagnostics
- [ ] Slave-loss and watchdog diagnostics
- [ ] Event logging
- [ ] Fault history
- [ ] System health monitoring

Result:

Failures become visible and traceable.

---

# Phase 6 - Web Interface

Goal:

Provide remote monitoring.

Tasks:

- [ ] WiFi manager
- [ ] Embedded web server
- [ ] Authentication
- [ ] Dashboard
- [ ] Manual control page
- [ ] Settings page
- [ ] Status API

Web security requirements:

- Authentication enabled by default
- No unauthenticated heating or relay control
- Configuration validation and safe defaults
- Protection against replay and cross-site control

Result:

System can be monitored remotely.

---

# Phase 7 - Mobile Integration

Goal:

Support mobile control.

Candidates:

- Web App
- Home Assistant
- MQTT
- Dedicated App

Status:

Research required.

---

# Long-Term Ideas

Future possibilities:

- Heating schedule
- Outside temperature integration
- Energy consumption tracking
- Multiple slave units
- OTA updates
- MQTT support
- Home Assistant integration
- Push notifications
- Multi-user administration

---

# Testing Requirements

The following tests must be added before heating hardware operation:

- Demand 1NP to boiler and pump 1 logic
- Demand 2NP to boiler and pump 2 logic
- Boiler OFF when neither floor requests heating
- Relay requested state versus actual feedback mismatch
- Relay active-high and active-low behavior
- Relay feedback debounce
- Slave startup in all-relays-OFF state
- Slave-loss and stale-status timeout
- Invalid ESP-NOW packets
- Manual mode expiry
- Watchdog and brownout startup behavior
- PlatformIO build for both MASTER and SLAVE environments