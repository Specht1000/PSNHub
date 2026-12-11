# PSNHub handheld – PCB specification (draft v0.1)

Input for the KiCad design (to be drawn with the KiCAD-MCP-Server workflow).
Everything marked **VERIFY** must be checked against the exact part/revision in
hand before layout is frozen. No board should be ordered from this draft alone.

## 1. System overview

| Block | Part | Connection |
|------|------|-----------|
| Main computer | Raspberry Pi 5, 8 GB | — |
| Display | Waveshare 8.8-DSI-TOUCH-A (1920×480, landscape) | Pi DSI ribbon (not on our PCB) |
| Power | Pi 5 UPS board, 2–4 × 18650, 5 V / 5 A (Geekworm X120x class) | Under the Pi (not on our PCB) |
| Input controller | **ESP32-S3-DevKitC-1 (N16R8)** plugged into our PCB | Native USB (GPIO19/20) → Pi USB-A, enumerates as USB HID gamepad |
| Audio | MAX98357A I2S amp + 4 Ω 2–3 W speaker | Pi 5 I2S pins via cable |
| Status light | 1–3 × WS2812B | ESP32-S3 GPIO |

Physical layout: screen in the middle (~30 cm wide unit), one grip on each side.
That gives **three PCBs**:

- **Core board (behind the screen, 110 × 58 mm):** DevKitC-1 socket, optional pull-ups, LED driver, amp, all cables (Pi I2S, LEDs, both grips).
- **Left grip board:** left stick, D-pad, L shoulder, Select. Passive, 12-pin cable to core J5.
- **Right grip board:** right stick, South/East/West/North, R shoulder, Start, Home. Passive, 14-pin cable to core J9.
- **Shoulder buttons:** microswitches wired by cable (or small daughter boards).

## 2. ESP32-S3-DevKitC-1 pin assignment

Rules used (from the ESP32-S3 datasheet; **VERIFY against the DevKitC-1 revision**):

- GPIO19/20: native USB D-/D+ — used for the Pi link, not available.
- GPIO35/36/37: octal PSRAM on N16R8 — **do not use**.
- GPIO0, 3, 45, 46: strapping pins — not used.
- GPIO43/44: UART0 (console) — kept free for debug.
- GPIO38 (v1.1) / GPIO48 (v1.0): onboard RGB LED — avoided on both revisions.
- Analog inputs on **ADC1** only (GPIO1–10), as ADC2 conflicts with Wi-Fi.
- Buttons: active-low, internal pull-ups, with optional external 10 kΩ pull-up pads.

| GPIO | Signal | Board | Type |
|------|--------|-------|------|
| 4 | LSTICK_X | Left | ADC1_CH3 |
| 5 | LSTICK_Y | Left | ADC1_CH4 |
| 6 | RSTICK_X | Main | ADC1_CH5 |
| 7 | RSTICK_Y | Main | ADC1_CH6 |
| 8 | DPAD_UP | Left | in, pull-up |
| 9 | DPAD_DOWN | Left | in, pull-up |
| 10 | DPAD_LEFT | Left | in, pull-up |
| 11 | DPAD_RIGHT | Left | in, pull-up |
| 12 | BTN_L1 | Left (shoulder) | in, pull-up |
| 13 | BTN_L2 | Left (shoulder) | in, pull-up |
| 14 | BTN_L3 (stick click) | Left | in, pull-up |
| 15 | BTN_SELECT | Left | in, pull-up |
| 16 | BTN_SOUTH | Main | in, pull-up |
| 17 | BTN_EAST | Main | in, pull-up |
| 18 | BTN_WEST | Main | in, pull-up |
| 21 | BTN_NORTH | Main | in, pull-up |
| 39 | BTN_R1 | Main (shoulder) | in, pull-up |
| 40 | BTN_R2 | Main (shoulder) | in, pull-up |
| 41 | BTN_R3 (stick click) | Main | in, pull-up |
| 1 | BTN_START | Main | in, pull-up |
| 2 | BTN_HOME | Main | in, pull-up |
| 47 | LED_DATA (3.3 V) | Main | out → level shifter |
| 42 | spare | — | test pad |

