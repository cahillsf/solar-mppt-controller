# Iterative Setup & Assembly Guide

Build and verify one stage at a time. **Do not wire the next milestone until the current milestone passes its multimeter or Serial Monitor check.**

---

## Milestone 0: Soldering & Short-Circuit Check

**Goal:** Attach all 0.1" headers and the `PowerBoost 500` USB-A jack cleanly with zero solder bridges.

1. Solder the included 0.1" male header strips onto:
   - `bq24074` (`#4755`)
   - `INA219` (`#904`)
   - `PowerBoost 500 Basic` (`#1903`)
2. Solder the included **USB-A jack** onto `PowerBoost 500 Basic` (`#1903`).
3. **Multimeter Check (Continuity / Beep Mode — power disconnected):**
   - Probe between adjacent header pins on all three boards — **must NOT beep**.
   - Specifically check `OUT ↔ GND` and `LIPO ↔ GND` on `#4755`, and `BAT ↔ GND` and `5V ↔ GND` on `#1903` — **must NOT beep** (a brief single chirp from charging a capacitor is normal; a continuous beep indicates a short).

**Pass Criteria:** No continuous continuity beeps between any power pin and `GND`.

---

## Milestone 1: Solar Panel + `bq24074` + LiPo Bring-Up

**Goal:** Confirm charging, load-sharing, and raw `OUT` voltage before connecting any downstream electronics.

1. Place `bq24074` (`#4755`) on the breadboard and wire `bq24074 GND` → Breadboard `GND` rail.
2. Plug the 1,200mAh LiPo (`#258`) into the `bq24074 LIPO` JST-PH socket.
3. **Multimeter Check (DC Volts `V⎓`, black probe on `GND`):**
   - `LIPO` header pin: should read **`3.5V – 4.2V`** (LiPos usually ship near `~3.8V`).
   - `OUT` header pin: should match `LIPO` (`~3.8V`).
