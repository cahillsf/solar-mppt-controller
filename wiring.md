# Assembly & Wiring Guide

## Step 1: Light Soldering (~10 Minutes)

Solder only the included through-hole parts on these three Adafruit boards:

1. **`bq24074` (`#4755`):** Solder the included 0.1" male header strip along the breakout edge (`OUT`, `GND`, `LIPO`, `PGOOD`, `CHG`).
2. **`INA219` (`#904`):** Solder the included 0.1" male header strip (`VCC`, `GND`, `SCL`, `SDA`, `VIN-`, `VIN+`). *(You can skip the 2-pin screw terminal block if plugging directly into the breadboard, or solder both.)*
3. **`PowerBoost 500 Basic` (`#1903`):**
   - Solder the included 0.1" male header strip (`BAT`, `GND`, `5V`, etc.).
   - **Solder the included USB-A jack** onto the output end of the board — this is your foolproof standalone power port for the Arduino Uno.

> **Zero wire-cutting needed:** The Voltaic solar panel (`#5367` + `#2788`) plugs straight into `bq24074 DCIN`, and the 1,200mAh LiPo (`#258`) plugs straight into `bq24074 LIPO` (JST-PH).

---

## Step 2: Pin-by-Pin Wiring Table

### Stage 1 — Solar Input, Battery & Load Sharing (`bq24074 #4755`)

| From | To | Notes |
| :--- | :--- | :--- |
| Voltaic 6V Panel (`#5367`) | Plug Adapter (`#2788`) | 3.5/1.1mm plug |
| Plug Adapter (`#2788`) | `bq24074 DCIN` barrel jack | 5.5/2.1mm plug |
| 1,200mAh LiPo (`#258`) | `bq24074 LIPO` JST-PH socket | Keyed plug; Adafruit standard polarity |
| `bq24074 GND` (header) | `Common Breadboard GND` | Shared reference for all stages |

### Stage 2 — High-Side Power Monitoring (`INA219 #904`)

| From | To | Notes |
| :--- | :--- | :--- |
| `bq24074 OUT` (header) | `INA219 VIN+` | `3.0V–4.4V` system bus into shunt |
| `INA219 VIN-` | `PowerBoost 500 BAT` | Monitored current exits shunt to boost |
| `INA219 VCC` | `Arduino Uno 5V` | Logic power (works in both USB & Solar modes) |
| `INA219 GND` | `Common Breadboard GND` | Shared reference |
| `INA219 SDA` | `Arduino Uno A4` | I2C Data |
| `INA219 SCL` | `Arduino Uno A5` | I2C Clock |

### Stage 3 — Regulated 5V Bus & Load Switch (`PowerBoost 500 #1903` + `IRLZ44NPBF`)

> **IRLZ44NPBF Pinout** *(TO-220 package, printed label facing you, pins pointing down)*:
> **Left = Gate (G)** | **Center = Drain (D)** | **Right = Source (S)**

| From | To | Notes |
| :--- | :--- | :--- |
| `PowerBoost 500 GND` | `Common Breadboard GND` | Shared ground |
| `PowerBoost 500 5V` (header) | Simulated Load `+` (LED anode via `220 Ω` resistor) | **Do NOT wire this pin to `Arduino 5V`!** |
| Simulated Load `-` (LED cathode) | `IRLZ44NPBF Drain` (Center pin) | Low-side switching |
| `IRLZ44NPBF Source` (Right pin) | `Common Breadboard GND` | Return path to ground |
| `Arduino Uno D4` | `220 Ω` resistor → `IRLZ44NPBF Gate` (Left pin) | Limits gate inrush current |
| `IRLZ44NPBF Gate` (Left pin) | `10 kΩ` resistor → `Common Breadboard GND` | Pull-down keeps load OFF during boot |

*(If you later swap the LEDs for a **5V fan/motor**, place a `1N5819` or `1N4007` flyback diode across the fan: **stripe/cathode → `PowerBoost 5V`**, **anode → `IRLZ44NPBF Drain`**.)*

### Stage 4 — Arduino Uno Power & Telemetry

