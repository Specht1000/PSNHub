# Architecture

## Native application

The Raspberry Pi owns display, touch, application state and online integration. C++17 with Qt 6 drives the application; Qt Quick/QML renders the interface.

`DashboardController` is a QObject. Q_PROPERTY exposes profile, connection status and busy/live/demo flags. Signals invalidate QML bindings when data changes. Q_INVOKABLE methods accept UI actions. The native profile parser requires a complete, versioned schema before publishing a response atomically.

The PSN integration uses PSNAWP 3.1.0 as a persistent Python subprocess with newline-delimited JSON messages. QProcess pipes NPSSO via stdin and receives a small JSON result over stdout. Qt's event loop stays responsive during network operations. Secrets are not command-line arguments, logs or persisted files. Only fixed error identifiers are accepted from the helper; raw stderr is discarded. This adapter can later be replaced behind the same schema with Qt Network if direct C++ PSN authentication becomes a learning objective.

A first snapshot displays the authenticated profile immediately. An initial complete PS3/PS4/PS5 earned-ID baseline suppresses historical notifications. The worker preserves completed initial indexing work across transient failures. C++ then schedules 60-second refreshes after completed batches. Changed title summaries trigger earned-ID comparisons, including all DLC groups; successful refreshes publish snapshots and individual trophy events. Batch commits prevent event loss on a partial error. A native FIFO shows each notification for eight seconds.

The application owns a live clock, successful-update time, cached/error status and exponential backoff; the Python worker owns PSN authentication and the in-memory baseline. No credentials, account cache or baseline are persisted. Disconnect kills the session, clears data and cancels timers. Reconnection creates a fresh baseline. The initial helper lookup uses the source directory; standalone packaging is pending.

## Hardware boundary

ESP32-S3 will own peripheral timing: addressable lighting, encoder input, ambient light readings and optional haptic feedback. It does not receive PSN credentials.

Planned transport: USB serial, newline-delimited versioned JSON with bounded messages, sequence IDs, acknowledgement and reconnect handling. Device commands will be idempotent and brightness capped. This transport is not implemented yet.

## Future synchronization

SQLite snapshots and baseline persistence may follow live account validation. Polling and exponential backoff are already implemented. First synchronization establishes a baseline without celebrating historical trophies. No realtime push capability is assumed.

## Statistics payload (ESP32-S3)

`app/Stats.cpp` derives collection statistics from the library summaries (no extra PSN requests): trophy points, completion, games at 100%, platinum games, per-platform totals, closest platinum and last played. `Stats::devicePayload` produces the first message for the planned serial link: single-line JSON under 512 bytes, for example

    {"v":1,"type":"stats","lvl":439,"t":[P,G,S,B],"games":276,"done":40,"avg":61,"pts":123456,"pf":{"PS3":[games,trophies],"PS4":[..],"PS5":[..]},"near":["Title",95],"last":"Title"}

It contains no credentials. Sending it over USB serial waits for the confirmed ESP32-S3 board and transport (native USB vs USB-UART).
