# Architecture

## Native application

The Raspberry Pi owns display, touch, application state and online integration. C++17 with Qt 6 drives the application; Qt Quick/QML renders the interface.

`DashboardController` is a QObject. Q_PROPERTY exposes profile, connection status and busy/live/demo flags. Signals invalidate QML bindings when data changes. Q_INVOKABLE methods accept UI actions. The native profile parser requires a complete, versioned schema before publishing a response atomically.

The PSN integration uses PSNAWP 3.1.0 as a persistent Python subprocess with newline-delimited JSON messages. QProcess pipes NPSSO via stdin and receives a small JSON result over stdout. Qt's event loop stays responsive during network operations. Secrets are not command-line arguments, logs or persisted files. Only fixed error identifiers are accepted from the helper; raw stderr is discarded. This adapter can later be replaced behind the same schema with Qt Network if direct C++ PSN authentication becomes a learning objective.

A first snapshot displays the authenticated profile immediately. An initial complete PS3/PS4/PS5 earned-ID baseline suppresses historical notifications. The worker preserves completed initial indexing work across transient failures. C++ then schedules 60-second refreshes after completed batches. Changed title summaries trigger earned-ID comparisons, including all DLC groups; successful refreshes publish snapshots and individual trophy events. Batch commits prevent event loss on a partial error. A native FIFO shows each notification for eight seconds.

The application owns a live clock, successful-update time, cached/error status and exponential backoff; the Python worker owns PSN authentication and the in-memory baseline. No credentials, account cache or baseline are persisted. Disconnect kills the session, clears data and cancels timers. Reconnection creates a fresh baseline. The initial helper lookup uses the source directory; standalone packaging is pending.

## Hardware boundary

ESP32-S3 will own peripheral timing: addressable lighting, encoder input, ambient light readings and optional haptic feedback. It does not receive PSN credentials.

Transport: USB CDC serial on the controller's native USB port (the same port is also a HID gamepad), newline-delimited versioned JSON, at most 512 bytes per line. `ControllerLink` (app/ControllerLink.cpp) finds the port by the firmware's USB strings (manufacturer "SpechtHub", product "PSNHub Controller") or Espressif's vendor id, rescans every 3 s, and is non-blocking on the event loop. `SPECHTHUB_CONTROLLER_PORT` forces a port. Live trophies become `{"v":1,"type":"trophy","seq":N,"grade":"P|G|S|B"}`; the stats payload is sent on every library change and again on reconnect. Trophies are not queued while the controller is absent. Demo, smoke-test and screenshot runs never open the port. The firmware sends `{"v":1,"type":"button","name":"..."}` events: `home` returns to the first page; `up`/`down`/`left`/`right`, `confirm`, `back`, `prev` and `next` drive the focus. Controller input puts the UI in pad mode (an aura marks the focused item); any touch or click switches to touch mode and hides it (`InputModeFilter`). The arrow keys, Enter and Esc do the same on a desktop; ack/error replies are read and discarded. The Device page shows whether the controller is connected.

## Future synchronization

SQLite snapshots and baseline persistence may follow live account validation. Polling and exponential backoff are already implemented. First synchronization establishes a baseline without celebrating historical trophies. No realtime push capability is assumed.

## Statistics payload (ESP32-S3)

`app/Stats.cpp` derives collection statistics from the library summaries (no extra PSN requests): trophy points, completion, games at 100%, platinum games, per-platform totals, closest platinum and last played. `Stats::devicePayload` produces the first message for the planned serial link: single-line JSON under 512 bytes, for example

    {"v":1,"type":"stats","lvl":439,"t":[P,G,S,B],"games":276,"done":40,"avg":61,"pts":123456,"pf":{"PS3":[games,trophies],"PS4":[..],"PS5":[..]},"near":["Title",95],"last":"Title"}

It contains no credentials. Sending it over USB serial waits for the confirmed ESP32-S3 board and transport (native USB vs USB-UART).

## Battery (Geekworm X1200)

`BatteryMonitor` (app/BatteryMonitor.cpp) reads the UPS fuel gauge on I2C bus 1, address 0x36 (MAX1704x registers: SOC 0x04, VCELL 0x02), and external power on GPIO6 through `pinctrl`, every 10 s on a worker thread. It only runs on Linux in live mode; when the gauge does not answer, `battery.available` is false and the UI hides the indicator (no simulated values). The header shows the level, the Device page shows level, voltage and charging state, and a banner warns at 10 % or less on battery. At 3 % or less on battery for three reads in a row the app runs `systemctl poweroff`. `scripts/setup-pi.sh` enables I2C. VERIFY the gauge model and scaling on the bought board.
