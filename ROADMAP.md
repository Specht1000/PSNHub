# Roadmap

1. Native C++17 / Qt Quick application and hardware selection — initial implementation present.
2. Validate authenticated PSN summary and recent titles with the owner — native authentication UI and PSNAWP adapter present; unauthenticated endpoint returned HTTP 401, successful owner-account validation pending.
3. Persist snapshots and the earned-ID baseline in SQLite. In-memory baseline detection and background polling are implemented.
4. Expand the bound overview and game cards into a trophy gallery and individual game views.
5. Deploy to Raspberry Pi; verify display rotation, touch mapping, startup and thermal behavior.
6. Confirm ESP32-S3 board, GPIO availability and purchased modules; implement serial protocol and firmware.
7. Integrate lighting, encoder and light sensor; then optional sound and haptics.
8. Design and print the enclosure after measuring the actual display PCB and connectors.
