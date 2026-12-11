# System Architecture Guide

## 1. Voltage Domains & Power Flow

The system is organized into three voltage domains sharing a single **Common Breadboard GND**:

| Domain | Voltage Range | Source | Consumers |
| :--- | :--- | :--- | :--- |
| **Solar Input (`DCIN`)** | `0V – 6.5V` (6V nominal) | Voltaic 5.75W Panel (`#5367`) | `bq24074` MPPT input |
| **System / Battery Bus (`OUT` / `LIPO`)** | `3.0V – 4.4V` | `bq24074` dynamic load-sharing output (solar + 1,200mAh LiPo) | `INA219` shunt → `PowerBoost 500 BAT` |
| **Regulated 5V Bus (`5V`)** | `~5.2V` regulated | `PowerBoost 500 Basic` (`#1903`, `TPS61090`) | Simulated Load (`5V` header pin) + Arduino Uno (`USB-A` jack in standalone mode) |

## 2. Dynamic MPPT & Load-Sharing (`bq24074 #4755`)

The `bq24074` automatically routes power between the solar panel, the LiPo battery, and `OUT` without MCU intervention:

| Condition | Solar → `OUT` | LiPo State | `PGOOD` (`D2`) | `CHG` (`D3`) | `OUT` Voltage |
| :--- | :--- | :--- | :-: | :-: | :--- |
| **Bright Sun (Solar > Load)** | Direct to `OUT` | Charging with surplus | `LOW` | `LOW` (until full) | `~4.4V` |
| **Cloudy / Heavy Load (Solar < Load)** | Solar + LiPo blended | Supplementing load | `LOW` | `HIGH` | Tracks LiPo (`3.2V–4.2V`) |
| **Night / No Sun** | Off | Discharging to `OUT` | `HIGH` | `HIGH` | Tracks LiPo (`3.0V–4.2V`) |

> Both `PGOOD` and `CHG` are **open-drain, active-LOW** outputs — enable `INPUT_PULLUP` on Arduino `D2` and `D3`.

## 3. Power & Energy Budget

- **Battery Capacity:** `3.7V × 1.2 Ah = 4.44 Wh` nominal (`~3.8–4.0 Wh` usable above a `3.5V` load-shedding cutoff).
- **Solar Panel Peak:** `5.75W` rated in direct outdoor sun (`~0.5W – 2.5W` typical indoors through a sunny windowsill).
- **Boost Conversion (`PowerBoost 500`):** ~`85–90%` efficient. Because power is conserved (`V × I`), `100 mA` at `5.2V` (`0.52W`) draws roughly `~160 mA` from a `3.7V` LiPo.
- **Typical Loads:**
  - **Arduino Uno R3 (idle):** `~45–50 mA @ 5V` (`~0.25W` → `~0.30W` from LiPo) → **~12–15 hours** standalone overnight runtime with load shed.
  - **Simulated Load (1× LED + `220 Ω`):** `~15 mA @ 5V` (`~0.08W`).
  - **Simulated Load (5× LEDs in parallel):** `~75 mA @ 5V` (`~0.39W`).

## 4. Automated Load-Shedding State Machine

To prevent rapid on/off chatter when battery voltage rebounds slightly after shedding the load, the Arduino uses **hysteresis** (two separate voltage thresholds):

```mermaid
stateDiagram-v2
    [*] --> LOAD_SHED : Boot (Safe Default, D4 = LOW)
    LOAD_SHED --> LOAD_ON : LIPO >= 3.80V (Enable Load, D4 = HIGH)
    LOAD_ON --> LOAD_SHED : LIPO <= 3.50V (Shed Load, D4 = LOW)
```

- **Low-Side MOSFET Switch (`IRLZ44NPBF`):** Sits between `Load -` and `Common GND`. Because the Arduino Uno is **never** wired behind this MOSFET, the Uno stays alive during `LOAD_SHED` to keep monitoring `A0` (`LIPO`) and automatically restore `D4 = HIGH` once solar recharges the battery to `3.80V`.
- **`10 kΩ` Gate Pull-Down:** Holds the MOSFET Gate at `0V` while the Arduino is booting or reset so the load never flickers on unexpectedly.

## 5. Foolproof Power Architecture (Single USB Cable)

Powering an Arduino Uno directly through its `5V` pin while USB is plugged in risks backfeeding your Mac/Pi USB port. To eliminate that hazard completely:

- **Solder the included USB-A jack onto `PowerBoost 500` (`#1903`).**
- **Do NOT wire `PowerBoost 5V` header pin to `Arduino 5V`.** Only wire `PowerBoost 5V` to the simulated LED load.
- **Move the Arduino Uno's single USB-B cable** between:
  1. **`PowerBoost 500` USB-A jack** → Standalone Solar/Battery Mode
  2. **Mac / Raspberry Pi USB port** → Programming & Serial Logging Mode
- **Common Ground Always Connected:** Keep `Arduino GND` tied to `Common Breadboard GND` in both modes so `INA219`, `A0`, `D2/D3`, and `D4` always share a valid reference.

## 6. Controller vs. Gateway Split (Arduino Uno ↔ Optional Raspberry Pi)

| Layer | Hardware | Responsibility | Power Source |
| :--- | :--- | :--- | :--- |
| **Field Controller** | Arduino Uno R3 | Real-time `INA219` reads, `LIPO` ADC monitoring, `IRLZ44NPBF` hysteresis load-shedding, JSON/CSV output every 2s on `D6` (`SoftwareSerial` @ `9600` baud) | `PowerBoost 500` USB-A (100% standalone solar/LiPo) |
| **Gateway / Logger (Optional)** | Raspberry Pi | Reads `/dev/serial0` on `GPIO 15 (RX)` via a `10 kΩ / 20 kΩ` (`5V → 3.33V`) voltage divider, timestamps rows, accumulates Watt-hours (`Wh`), writes daily CSVs, optionally serves a web dashboard | Wall outlet (Pi's `2W–5W` draw is too large for a 1,200mAh LiPo) |

### Why `D6` (`SoftwareSerial`) + `10 kΩ / 20 kΩ` Voltage Divider?
- **Live telemetry while 100% solar-powered:** No `5V` wire crosses between the Pi and Uno — only `D6 (TX)` and `GND` — so the Uno stays powered from the `PowerBoost 500` USB-A jack while streaming data 24/7.
- **Protects the Pi's `3.3V` RX pin:** Three `10 kΩ` resistors (`10 kΩ` on top, two `10 kΩ` in series = `20 kΩ` to `GND`) scale the Uno's `5V` TX signal down to a safe `3.33V`.
- **Leaves `D0`/`D1` free for USB uploads:** Because the Uno's onboard USB-to-Serial chip is wired directly to `D0`/`D1`, using `D6` means you never have to unplug the Pi wire when uploading code from your Mac.