4. Connect the Voltaic 6V panel (`#5367`) → `#2788` adapter → `bq24074 DCIN` barrel jack, and hold the panel in bright light/sunlight.
5. **Observe & Measure:**
   - Green `PGOOD` LED lights up (and solid red `CHG` LED if battery isn't full; off = full, blinking = safety timer fault).
   - `OUT` header pin rises toward **`~4.2V – 4.4V`** under strong sun.

**Pass Criteria:** Clean `3.5V–4.4V` on `OUT` and `PGOOD` lights in sunlight. Unplug the LiPo before Milestone 2.

---

## Milestone 2: Add `PowerBoost 500` Regulated 5V Bus

**Goal:** Verify a rock-solid `~5.2V` rail from the battery/charger before attaching the sensor or Arduino.

1. Place `PowerBoost 500` (`#1903`) on the breadboard.
2. Wire:
   - `bq24074 OUT` → `PowerBoost 500 BAT` *(temporary direct wire; `INA219` goes in between in Milestone 3)*
   - `PowerBoost 500 GND` → Breadboard `GND` rail
3. Plug the LiPo back into `bq24074 LIPO`.
4. **Multimeter Check (DC Volts `V⎓`):**
   - `PowerBoost 500` green `PWR` LED should light.
   - `PowerBoost 500 5V` header pin to `GND`: should read **`5.1V – 5.25V`**.

**Pass Criteria:** Steady `~5.2V` on the `5V` header pin with no heat or flicker. Unplug the LiPo before Milestone 3.

---

## Milestone 3: Add `INA219` + Arduino Uno Telemetry (Mac USB Mode)

**Goal:** Read live bus voltage, current, battery voltage, and charger status on your Mac's Serial Monitor.

1. Remove the temporary `bq24074 OUT → PowerBoost BAT` wire and insert the `INA219` (`#904`) inline:
   - `bq24074 OUT` → `INA219 VIN+`
   - `INA219 VIN-` → `PowerBoost 500 BAT`
   - `INA219 GND` → Breadboard `GND` rail
2. Wire the Arduino Uno (still unplugged from USB):
   - `Arduino GND` → Breadboard `GND` rail
   - `Arduino 5V` → `INA219 VCC` *(do NOT connect `PowerBoost 5V` to `Arduino 5V`)*
   - `Arduino A4` → `INA219 SDA`
   - `Arduino A5` → `INA219 SCL`
   - `bq24074 PGOOD` → `Arduino D2`
   - `bq24074 CHG` → `Arduino D3`
   - `bq24074 LIPO` → `10 kΩ` resistor → `Arduino A0` *(limits leakage so the LiPo doesn't phantom-power the Uno when USB is unplugged)*
3. Plug the LiPo into `bq24074`, then plug the Arduino Uno's USB cable into your **Mac**.
4. Upload an I2C scanner, Adafruit `INA219` `getcurrent`, or `solar_controller.ino` and open Serial Monitor at **`115200` baud**:
   - `INA219` responds at I2C address **`0x40`**.
   - `INA219` bus voltage matches your multimeter reading on `bq24074 OUT` (`±0.05V`).
   - `A0` (`analogRead(A0) * 5.0 / 1023.0`) matches your multimeter reading on `LIPO`.
   - `digitalRead(2)` (`INPUT_PULLUP`) reads `0` (`LOW`) when the solar panel is in light and `1` (`HIGH`) when covered.

**Pass Criteria:** Live `INA219` and `A0`/`D2`/`D3` telemetry match your multimeter.

---

## Milestone 4: Add `IRLZ44NPBF` MOSFET & Simulated LED Load

**Goal:** Verify Arduino-controlled load switching and confirm `INA219` sees the power step-change.

1. Verify resistors with your multimeter (`Ω` mode): `220 Ω` (`220R`) and `10 kΩ` (`10k`).
2. Drop the `IRLZ44NPBF` into the breadboard (printed label facing you: **Left = Gate, Center = Drain, Right = Source**):
   - `Source` (Right) → Breadboard `GND` rail
   - `Gate` (Left) → `10 kΩ` → Breadboard `GND` rail
   - `Arduino D4` → `220 Ω` → `Gate` (Left)
3. Wire the simulated LED load:
   - `PowerBoost 500 5V` header pin → `220 Ω` → LED long leg (`+`) → LED short leg (`-`) → `IRLZ44NPBF Drain` (Center)
   - *(Optional: add 2–4 more `220 Ω + LED` branches in parallel for a bigger current jump.)*
4. Toggle `D4` `HIGH` for 5s / `LOW` for 5s in a test sketch and watch Serial Monitor:
   - LEDs switch cleanly ON/OFF.
   - `INA219` current jumps up by `~20–25 mA` per LED when `D4 = HIGH` and drops back when `D4 = LOW`.
5. Enable your hysteresis load-shedding logic (`<= 3.50V` shed, `>= 3.80V` restore).

**Pass Criteria:** Clean LED switching, zero flicker on boot, clear `mW` step-change on `INA219`.

---

## Milestone 5: Go Standalone (Foolproof USB-A Swap)

**Goal:** Run the entire system off solar + battery with no wall or Mac connection.

1. Unplug the Arduino Uno's USB cable from your **Mac**.
2. Plug that same USB cable into the **`PowerBoost 500` USB-A jack**.
3. Confirm:
   - Arduino Uno `ON` LED lights up and begins running your sketch within ~1 second.
   - Simulated LED load turns ON (assuming LiPo ≥ `3.80V`).
   - Place the panel in a sunny windowsill and let it run overnight to observe a full charge/discharge cycle. *(A faint high-pitched coil whine from the `PowerBoost 500` inductor under light/medium load is normal.)*

**Pass Criteria:** System runs standalone off solar/LiPo; swapping the USB cable back to your Mac never risks dual-5V backfeeding.

---

## Milestone 6 (Optional): 24/7 Raspberry Pi Telemetry While on Standalone Solar

**Goal:** Log multi-day solar curves on a wall-powered Pi while the Uno stays **100% solar/LiPo powered** (no `5V` wire between Uno and Pi, and `D0`/`D1` left free for USB uploads).

1. Keep the Arduino Uno's USB cable plugged into the **`PowerBoost 500` USB-A jack**.
2. Build the `5V → 3.33V` voltage divider on the breadboard using three `10 kΩ` resistors (`10 kΩ` from `Arduino D6` to midpoint; two `10 kΩ` in series = `20 kΩ` from midpoint to `Common GND`).
3. **Multimeter Check (DC Volts `V⎓` — before connecting to Pi):**
   - Temporarily set `D6` `HIGH` (or measure idle UART TX, which idles `HIGH`) and probe the divider midpoint to `GND` — must read **`≤ 3.4V`** (`~3.33V`).
4. Connect the Pi (wall-powered, with UART enabled in `raspi-config` and serial console disabled):
   - Divider midpoint → **`Pi GPIO 15 / RX (Pin 10)`**
   - `Common Breadboard GND` → **`Pi GND (Pin 6)`**
   - *(Do **NOT** connect any `5V` pin between the Uno and Pi.)*
5. Run a Python logger on the Pi reading `/dev/serial0` (`9600` baud) and appending timestamped rows to `solar_YYYY-MM-DD.csv`.
