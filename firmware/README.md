# PSNHub controller firmware

Firmware for the ESP32-S3-DevKitC-1 (N16R8) on the core board. Pin map:
[include/pins.h](include/pins.h), matching `hardware/core-board` and
`docs/hardware/pcb-spec.md`.

## What it does

- **USB HID gamepad** on the native USB port: left stick (X/Y), right stick (Z/Rz),
  d-pad as a hat switch, and 13 buttons. Button numbers follow the Linux
  evdev names, so the Pi sees South/East/North/West as `BTN_SOUTH`/`BTN_EAST`/
  `BTN_NORTH`/`BTN_WEST`, Home as `BTN_MODE`.
- **Status LEDs** (3 x WS2812B on GPIO47): dim blue at boot, a colour set by
  the Pi, and a 3-second blink in the trophy grade colour. Brightness is capped
  at 64/255.
- **Serial link** (USB CDC on the same native port): newline-delimited JSON,
  at most 512 bytes per line.

| Pi -> controller | Effect |
|---|---|
| `{"v":1,"type":"ping","seq":1}` | ack only |
| `{"v":1,"type":"led","seq":2,"rgb":[0,0,40]}` | sets the base colour |
| `{"v":1,"type":"trophy","seq":3,"grade":"P"}` | blinks P/G/S/B colour for 3 s |
| `{"v":1,"type":"stats",...,"near":["Title",95]}` | stats payload; closest platinum at 90 % or more makes the idle LEDs breathe gold |

The Pi app sends these through `app/ControllerLink.cpp`: every live trophy and
the stats after each library update (never demo data).

Controller -> Pi: `{"v":1,"type":"button","name":"..."}` for menu navigation:
`up`/`down`/`left`/`right` from the d-pad or the left stick (past 80 of 127,
repeating after 400 ms every 120 ms while held), `confirm` (South), `back`
(East), `prev`/`next` (L1/R1) and `home` (the app goes back to its first page).

Replies: `{"v":1,"type":"ack","seq":N}` or
`{"v":1,"type":"error","seq":N,"code":"bad_message"|"too_long"}`.
The controller never receives credentials.

## Sticks

Keep both sticks still while the board powers on: the centre is measured at
boot. Full travel is learned while you play, so the first full push of each
direction calibrates it.

## Build, flash, test

```powershell
pio run -e devkitc                 # build
pio run -e devkitc -t upload       # flash through the "UART" USB port
pio device monitor                 # debug console (UART0, 115200)
pio test -e native                 # logic tests on the PC (needs g++ in PATH)
```

After flashing, connect the **"USB"** port (native, not "UART") to the Pi. On
the Pi, check it with `evtest` (gamepad) and `ls /dev/ttyACM*` (serial link).