Face buttons use neutral names (South/East/West/North); the case and labels are an
original design, not Sony shapes or symbols.

## 3. Raspberry Pi 5 connections

| Function | Pi header pin | BCM GPIO | Goes to |
|---------|---------------|----------|---------|
| 5 V | 2 (or 4) | — | AMP_VIN |
| GND | 6 | — | AMP_GND |
| I2S BCLK | 12 | GPIO18 | MAX98357A BCLK |
| I2S LRCLK | 35 | GPIO19 | MAX98357A LRC |
| I2S DATA | 40 | GPIO21 | MAX98357A DIN |
| USB-A | any port | — | DevKitC-1 "USB" port (native, **not** the UART port) |

**VERIFY:** the UPS board pins (X120x uses I2C GPIO2/3 and a power-loss GPIO) and
the display power/touch wiring do not collide with GPIO18/19/21. Enable the amp
with the `max98357a` device-tree overlay.

## 4. Power rules

- ESP32-S3 and LEDs are powered from the Pi via the USB cable (DevKitC 5 V pin).
  1–3 WS2812B ≈ 180 mA max: within USB budget. Firmware caps brightness.
- The amp uses a **separate net `PI_5V`** from the Pi header. **Do not connect
  `PI_5V` to the DevKitC `5V` net** (avoid backfeeding). Grounds are common.
- Do not power LEDs from the 3.3 V regulator or a GPIO.

## 5. Bill of materials (PCB-related)

KiCad library names are suggestions (**VERIFY** each exists in the installed
KiCad 9/10 libraries and matches the bought part). Prefer through-hole / large SMD
for hand soldering.

### Core board

| Ref | Qty | Part | Value / note | Symbol | Footprint |
|-----|-----|------|-------------|--------|-----------|
| J1, J2 | 2 | Female header 1×22, 2.54 mm | DevKitC-1 socket; rows 22.86 mm apart (vendor footprint, drawn as one symbol U1) | Connector_Generic:Conn_01x22 | Connector_PinSocket_2.54mm:PinSocket_1x22_P2.54mm_Vertical |
| U1 | 1 | Analog thumbstick with push (PS4-style 3D, 2 × 10 kΩ pots) | Right stick; footprint **VERIFY** from the bought part, or use a 5-pin header to a stick module | custom | custom / PinHeader_1x05 |
| U2 | 1 | 74AHCT1G125 | 3.3 V → 5 V LED data buffer | 74xGxx:74AHCT1G125 | Package_TO_SOT_SMD:SOT-23-5 |
| R1 | 1 | Resistor | 330–470 Ω, LED data series | Device:R | Resistor_SMD:R_0805 |
| C1 | 1 | Electrolytic | 100–470 µF ≥ 6.3 V, LED 5 V bulk | Device:C_Polarized | Capacitor_THT:CP_Radial_D6.3mm_P2.50mm |
| C2 | 1 | Ceramic | 100 nF: U2 decoupling | Device:C | Capacitor_SMD:C_0805 |
| R2–R12 | 11 | Resistor (DNP option) | 10 kΩ optional pull-ups | Device:R | Resistor_SMD:R_0805 |
| A1 | 1 | MAX98357A breakout | Socket 1×7, Adafruit order; GAIN/SD open; speaker on the breakout terminal | Connector_Generic:Conn_01x07 | PinSocket_1x07_P2.54mm_Vertical |
| TP1, TP2 | 2 | Test pad | GPIO42 spare, GND | Connector:TestPoint | TestPoint_THTPad_D1.5mm_Drill0.7mm |
| J4 | 1 | Pi I2S cable | JST-PH 5-pin (5V, GND, BCLK, LRC, DIN) → Dupont on Pi header | Conn_01x05 | JST_PH_B5B-PH-K_1x05 |
| J5 | 1 | Left grip cable | JST-PH 12-pin, through-hole (hand soldering) | Conn_01x12 | JST_PH_B12B-PH-K_1x12_P2.00mm_Vertical |
| J9 | 1 | Right grip cable | JST-PH 14-pin, through-hole | Conn_01x14 | JST_PH_B14B-PH-K_1x14_P2.00mm_Vertical |
| J7 | 1 | LED cable | JST-PH 3-pin (5V, DATA, GND) | Conn_01x03 | JST_PH_B3B-PH-K |
| H1–H4 | 4 | Mounting hole | M2.5 | Mechanical:MountingHole | MountingHole_2.7mm_M2.5 |

