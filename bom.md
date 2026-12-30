# Bill of Materials (BOM)

## Verified DigiKey Cart (`$91.79` Subtotal)

Matches your DigiKey cart export (`2026-11-25T141927.csv`):

| # | Role | Description | DigiKey Part # | Mfr Part # | Qty | Unit Price |
| :-: | :--- | :--- | :--- | :--- | :-: | :-: |
| 1 | **Solar Panel** | Voltaic 5.75W / 6V ETFE Monocrystalline Panel (3.5/1.1mm DC plug) | `1528-5367-ND` | `5367` (Adafruit) | 1 | `$43.69` |
| 2 | **Plug Adapter** | 3.5mm/1.1mm Jack to 5.5mm/2.1mm Plug Cable | `1528-2173-ND` | `2788` (Adafruit) | 1 | `$1.50` |
| 3 | **MPPT Charger** | Universal USB / DC / Solar LiPo Charger (`bq24074`) | `1528-4755-ND` | `4755` (Adafruit) | 1 | `$14.95` |
| 4 | **Battery** | 3.7V 1,200mAh LiPo Battery (JST-PH 2-pin) | `1528-1838-ND` | `258` (Adafruit) | 1 | `$9.95` |
| 5 | **5V Regulated Bus** | Adafruit PowerBoost 500 Basic (`TPS61090`, 5.2V Out + USB-A Jack) | `1528-1058-ND` | `1903` (Adafruit) | 1 | `$9.95` |
| 6 | **Load Switch** | Logic-Level N-Channel MOSFET (55V, 47A, TO-220AB) | `IRLZ44NPBF-ND` | `IRLZ44NPBF` (Infineon) | 1 | `$1.80` |
| 7 | **Power Monitor** | Adafruit INA219 High-Side I2C Current/Voltage Sensor | `1528-904-ND` | `904` (Adafruit) | 1 | `$9.95` |

## Bench & Support Parts (Check On Hand)

- **Controller:** Arduino Uno R3 (plus its USB-A to USB-B cable)
- **Prototyping:** Half-size or full-size breadboard + male-to-male jumper wires
- **Soldering:** Soldering iron + solder (for 0.1" headers on `#4755`, `#904`, `#1903`, plus the USB-A jack on `#1903`)
- **Resistors (through-hole, 1/4W, 5% Cut Tape):**
  - `10× 220 Ω` (`220R`) — DigiKey `CF14JT220RCT-ND` (1× MOSFET gate + extras for simulated LEDs)
  - `10× 10 kΩ` (`10k`) — DigiKey `CF14JT10K0CT-ND` (1× MOSFET gate pull-down + 1× `LIPO → A0` series protection + 3× for optional `5V → 3.33V` Pi UART divider + spares)
- **Simulated Load:** 1–5 standard 5mm LEDs (or a 5V DC fan later)
- **Optional (only if driving a 5V fan / motor / relay):**
  - `1× 1N5819` (`1N5819DICT-ND`) or `1N4007` (`1N4007CT-ND`) flyback diode across the motor terminals
- **Test Tool:** Auto-ranging digital multimeter with continuity beep (e.g., Klein `MM420` `1742-MM420-ND` or SparkFun `A503` `1568-18342-ND`)
