# PSNHub handheld – shopping list

Prototype bill of materials for the portable (battery) version.

> **Prices are rough estimates (December 2026), not quotes.** EUR = buying in
> France/EU; BRL = buying in Brazil. Links are marketplace searches, not specific
> listings: check the seller, reviews and the exact model/revision before buying.
> Send the exact model you bought so pinouts can be verified before firmware work.
>
> EU tips: [Kubii](https://www.kubii.com) is the official Raspberry Pi reseller in
> France; [NKON](https://www.nkon.nl) ships genuine 18650 cells to France.
> AliExpress is cheapest for small parts (1–3 weeks).

## Phase 1 – controls prototype (works on the PC, no Pi needed)

| # | Item | Qty | EUR (each) | BRL (each) | Notes | Search (EU) |
|---|------|-----|-----------|-----------|-------|-------------|
| 1 | ESP32-S3-DevKitC-1 **N16R8** | 1 | €10–20 | R$ 60–120 | Native USB (gamepad). Must be S3, not plain ESP32 | [Amazon.fr](https://www.amazon.fr/s?k=ESP32-S3-DevKitC-1+N16R8) · [AliExpress](https://www.aliexpress.com/wholesale?SearchText=ESP32-S3-DevKitC-1+N16R8) |
| 2 | Analog thumbstick, PS-style 3D joystick, 10 kΩ, with click (L3/R3) | 2 (+1 spare) | €2–5 | R$ 15–30 | Prefer a breakout board version for the protoboard | [Amazon.fr](https://www.amazon.fr/s?k=joystick+analogique+3D+PS4+module) · [AliExpress](https://www.aliexpress.com/wholesale?SearchText=PS4+3D+analog+joystick+module) |
| 3 | Tactile buttons 6×6 mm (kit) | 1 kit (~12 used) | €5–8 | R$ 15–30 | D-pad, 4 actions, Start, Home | [Amazon.fr](https://www.amazon.fr/s?k=bouton+poussoir+tactile+6x6+kit) |
| 4 | Microswitch (shoulder buttons L1/R1/L2/R2) | 4 | €0.50–1 | R$ 3–5 | Small lever type | [Amazon.fr](https://www.amazon.fr/s?k=micro+switch+levier+mini) |
| 5 | WS2812B addressable RGB LED (modules or short strip) | 3 | €4–8 (pack) | R$ 15–30 (pack) | Status LED | [Amazon.fr](https://www.amazon.fr/s?k=WS2812B+module+LED) |
| 7 | Resistor kit | 1 kit | €5–10 | R$ 15–30 | LED data resistor, general use | [Amazon.fr](https://www.amazon.fr/s?k=kit+r%C3%A9sistances) |
| 8 | Breadboard 830 points + jumper kit (M-M, M-F) | 1 | €8–12 | R$ 30–50 | | [Amazon.fr](https://www.amazon.fr/s?k=breadboard+830+kit+jumper) |
| 9 | USB-C data cable | 1 | €5–8 | R$ 20–30 | Must carry data, not charge-only | — |

**Phase 1 estimate: ~€50–90 (R$ 230–420)**

## Phase 2 – main unit (Pi, screen, battery)

| # | Item | Qty | EUR (each) | BRL (each) | Notes | Search (EU) |
|---|------|-----|-----------|-----------|-------|-------------|
| 10 | Raspberry Pi 5 **4 GB** | 1 | €60–75 | R$ 600–800 | Already owned | [Kubii](https://www.kubii.com) · [Amazon.fr](https://www.amazon.fr/s?k=Raspberry+Pi+5+4GB) |
| 11 | **Waveshare 8.8-DSI-TOUCH-A** (8.8", 1920×480 DSI touch) | 1 | €55–75 | R$ 400–600 | Exact model from [BOM.md](../../hardware/BOM.md); the UI is designed for this 4:1 panel. Confirm the Pi 5 FFC cable is included | [Amazon.fr](https://www.amazon.fr/s?k=Waveshare+8.8+DSI+touch) · [Waveshare wiki](https://www.waveshare.com/wiki/8.8-DSI-TOUCH-A) |
| 12 | Raspberry Pi 5 **Active Cooler** (official or same design: blower fan, spring push pins, 4-pin JST fan plug) | 1 | €5–9 | R$ 40–80 | Top side only: the X1200 needs the Pi's underside free | [Kubii](https://www.kubii.com) · [Amazon.fr](https://www.amazon.fr/s?k=Raspberry+Pi+5+Active+Cooler) |
| 13 | **Geekworm X1200** UPS for Pi 5 (2 × 18650, 5.1 V / 5 A, I2C battery gauge) | 1 | €35–45 | R$ 200–300 | The case is designed for this board | [Amazon.fr](https://www.amazon.fr/s?k=Geekworm+X1200) · [Geekworm](https://geekworm.com/products/x1200) |
| 14 | 18650 Li-ion cells **without** protection circuit (flat top, max 65.3 mm), branded (Samsung, LG, Molicel, Sony), same batch | 2 | €4–7 | R$ 30–50 | Geekworm: do not use protected cells; avoid "9900 mAh" fakes | [NKON](https://www.nkon.nl) |
| 14a | **MAX98357A** I2S amplifier breakout (3 W mono) | 1 | €4–8 | R$ 25–50 | Trophy sound. Driven by the Pi 5 I2S pins (Pi 5 has no headphone jack) | [Amazon.fr](https://www.amazon.fr/s?k=MAX98357A) · [AliExpress](https://www.aliexpress.com/wholesale?SearchText=MAX98357A) |
| 14b | Small speaker 4 Ω, 2–3 W, 28–40 mm | 1 | €3–6 | R$ 15–30 | Thin enclosure speaker | [Amazon.fr](https://www.amazon.fr/s?k=mini+haut-parleur+4+ohm+3W+40mm) |
| 15 | microSD 64 GB A2 (or NVMe later) | 1 | €8–12 | R$ 50–80 | | [Amazon.fr](https://www.amazon.fr/s?k=microSD+64Go+A2) |
| 16 | Official 27 W USB-C power supply (Pi 5, EU plug) | 1 | €12–15 | R$ 80–150 | Bench power and charging | [Kubii](https://www.kubii.com) · [Amazon.fr](https://www.amazon.fr/s?k=alimentation+officielle+Raspberry+Pi+5+27W) |

**Phase 2 estimate: ~€210–300 (R$ 1 730–2 660)** — without the Pi: ~€120–190

> The handheld differs from the original desk design in [BOM.md](../../hardware/BOM.md)
> (encoder knob, light sensor, LED strip, separate LED supply). Those items are
> not needed for the handheld; with the 8.8" panel the device is roughly
> 30 cm wide with sticks on both sides.

## Later – custom PCB and case (no purchase yet)

- Custom PCB (ESP32-S3-WROOM-1 module, buttons, sticks, LED): ~US$ 5–10 for 5 boards + shipping/import VAT (JLCPCB/PCBWay).
- ESP32-S3-WROOM-1 (N16R8) bare module: ~€5–10.
- 3D-printed case: print service or own printer, modeled from the final PCB; original design, no Sony shapes or logos.

## Total

| Scope | EUR | BRL |
|------|-----|-----|
| Phase 1 only | €50–90 | R$ 230–420 |
| Phase 1 + 2 (with Pi) | €260–390 | R$ 1 960–3 080 |
