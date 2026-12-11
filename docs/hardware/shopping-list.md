# PSNHub handheld – shopping list

Everything needed to build the handheld as designed: three PCBs (core board, left
and right grip), the printed case, a Raspberry Pi 5 on a Geekworm X1200 UPS, and
the Waveshare 8.8" screen. One shop per item, chosen for price, delivery to France
and trust in the exact part.

> Prices are December 2026 estimates in EUR, VAT included, before shipping.
> Only the Kubii cooler (€6.00) and the Waveshare screen ($79.99) prices were read
> from the shop pages. Links to a single product page are only given where the URL
> was confirmed; the others are shop searches. Check the exact model before buying.

## Already owned

| Item | Qty | Note |
|------|-----|------|
| Raspberry Pi 5 **4 GB** | 1 | |

## Waveshare – [waveshare.com](https://www.waveshare.com)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| [8.8inch DSI LCD](https://www.waveshare.com/8.8inch-DSI-LCD.htm) (SKU 28982, 1920×480, touch, optical bonding, toughened glass) | 1 | $79.99 (≈ €75) | The case is drawn from this screen. Shipped from China: add shipping and 20 % import VAT (≈ €95–110 total). Check that a Pi 5 DSI cable is included |
| [Official Raspberry Pi camera/display cable **Standard–Mini** (15-pin to 22-pin), 200 mm](https://www.kubii.com/fr/recherche?controller=search&s=nappe+camera+standard+mini) – the Kubii "Nappe DSI / MIPI écran pour Pi 5" is 22-to-22 pin and does **not** fit this screen | 1 | ≈ €2 | Only if the screen comes without one |

Cheaper alternative: [8.8-DSI-TOUCH-A](https://www.waveshare.com/8.8-DSI-TOUCH-A.htm)
(SKU 33641, plain glass, 22-pin cable included), about €72 on AliExpress. The case
must be adjusted to its drawing before printing.

## Kubii – [kubii.com](https://www.kubii.com) (official Raspberry Pi reseller)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| ["Ventilateur dissipateur pour Raspberry Pi 5" by Waveshare](https://www.kubii.com/fr/recherche?controller=search&s=ventilateur+dissipateur+raspberry+pi+5) (PWM fan, spring pins, 4-pin plug, thermal pads) | 1 | €6.00 | Top side only; the X1200 needs the Pi's underside free |
| [Official Raspberry Pi 27 W USB-C power supply](https://www.kubii.com/fr/recherche?controller=search&s=raspberry+pi+27W+alimentation+officielle) (5.1 V / 5 A, EU plug) | 1 | €13 | Charges the X1200 |
| [Official Raspberry Pi microSD 64 GB (A2)](https://www.kubii.com/fr/recherche?controller=search&s=carte+microSD+raspberry+pi+64) | 1 | €12 | |
| [Adafruit MAX98357A I2S amplifier breakout](https://www.kubii.com/fr/recherche?controller=search&s=MAX98357A) | 1 | €8 | Adafruit pin order matches socket A1 on the core board |

Prefer the official supply: Geekworm tests the X1200 with it. Subtotal ≈ **€39** + shipping from €3.90 (pickup point). Order these together.

## Amazon.fr – [amazon.fr](https://www.amazon.fr)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| [Geekworm X1200 UPS for Pi 5](https://www.amazon.fr/s?k=Geekworm+X1200) (2 × 18650, 5.1 V / 5 A) | 1 | €40 | The case is designed for this board |
| [ESP32-S3-DevKitC-1 **N16R8**](https://www.amazon.fr/s?k=ESP32-S3-DevKitC-1+N16R8) | 1 | €13 | Must be the S3 with 16 MB flash / 8 MB PSRAM |
| [KY-023 joystick module](https://www.amazon.fr/s?k=KY-023+joystick+module) (pack of 3–5) | 1 pack (2 used) | €7 | Measure the M3 holes on arrival |
| [Tactile switches 6×6×5 mm, through-hole](https://www.amazon.fr/s?k=bouton+poussoir+6x6x5+traversant) (kit) | 1 kit (11 used) | €7 | 5 left grip, 6 right grip |
| [Lever microswitches](https://www.amazon.fr/s?k=micro+switch+levier+mini) for L1/L2/R1/R2 | 4 | €1.50 | Pack of 10 is about €6 |
| [WS2812B LED modules](https://www.amazon.fr/s?k=WS2812B+module+LED) | 3 | €7 / pack | Status light |
| [Speaker 4 Ω, 3 W, 40 mm](https://www.amazon.fr/s?k=mini+haut-parleur+4+ohm+3W+40mm) | 1 | €6 / pack of 2 | Behind the back grille |
| [Female pin headers 2.54 mm, 1×40](https://www.amazon.fr/s?k=barrette+femelle+2.54+1x40) (cut to 2 × 22 + 1 × 7) | 3 strips | €6 / pack | DevKitC-1 socket and amp socket |
| [Dupont jumper wires F-F, 20 cm](https://www.amazon.fr/s?k=cable+dupont+femelle+femelle) | 1 pack | €5 | KY-023 modules to J3 |
| [M2.5 heat-set inserts + M2.5 / M3 screw kit](https://www.amazon.fr/s?k=inserts+laiton+M2.5+kit+vis) | 1 kit | €14 | Case shells, boards, stick modules |
| [Steel rod 2 mm](https://www.amazon.fr/s?k=tige+acier+2mm) | 1 (cut to 90 mm) | €6 / pack | Kickstand hinge pin |
| [USB-C data cable](https://www.amazon.fr/s?k=cable+USB-C+donnees) | 1 | €6 | Flashing the ESP32 from the PC |

Subtotal ≈ **€130**.

## NKON – [nkon.nl](https://www.nkon.nl) (genuine cells, ships to France)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| [18650 Li-ion cell **without** protection circuit](https://www.nkon.nl/fr/rechargeable/li-ion/18650-size.html), flat top, ≤ 65.3 mm (e.g. Samsung 35E or Molicel P28A) | 2 | €5 | Geekworm: protected cells do not work; buy both from the same batch |

Subtotal ≈ **€10** + shipping about €8.

## JLCPCB + LCSC – [jlcpcb.com](https://jlcpcb.com) / [lcsc.com](https://www.lcsc.com)

| Item | Qty | Price | Note |
|------|-----|-------|------|
| [PCB core board](https://cart.jlcpcb.com/quote), 110 × 58 mm, 2 layers, 1.6 mm | 5 (minimum) | ≈ €5 | Upload `hardware/core-board/core-board-gerbers.zip` |
| [PCB left grip](https://cart.jlcpcb.com/quote), 75 × 100 mm | 5 | ≈ €5 | `hardware/left-grip/left-grip-gerbers.zip` |
| [PCB right grip](https://cart.jlcpcb.com/quote), 75 × 100 mm | 5 | ≈ €5 | `hardware/right-grip/right-grip-gerbers.zip` |
| [74AHCT1G125 (SOT-23-5)](https://www.lcsc.com/search?q=74AHCT1G125) | 1 (+2 spare) | €0.30 | LED level shifter U2 |
| [Resistor 390 Ω 0805](https://www.lcsc.com/search?q=390R+0805) | 1 (+5) | €0.05 | R1 |
| [Resistor 10 kΩ 0805](https://www.lcsc.com/search?q=10K+0805) | 0–9 | €0.05 | R2–R10, optional pull-ups (not fitted by default) |
| [Capacitor 100 nF 0805](https://www.lcsc.com/search?q=100nF+0805) | 5 (+5) | €0.05 | C2 and the stick filters on both grips |
| [Electrolytic 220 µF ≥ 10 V, radial 6.3 mm](https://www.lcsc.com/search?q=220uF+16V+6.3mm) | 1 | €0.20 | C1 |
| [JST-PH headers](https://www.lcsc.com/search?q=B12B-PH-K) B12B-PH-K, B14B-PH-K, B5B-PH-K, B3B-PH-K | 2 × 12, 2 × 14, 1 × 5, 3 × 3 | ≈ €0.30 | J5/J1 left, J9/J1 right, J4, J7 and both J2 |
| [JST-PH housings](https://www.lcsc.com/search?q=PHR-12) PHR-12, PHR-14, PHR-5, PHR-3 + pre-crimped wires | to match | ≈ €6 | Cables between the boards; ask for pre-crimped leads |

Subtotal ≈ **€30** with shipping (choose the cheapest shipping; order the parts on
LCSC in the same checkout as the boards).

## Optional

| Item | Qty | Price | Shop | Note |
|------|-----|-------|------|------|
| [PETG filament 1 kg](https://www.amazon.fr/s?k=filament+PETG+1kg) | 1 | €20 | Amazon.fr | Only with your own printer; otherwise use a print service with the STL files |
| [Breadboard + jumper kit](https://www.amazon.fr/s?k=breadboard+kit+cables) | 1 | €10 | Amazon.fr | Only to try the controls before the PCBs arrive |

## Total

| Shop | Subtotal | Shipping |
|------|----------|----------|
| Waveshare (screen) | ≈ €75 | + shipping and import VAT |
| Kubii | €39 | €3.90 |
| Amazon.fr | €130 | usually free |
| NKON | €10 | ≈ €8 |
| JLCPCB + LCSC | €30 | included |
| **Total** | **≈ €295** plus screen shipping/VAT (+ €20 filament if printing) | |