| From | To | Notes |
| :--- | :--- | :--- |
| `Arduino Uno GND` | `Common Breadboard GND` | **Always connected** in both modes |
| `bq24074 PGOOD` | `Arduino Uno D2` | Set `INPUT_PULLUP` (`LOW` = solar/DC present) |
| `bq24074 CHG` | `Arduino Uno D3` | Set `INPUT_PULLUP` (`LOW` = battery charging) |
| `bq24074 LIPO` (header) | `10 kΩ` resistor → `Arduino Uno A0` | Reads `3.0V–4.2V` battery voltage; `10 kΩ` prevents phantom-powering Uno when USB is unplugged |
| `Arduino Uno USB-B Port` | **`PowerBoost 500` USB-A Jack** *(Standalone)* **OR** **Mac USB** *(Code Upload)* | Single-cable swap makes dual-5V backfeeding impossible |
| `Arduino Uno D6` *(Optional Pi)* | `10 kΩ` → `Pi GPIO 15 (RX, Pin 10)` + `20 kΩ` (`2× 10 kΩ`) to `GND` | `SoftwareSerial` TX (`9600` baud); drops `5V → 3.33V` so Pi logs while Uno runs on solar |
| `Common Breadboard GND` *(Optional Pi)* | `Pi GND (Pin 6)` | Shared `0V` reference (do **not** connect `5V` between Uno and Pi) |

---

## Step 3: ASCII Wiring Diagram

```text
================================================================================
STAGE 1 & 2: SOLAR INPUT, LIPO & POWER MONITORING
================================================================================
[Voltaic 6V Panel #5367] ──(#2788)──► [bq24074 DCIN Jack]
[1,200mAh LiPo #258]     ──(JST-PH)─► [bq24074 LIPO Socket]

[bq24074 OUT] ──► [INA219 VIN+] ──► [INA219 VIN-] ──► [PowerBoost 500 BAT]
[bq24074 GND] ──────────────────────────────────────► [Common Breadboard GND]

================================================================================
STAGE 3: 5V BUS & MOSFET LOAD SWITCH
================================================================================
[PowerBoost 500 5V Header] ──► [220R] ──► [LED +] ──► [LED -] ──► [IRLZ44N Drain (Center)]

[Arduino D4] ──► [220R] ──┬──► [IRLZ44N Gate (Left)]
                          │
                        [10k]
                          │
                          ▼
               [Common Breadboard GND] ◄── [IRLZ44N Source (Right)]
               (Also tied to PowerBoost GND & Arduino GND)

================================================================================
STAGE 4: ARDUINO UNO POWER (FOOLPROOF USB SWAP) & TELEMETRY
================================================================================
  Standalone Solar Mode:  [PowerBoost 500 USB-A Jack] ══(USB Cable)══► [Arduino Uno USB-B]
  Code Upload / Debug:    [Mac USB]                   ══(USB Cable)══► [Arduino Uno USB-B]

  [INA219 VCC] ◄── [Arduino 5V]        [bq24074 PGOOD] ──► [Arduino D2 (INPUT_PULLUP)]
  [INA219 GND] ──► [Common GND]        [bq24074 CHG]   ──► [Arduino D3 (INPUT_PULLUP)]
  [INA219 SDA] ◄─► [Arduino A4]        [bq24074 LIPO]  ──► [10k] ──► [Arduino A0 (3.0V-4.2V)]
  [INA219 SCL] ◄─► [Arduino A5]

  Optional Live Pi Telemetry While on Standalone Solar (No 5V Wire!):
  [Arduino D6 (SoftwareSerial TX, 5V)] ──► [10k] ──┬──► [Pi GPIO 15 / RX (Pin 10, 3.33V)]
                                                   │
                                               [10k + 10k]
                                                   │
                                                   ▼
  [Common Breadboard GND] ─────────────────────────┴──► [Pi GND (Pin 6)]
```

---

## Step 4: First Power-On Checklist

1. **Visual inspection:** Verify no solder bridges between adjacent pins on `#4755`, `#904`, and `#1903`.
2. **Double-check `PowerBoost 5V` header:** Confirm it goes **only** to the simulated LED load and **not** to `Arduino 5V`.
3. **Test power chain before plugging in the Uno:**
   - Plug the LiPo into `bq24074 LIPO`.
   - Measure `PowerBoost 5V` to `GND` with a multimeter — you should see **`~5.2V`** (and the PowerBoost green `PWR` LED should light).
   - Plug in the solar panel in sunlight — `bq24074` green `PGOOD` LED should light (and solid red `CHG` LED if the battery isn't full; off = full, blinking = safety timer fault).
4. **Bring up the Uno (Dev Mode first):**
   - Plug the Uno's USB cable into your Mac/Pi (leaving `PowerBoost` USB-A unplugged).
   - Upload your sketch, verify `INA219` I2C readings (`0x40`), `A0` battery voltage, `D2`/`D3` status pins, and toggle `D4` `HIGH`/`LOW` to confirm the LED load switches cleanly.
5. **Go Standalone:**
   - Unplug the Uno's USB cable from your Mac/Pi and plug it into the **`PowerBoost 500` USB-A jack**.
