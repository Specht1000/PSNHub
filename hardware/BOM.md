# Hardware purchase plan

## Visual direction

Matte black enclosure, a landscape glass touch surface, a single black aluminum rotary knob on the right, and a recessed opal diffuser underneath. Blue-white idle lighting, brief platinum celebrations. Hidden screws, rear cable exit, rubber feet and service access. Print dimensional prototypes before ordering a final faceplate. Keep ventilation behind and below the Raspberry Pi.

## Core purchases

| Qty | Item | Selection notes |
| --- | --- | --- |
| 1 | Waveshare 8.8-DSI-TOUCH-A | Exact model; native 480 x 1920 rotated to landscape. Confirm supplied Pi 5 FFC cable and power harness before buying extras. |
| 1 | Official Raspberry Pi 27 W USB-C PSU, EU | Skip if already owned. |
| 1 | Raspberry Pi 5 Active Cooler | Reserve intake and exhaust clearance in enclosure. |
| 1 | 32–64 GB high-endurance microSD | Initial storage; no NVMe HAT required for prototype. |
| 1 | USB data cable for the actual ESP32-S3 connector | Pi USB-A to the board's connector. Board revision determines native USB vs USB-UART transport. |
| 1 | Bourns PEC11R rotary encoder with push switch | Select a push-switch variant and matching shaft; an EC11 encoder-only breakout is an easier prototype alternative. Use 3.3 V pull-ups. |
| 1 | Black aluminum knob, approximately 20–25 mm | Match encoder shaft diameter and D/round profile. |
| 1 | BH1750 light sensor breakout | Operate at 3.3 V; verify pull-ups and leave an optical opening in enclosure. |
| 1 | Short 5 V WS2812B strip, 60 LEDs/m | Start with 12–20 pixels. Addressable COB is an optional later choice requiring exact chipset verification. |
| 1 | Opal LED diffuser and matching channel | Check fit with strip width; space LEDs from diffuser to reduce visible dots. |
| 1 | 74AHCT125 level-shifter breakout | 3.3 V ESP32 data to 5 V LED logic. Avoid generic bidirectional I2C converters for this signal. |
| 1 each | 330–470 ohm resistor; 500–1000 uF capacitor rated >= 6.3 V | LED data series resistor and strip power decoupling. |
| 1 | Regulated enclosed 5 V LED supply | Size after final pixel count. For 20 conventional RGB pixels, use up to 1.2 A as a conservative LED-only estimate; a 5 V / 2 A supply gives margin. Verify the actual strip rating. |
| Set | Terminal adapter, insulated wire, connectors, heat-shrink | Use a keyed removable connection for LEDs. No exposed mains wiring. |
| Set | M2.5/M3 standoffs, screws, heat-set inserts, rubber feet | Match actual board mounting holes; avoid pressure on display glass. |

## Optional after initial integration

- DRV2605L breakout plus compatible ERM or LRA actuator for subtle tactile feedback. Mechanical mounting will determine how pleasant it feels.
- USB audio adapter plus compact powered speaker for the first sound prototype. Embedded I2S audio can follow once packaging is fixed.
- VL53L1X breakout for proximity wake, with a suitable optical opening; it detects distance, not reliable stationary presence throughout a room.

## Electrical boundaries

Do not power LEDs through an ESP32 GPIO or its 3.3 V regulator. Use a separate LED 5 V branch/supply and a common ground with the S3. Do not join the external 5 V positive rail to USB 5 V; avoid backfeeding the Pi or S3. Firmware brightness limits supplement proper supply and wire sizing. Final wiring and pin assignments require the exact S3 board model.

## Primary references

- Display and cabling: https://www.waveshare.com/wiki/8.8-DSI-TOUCH-A
- PSU: https://www.raspberrypi.com/products/27w-power-supply/
- Cooling: https://www.raspberrypi.com/products/active-cooler/
- LED wiring: https://learn.adafruit.com/adafruit-neopixel-uberguide/basic-connections
- LED power: https://learn.adafruit.com/adafruit-neopixel-uberguide/powering-neopixels/
- Encoder variants: https://www.bourns.com/products/encoders/product-detail/contacting-encoders/pec11r
- Light sensor: https://www.adafruit.com/product/4681
- Haptic controller: https://www.adafruit.com/product/2305

This is a specification list, not a quotation. Prices, shipping and exact seller modules have not been verified. Final enclosure dimensions depend on the purchased panel and its mechanical drawing.