### Left grip board

| Ref | Qty | Part | Note | Footprint |
|-----|-----|------|------|-----------|
| SW1–SW4 | 4 | Tactile 6×6 mm | D-pad | Button_Switch_THT:SW_PUSH_6mm |
| SW5 | 1 | Tactile 6×6 mm | Select | Button_Switch_THT:SW_PUSH_6mm |
| U1 | 1 | Analog thumbstick with push | Left stick (**VERIFY**) | custom |
| C1, C2 | 2 | 100 nF | LSTICK_X/Y ADC filter (place near the ESP side is also fine) | C_0805 |
| J1 | 1 | 12-pin cable to core board | mates with core J5 | JST_PH_B12B-PH-K |
| J2 | 1 | Left shoulder cable | JST-PH 3-pin (L1, L2, GND) | JST_PH_B3B-PH-K |
| H1–H2 | 2 | Mounting hole M2.5 | | MountingHole_2.7mm_M2.5 |

Left cable J5/J1 pinout (12): 3V3, GND, LSTICK_X, LSTICK_Y, DPAD_UP, DPAD_DOWN,
DPAD_LEFT, DPAD_RIGHT, BTN_L1, BTN_L2, BTN_L3, BTN_SELECT.

### Right grip board

| Ref | Qty | Part | Note | Footprint |
|-----|-----|------|------|-----------|
| SW1–SW4 | 4 | Tactile 6×6 mm | South/East/West/North | Button_Switch_THT:SW_PUSH_6mm |
| SW5, SW6 | 2 | Tactile 6×6 mm | Start, Home | Button_Switch_THT:SW_PUSH_6mm |
| J3 | 1 | 5-pin header to right stick | 3V3, GND, X, Y, click | PinHeader_1x05 |
| C1, C2 | 2 | 100 nF | RSTICK_X/Y ADC filter | C_0805 |
| J1 | 1 | 14-pin cable to core board | mates with core J9 | JST_PH_B14B-PH-K |
| J2 | 1 | Right shoulder cable | JST-PH 3-pin (R1, R2, GND) | JST_PH_B3B-PH-K |
| H1–H2 | 2 | Mounting hole M2.5 | | MountingHole_2.7mm_M2.5 |

Right cable J9/J1 pinout (14): 3V3, GND, RSTICK_X, RSTICK_Y, BTN_SOUTH, BTN_EAST,
BTN_WEST, BTN_NORTH, BTN_R1, BTN_R2, BTN_R3, BTN_START, BTN_HOME, GND.

### Off-board

| Qty | Part | Note |
|-----|------|------|
| 4 | Lever microswitch | L1/L2/R1/R2 |
| 1–3 | WS2812B (module or PLCC4 on a tiny board) + 100 nF each | Status light |
| 1 | 4 Ω 2–3 W speaker, 28–40 mm | Trophy sounds + Spotify |
| 1 | USB-A ↔ USB-C (or micro, per DevKitC revision) short data cable | DevKitC native port → Pi |

## 6. Stick wiring

Each pot: one end to 3V3, other end to GND, wiper to the ADC pin, 100 nF from the
wiper to GND. Never feed 5 V into an ADC pin. Stick click → GPIO with pull-up.

## 7. Open items before layout

1. **VERIFY** DevKitC-1 board revision (v1.0 / v1.1) and USB connector type.
2. Buy the thumbsticks and measure/obtain the footprint.
3. Confirm the MAX98357A breakout pinout and the UPS/display GPIO usage.
4. Board outlines come from the case design (grip shape, screen bezel, screw bosses).
5. Prototype the full pin map on a breadboard with the firmware before ordering PCBs.
