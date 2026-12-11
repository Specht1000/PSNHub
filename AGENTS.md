# Project instructions

- Explain decisions to the owner in Brazilian Portuguese; use English for code and technical documentation.
- Main platform: Raspberry Pi 5 (4 GB). ESP32-S3 controls peripherals.
- Main application: C++17 and Qt 6 Quick/QML, built with CMake. Python is limited to the PSNAWP adapter and the legacy demo host.
- Develop incrementally. Never present simulated data as live account data.
- Never expose, commit or log credentials. Avoid raw authentication exception output.
- Keep online I/O outside the UI thread and separate from hardware drivers.
- Verify exact hardware revisions and pin assignments before implementing firmware.
- Run the model tests and QML smoke test after relevant changes.
- Run native CTest and the Python adapter tests after changing the native application or PSN bridge.
