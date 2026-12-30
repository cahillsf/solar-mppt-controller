# Mini Solar MPPT Power & Telemetry System

A tabletop solar power controller with dynamic MPPT load-sharing (`bq24074`), LiPo battery storage, regulated 5V boost (`PowerBoost 500`), high-side I2C power monitoring (`INA219`), and Arduino Uno automated load-shedding (`IRLZ44NPBF`).

## System Architecture

```mermaid
flowchart LR
    PANEL["Voltaic 6V Panel\n(#5367)"] -->|"3.5mm -> #2788"| CHG["bq24074 Charger\n(#4755, Headers)"]
    LIPO["3.7V 1200mAh LiPo\n(#258)"] <-->|"JST-PH"| CHG
    CHG -->|"OUT (3.0-4.4V)"| INA["INA219 Sensor\n(#904, VIN+ -> VIN-)"]
    INA -->|"BAT"| PB["PowerBoost 500\n(#1903, 5.2V Out)"]
    PB -->|"5V Header Pin"| LOAD["Simulated Load\n(LEDs + 220R)"]
    PB -.->|"USB-A Jack\n(Standalone Solar Power)"| UNO["Arduino Uno\n(Single USB Port)"]
    MAC["Mac (Dev / Upload Only)"] -.->|"USB Cable Swap"| UNO
    UNO -->|"D6 SoftwareSerial (9600)\n10k/20k Divider -> 3.3V"| PI["Optional Raspberry Pi\n(GPIO15 RX + GND)"]
    LOAD -->|"Drain"| FET["IRLZ44NPBF\nMOSFET"]
    FET -->|"Source"| GND["Common Breadboard GND"]
    UNO <-->|"I2C (A4/A5) + 5V VCC"| INA
    CHG -->|"PGOOD(D2) CHG(D3) LIPO(10k->A0)"| UNO
    UNO -->|"D4 -> 220R (10k PD)"| FET
    CHG -.->|"GND"| GND
    PB -.->|"GND"| GND
    UNO -.->|"GND"| GND
```

## Key Design Decisions

- **Dynamic Load-Sharing (`bq24074`):** Solar powers the `OUT` bus directly when sunlight is available and uses surplus power to charge the LiPo without unnecessarily cycling the battery. At night or under clouds, it seamlessly blends in or switches to the LiPo.
- **Foolproof Single-Cable Uno Power (USB-A Jack on `#1903`):** Solder the included USB-A jack onto the `PowerBoost 500` (`#1903`). Move the Arduino Uno's single USB cable between the `PowerBoost` (standalone solar mode) and your Mac/Pi (programming & logging mode). Because the Uno has only one USB port, it is physically impossible to backfeed two 5V sources at the same time.
- **Simulated LED Load First:** Use LEDs with a current-limiting resistor on the `IRLZ44NPBF` low-side switch to visually verify load-shedding thresholds and `INA219` power step-changes before attaching inductive loads (like a 5V fan, which requires a flyback diode).

## Project Docs & Code

- [bom.md](bom.md) — Verified DigiKey cart (`$91.79`) and bench supplies checklist.
- [architecture.md](architecture.md) — Voltage domains, `bq24074` load-sharing modes, energy budget, hysteresis state machine, and Uno ↔ Pi split.
- [assembly.md](assembly.md) — Iterative milestone-by-milestone bring-up guide (Milestones 0 → 6) with multimeter checks at each stage.
- [wiring.md](wiring.md) — Quick-reference pin-by-pin wiring tables and full ASCII schematic.
- [firmware/solar_controller/solar_controller.ino](firmware/solar_controller/solar_controller.ino) — Arduino Uno sketch (`INA219` telemetry, `3.50V / 3.80V` hysteresis load-shedding on `D4`, dual output on USB `Serial` + `D6` `SoftwareSerial`).
- [pi_logger/log_solar.py](pi_logger/log_solar.py) — Python CSV serial logger for Raspberry Pi (`/dev/serial0` @ `9600`) or Mac USB (`115200`).
