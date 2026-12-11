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
| microSD 64 GB (already in the Pi) | 1 | |

## Waveshare – [waveshare.com](https://www.waveshare.com)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| [8.8inch DSI LCD](https://www.waveshare.com/8.8inch-DSI-LCD.htm) (SKU 28982, 1920×480, touch, optical bonding, toughened glass) | 1 | $79.99 (≈ €75) | The case is drawn from this screen. Shipped from China: add shipping and 20 % import VAT (≈ €95–110 total). Includes the Pi 5 cable ("DSI-Cable-12cm", 22-pin DSI1 port to the screen); no extra cable needed |

Cheaper alternative: [8.8-DSI-TOUCH-A](https://www.waveshare.com/8.8-DSI-TOUCH-A.htm)
(SKU 33641, plain glass, 22-pin cable included), about €72 on AliExpress. The case
must be adjusted to its drawing before printing.

## Kubii – [kubii.com](https://www.kubii.com) (official Raspberry Pi reseller)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| ["Ventilateur dissipateur pour Raspberry Pi 5" by Waveshare](https://www.kubii.com/fr/recherche?controller=search&s=ventilateur+dissipateur+raspberry+pi+5) (PWM fan, spring pins, 4-pin plug, thermal pads) | 1 | €6.00 | Top side only; the X1200 needs the Pi's underside free |
| [Official Raspberry Pi 27 W USB-C power supply](https://www.kubii.com/fr/recherche?controller=search&s=raspberry+pi+27W+alimentation+officielle) (5.1 V / 5 A, EU plug) | 1 | €13 | Charges the X1200 |

Prefer the official supply: Geekworm tests the X1200 with it. Subtotal ≈ **€19** + shipping from €3.90 (pickup point). Order these together.

## Amazon.fr – [amazon.fr](https://www.amazon.fr)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| [Geekworm X1200 UPS for Pi 5](https://www.amazon.fr/s?k=Geekworm+X1200) (2 × 18650, 5.1 V / 5 A) – the bare "X1200 5V UPS Hat", not the X1200-C1 metal case or the 4-cell X1202 | 1 | €55.89 | The case is designed for this board |
| [ESP32-S3-DevKitC-1 **N16R8**](https://www.amazon.fr/s?k=ESP32-S3-DevKitC-1+N16R8) | 1 | €10.99 | Must be the S3 with 16 MB flash / 8 MB PSRAM, PCB antenna, 2 × 22 pins, two USB-C |
| [Gebildet KY-023 XY dual-axis joystick module pack](https://www.amazon.fr/s?k=Gebildet+XY+Dual+Axis+Joystick+Module) | 1 pack (2 used) | €9.99 | Measure the M3 holes on arrival |
| [100PCS tactile push button 4-pin 6×6×5 mm, through-hole](https://www.amazon.fr/s?k=100PCS+Touch+Push+Button+4Pin+6x6x5mm) | 1 pack (11 used) | €6.89 | 5 left grip, 6 right grip. Must be 5 mm tall: the printed caps are sized for it |
| [10 PCS micro switch SPDT 5 A with roller lever](https://www.amazon.fr/s?k=10+PCS+Micro+Switch+Limit+Switch+SPDT+5A+roller+lever) (≈ 20 × 10 mm body) for L1/L2/R1/R2 | 1 pack (4 used) | €6.49 | Wire COM to GND and NO to the grip input; the roller lever can be bent flat. Fits the 30 mm shoulder slots |
| [BTF-LIGHTING WS2812B strip, 144 LED/m, 5 V, 1 m](https://www.amazon.fr/s?k=BTF-LIGHTING+WS2812B+144LED+1M) | 1 (cut 3 LEDs, ≈ 21 mm) | €14.99 | Status light behind the 28 mm window under the screen; cut on the copper pads, solder 5 V / DIN / GND |
| [Mini speaker 4 Ω, 3 W, enclosed, JST-PH2.0 lead](https://www.amazon.fr/s?k=Mini+Speaker+Arduino+JST+PH2.0+3+Watt+4+Ohm) | 1 pack (1 used) | €8.39 | Behind the back grille. Cut the JST plug and screw the wires into the amp terminal. Measure the box and mounting ears on arrival |
| [128-piece assortment 2.54 mm single-row female headers](https://www.amazon.fr/s?k=128+Pieces+Assortment+2.54+mm+Female+Connector) (includes 1 × 40 strips; cut to 2 × 22 + 1 × 7) | 1 box (3 strips used) | €13.99 | DevKitC-1 socket and amp socket |
| [120pcs Dupont breadboard cables 20 cm (40 M-F, 40 M-M, 40 F-F)](https://www.amazon.fr/s?k=120pcs+Dupont+Breadboard+Cables+40pin+Male-Female+Male-Male+Female-Female) | 1 pack | €8.99 | KY-023 modules to J3 (F-F). Skip if the amplifier pack’s 20 cables are F-F |
| [HANGLIFE M2.5 heat-set inserts, M2.5 × 3.5 × 4](https://www.amazon.fr/s?k=HANGLIFE+M2.5+threaded+insert) | 1 bag (≈ 10 used) | €8.99 | Case 3.6 mm holes: shell bosses and core board. Press in with a soldering iron |
| [sourcing map M2.5 × 30 mm countersunk hex socket screws, 50 pcs](https://www.amazon.fr/s?k=sourcing+map+M2.5+x+30+countersunk) | 1 pack (6 used) | €8.69 | Back shell into the front-shell inserts |
| [500pcs M2 / M2.5 / M3 countersunk Phillips screw assortment](https://www.amazon.fr/s?k=500pcs+M2+M2.5+M3+Countersunk+Head+Screws) | 1 kit | €8.38 | M2.5 × 6 for the boards, M3 × 8 into the 2.5 mm pilot holes of the KY-023 bosses |
| [12 × stainless steel rods 2 mm × 300 mm (304)](https://www.amazon.fr/s?k=12+x+Stainless+Steel+Rods+2+mm+x+300+mm) | 1 pack (1 rod cut to 90 mm) | €6.58 | Kickstand hinge pin |
| [GERUI MAX98357A I2S 3W amplifier module, 2-pack + 20 Dupont cables](https://www.amazon.fr/s?k=GERUI+MAX98357A+I2S) | 1 pack | €7.85 | Pin order LRC, BCLK, DIN, GAIN, SD, GND, Vin, same as Adafruit 3006 and socket A1 on the core board |
| [SUCESO USB-A to USB-C cable, USB 3.1, 0.5 m](https://www.amazon.fr/s?k=SUCESO+USB+A+to+USB-C+0.5m) | 1 | €8.99 | Flashing the ESP32 from the PC |
| [CONMDEX USB-A to USB-C cable, 20 cm, right-angle USB-C, USB 3.1](https://www.amazon.fr/s?k=CONMDEX+USB+to+USB-C+Cable+20cm+Short+Angle) | 1 | €8.99 | Inside the case: Pi 5 USB-A to the DevKitC native "USB" port (HID link and ESP32 power). Must carry data |

Subtotal ≈ **€194**.

## NKON – [nkon.nl](https://www.nkon.nl) (genuine cells, ships to France)

| Item | Qty | Price (each) | Note |
|------|-----|--------------|------|
| [Lishen INR18650-30E 3000 mAh, 6 A (TerraE label)](https://www.nkon.nl/fr/rechargeable/li-ion/18650-size.html) – unprotected, flat top, ≤ 65.3 mm | 2 | €1.25 | Geekworm: protected cells do not work; buy both from the same batch |

Subtotal ≈ **€2.50** + shipping about €8.

## JLCPCB + LCSC – [jlcpcb.com](https://jlcpcb.com) / [lcsc.com](https://www.lcsc.com)

| Item | Qty | Price | Note |
|------|-----|-------|------|
| [PCB core board](https://cart.jlcpcb.com/quote), 110 × 58 mm, 2 layers, 1.6 mm | 5 (minimum) | €7.70 | Upload `hardware/core-board/core-board-gerbers.zip`; LeadFree HASL, green, remove mark |
| [PCB left grip](https://cart.jlcpcb.com/quote), 75 × 100 mm | 5 | €4.91 | `hardware/left-grip/left-grip-gerbers.zip` |
| [PCB right grip](https://cart.jlcpcb.com/quote), 75 × 100 mm | 5 | €4.91 | `hardware/right-grip/right-grip-gerbers.zip` |
| [Nexperia 74AHCT1G125GV,125 (SOT-753 = SOT-23-5), LCSC C12494](https://www.lcsc.com/search?q=C12494) | 10 (minimum) | $1.30 total | LED level shifter U2 |
| [UNI-ROYAL 0805W8F3300T5E, 330 Ω 0805 (LCSC C17630)](https://www.lcsc.com/search?q=C17630) – any 300–470 Ω works; 390 Ω is 0805W8F3900T5E | 100 (minimum) | $0.31 | R1 |
| [UNI-ROYAL 0805W8F1002T5E, 10 kΩ 0805](https://www.lcsc.com/search?q=0805W8F1002T5E) – optional, skip unless wanted | 0 or 100 | ≈ $0.30 | R2–R10, optional pull-ups (not fitted by default) |
| [Samsung CL21B104KBCNNNC, 100 nF 50 V X7R 0805 (LCSC C1711)](https://www.lcsc.com/search?q=C1711) | 20 (minimum) | $0.23 | C2 and the stick filters on both grips |
| [AISHI ERR1AM221E07OT, 220 µF 10 V, through hole D6.3 × L7 mm (LCSC C105293)](https://www.lcsc.com/search?q=C105293) | 20 (minimum) | $0.59 | C1 |
| [JST-PH vertical headers, **-K-S** versions](https://www.lcsc.com/search?q=B12B-PH-K-S): B12B-PH-K-S (C158028), B14B-PH-K-S (C158024), B5B-PH-K-S (C157993), B3B-PH-K-S (C131339) | 5, 5, 10, 10 | €2.53 total | J5/J1 left, J9/J1 right, J4, J7 and both J2 |
| [JST-PH housings](https://www.lcsc.com/search?q=PHR-12) PHR-12, PHR-14, PHR-5, PHR-3 + pre-crimped wires | to match | ≈ €6 | Cables between the boards; ask for pre-crimped leads |

Subtotal ≈ **€30** with shipping (choose the cheapest shipping; order the parts on
LCSC in the same checkout as the boards).

## Optional

| Item | Qty | Price | Shop | Note |
|------|-----|-------|------|------|
| [PETG filament 1 kg](https://www.amazon.fr/s?k=filament+PETG+1kg) | 1 | €20 | Amazon.fr | Only with your own printer; otherwise use a print service with the STL files |
| [Breadboard + jumper kit](https://www.amazon.fr/s?k=breadboard+kit+cables) | 1 | €10 | Amazon.fr | Only to try the controls before the PCBs arrive |

## Tools (Amazon.fr, only what is not already owned)

| Item | Qty | Price | Note |
|------|-----|-------|------|
| [S&R 13-piece Allen key set (1.27–10 mm)](https://www.amazon.fr/s?k=S%26R+13+Allen+Key+Set) | 1 | €11.00 | 1.5 mm key for the M2.5 × 30 shell screws |
| [Magnetic Phillips precision screwdriver set, 4 pieces](https://www.amazon.fr/s?k=Magnetic+Phillips+Screwdriver+Set+4+Pieces+Precision+PH0) | 1 | €12.99 | PH0 for M2/M2.5, PH1 for M3 |
| [Ainiv small flush side cutters](https://www.amazon.fr/s?k=Ainiv+Small+Side+Cutters) | 1 | €5.99 | Component leads, cable ties; not for the steel rod |
| [HASKYY set of 2 cutters 18 mm](https://www.amazon.fr/s?k=HASKYY+Set+of+2+Professional+Cutters+18mm) | 1 | €9.75 | Cutting the female headers, cleaning prints |
| [Junior hacksaw (scie à métaux junior)](https://www.amazon.fr/s?k=scie+a+metaux+junior) | 1 | ≈ €7 | Cutting the 2 mm stainless rod |
| [Swpeet 26-piece sanding and file set](https://www.amazon.fr/s?k=Swpeet+26+Pieces+Sanding+Paper+File) | 1 | €14.69 | Rod ends, header cuts, print cleanup |
| Soldering iron with temperature control, fine tip; 0.5–0.8 mm flux-core solder; flux pen; fine tweezers; desoldering wick; multimeter | – | – | If not already owned: choose with the owner |

Subtotal ≈ **€61**.

## Total

| Shop | Subtotal | Shipping |
|------|----------|----------|
| Waveshare (screen) | ≈ €75 | + shipping and import VAT |
| Kubii | €19 | €3.90 |
| Amazon.fr | €194 | usually free |
| NKON | €2.50 | ≈ €8 |
| JLCPCB + LCSC | €30 | included |
| Tools | €61 | usually free |
| **Total** | **≈ €401** plus screen shipping/VAT (+ €20 filament if printing) | |
