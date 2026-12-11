# PSNHub — technical details

The [README](../README.md) is the overview; this page keeps the detailed behaviour notes.

> Formerly SpechtHub. Internal names (the `spechthub` Python package, executable, data folders and vault entries) keep the old name so saved logins and caches keep working.

A native C++17 / Qt 6 Quick touchscreen dashboard for Raspberry Pi 5 (8 GB), with an ESP32-S3 peripheral controller planned. QML owns the visuals; C++ owns application state, validation and asynchronous process integration.

## Run the native application on Windows

The project-local development kit is Qt 6.8.3 + MinGW 13.1. It is under `.tools/` and excluded from version control. The Python virtual environment contains PSNAWP 3.1.0, used only by the isolated PSN adapter.

```powershell
.\scripts\build.ps1
.\scripts\run.ps1
.\scripts\run.ps1 -Connect
```

The default screen starts disconnected with empty values. It never substitutes mock values for a failed PSN query.

```powershell
.\scripts\run.ps1 -Demo
.\scripts\run.ps1 -Fullscreen
.\scripts\run.ps1 -Demo -Screenshot artifacts/native-demo.png
```

## Load your real PSN data

1. Sign in to your account on the PlayStation website in your browser.
2. In the native app, select **Device > Connect PSN > Open Sony NPSSO page**. This opens `https://ca.account.sony.com/api/v1/ssocookie` in your own browser.
3. Copy only the 64-character `npsso` value. Paste it into the app's password field and confirm. Do not send it in chat, paste it into source files, or commit it.
4. Return to Overview or Games. A successful response displays the authenticated online ID, level, four trophy counters, and up to three recently updated trophy titles. The header changes to **PSN / CONNECTED**.

The C++ host sends NPSSO over a private stdin pipe to a persistent Python worker. It never uses command-line arguments or a token file. The worker retains the authenticated PSNAWP session in memory, including token refresh support. Disconnect or application exit terminates the worker and clears displayed personal data. PSNAWP may create its own temporary request-rate database, which is not an account-data cache.

## Automatic login

The login dialog has **Remember on this device** (on by default). After PSN accepts the NPSSO, the Python helper stores it in the operating system credential vault through `keyring` (Windows Credential Manager; Secret Service on Linux). It is never written to a project file, and the C++ process never reads it back: at startup the app sends `@stored` and the helper loads the login itself. A rejected saved login is deleted automatically. **Device > Forget saved login** removes it. Use `--no-auto-connect` to skip it for one launch. On a Pi without a running Secret Service, saving fails safely and you connect manually.

## Trophy library

The **Trophies** page lists every PS3/PS4/PS5 game in your collection (updated with each refresh). Selecting a game requests all of its trophies, including DLC groups and locked trophies, with earned time and rarity. Lists are cached in memory for the session only.

## Statistics and local trophy cache

The **Stats** page follows trophy-site conventions: trophy points, completion, games at 100%, platinums, unearned trophies, rarity distribution (PSN ultra rare / very rare / rare / common) and average rarity, trophies per month, first trophy, first/latest/rarest/fastest platinum, best day, current and longest streak, trophies per day, the five rarest trophies and per-platform totals.

Rarity and dates need one request per played game (the user-progress endpoint, without trophy names). Results are stored in `%LOCALAPPDATA%\SpechtHub\trophy-cache.json` (`~/.cache/SpechtHub` on Linux), keyed by account and by each title's PSN `lastUpdated` value. Later launches download only titles that changed. Opened trophy lists (names and descriptions) are cached the same way, so the Trophies page opens instantly afterwards. The cache contains no credentials; **Forget saved login** deletes it.

The first full scan runs in the background with its own budget (120 requests per 15 minutes) so refreshes and taps keep working; a library of ~280 games completes in roughly 15–30 minutes, and the page fills in progressively.

## Platinum plan

The **Plan** page suggests platinums by taste. Sources:

- Optional private notes: `platinum_roadmap.json` next to the caches (`%LOCALAPPDATA%\SpechtHub`), never in the repository. Matching entries add tips and a small taste bonus.
- Live PowerPyx trophy roadmaps, read by the device itself from the public RSS feed `https://www.powerpyx.com/trophy-guide/feed/` (robots.txt allows it). The first run reads up to 30 pages with 2 s pauses (~300 posts, ~236 platinum roadmaps); afterwards only new posts, at most once a day. Cached in `%LOCALAPPDATA%\SpechtHub\powerpyx-guides.json`; offline keeps the last copy. No PSN request budget is used.

Ranking uses the PSN library: same franchise as a platinumed game (+3), roadmap entry (+2), already started (+progress), easier and shorter, offline. Already platinumed titles are hidden; "Termine o que começou" lists unfinished games at 50%+. Filters: For you, roadmap, web, quick (≤15 h), easy (≤3/10), offline. Guide links open only `https://www.powerpyx.com/` URLs.

## Automatic trophy updates

After connecting, the dashboard displays a profile snapshot (with the PSN avatar) and the full game library. The baseline uses only the paginated title summaries (earned count per trophy type for every PS3/PS4/PS5 title), so it is ready in a few requests instead of one detail request per game. Initial history is never celebrated.

When a title changes for the first time in a session, its trophy details are fetched and the count increase per type identifies the new trophies (most recently earned first; equal timestamps fall back to the higher trophy ID). After that, the title's earned IDs are compared exactly.

C++ requests a refresh every 60 seconds after the previous successful batch. The worker scans all title summaries, retrieves details only for changed titles, and compares earned IDs with the session baseline. New trophies are queued for eight-second notifications showing name, game, platform and actual earned time. The algorithm also detects previously earned offline trophies synchronized after the baseline, without relying on timestamp order. Multiple notifications are not overwritten. Collection changes are committed only after a successful refresh, so failed requests do not consume pending events.

The header clock updates each second. Last-update time changes after a successful snapshot and whenever a new trophy arrives; the header also shows the latest trophy time. Earned time is the timestamp supplied by PSN, converted to local time. Console-to-PSN synchronization and request pacing affect latency: this is polling, not an instant push feed. Reconnecting establishes a fresh baseline rather than replaying trophies earned while the dashboard was closed.

Transient errors retain the last snapshot marked as cached, with exponential retry delay (up to 15 minutes). HTTP throttling waits 15 minutes. Authentication/privacy errors stop tracking and require reconnecting. A 180-second inactivity deadline protects each request phase; progress messages reset it during initial indexing. The trophy baseline is never persisted; the only stored credential is the optional vault entry described above.

Validation: native CTest and Python fixtures cover the stream protocol, history suppression, PS3/PS4/PS5 events, offline synchronization, deduplication and interrupted requests. A real endpoint responded HTTP 401 without authentication. Successful owner-account tracking still requires local NPSSO entry and live validation.

## Typography and colors

The theme uses PlayStation-inspired blue, white and dark neutral colors. Native Qt selects an installed SST family when available, otherwise Arial or a system fallback. SST is Sony's typeface developed with Monotype; it is not bundled. An owner-provided font can be loaded without code changes:

```powershell
$env:SPECHTHUB_FONT = 'C:\path\to\your\SST.ttf'
.\scripts\run.ps1
```

References: https://www.sony.com/en/SonyInfo/design/stories/sst-font/interview02.html and https://www.monotype.com/fonts/sst

## Install the development dependencies again

```powershell
python -m venv .venv
.venv\Scripts\python -m pip install -r requirements-psn.txt aqtinstall ninja
.venv\Scripts\python -m aqt install-qt windows desktop 6.8.3 win64_mingw -O .tools/Qt --archives qtbase qtdeclarative qtsvg qtshadertools qttools
.venv\Scripts\python -m aqt install-qt windows desktop 6.8.3 win64_mingw -O .tools/Qt --modules qtserialport
.venv\Scripts\python -m aqt install-tool windows desktop tools_mingw1310 qt.tools.win64_mingw1310 -O .tools/Qt
.\scripts\build.ps1
```

CMake 3.21+ must be on PATH. The build script accepts `-QtRoot` and `-CompilerBin` for another compatible installation. The run script sets PATH only for its child process environment; it does not change Windows settings.

On a Raspberry Pi 5 running Raspberry Pi OS Bookworm (desktop), `sh scripts/setup-pi.sh` does the whole first setup: packages, `dialout`/`input` groups, the `max98357a` overlay, build and tests, the Python venv, a `spechthub.service` systemd user unit that starts the app fullscreen at login (the OTA installer restarts it), and the raspotify device name. It is idempotent and has not yet been run on real hardware.

On other Linux systems, use a Qt 6.8+ development kit with Quick, QuickControls2 and SerialPort (`qt6-serialport-dev` on Raspberry Pi OS; add the user to the `dialout` group for `/dev/ttyACM*`), configure with `cmake -S . -B build`, then `cmake --build build`. Create `.venv` and install `requirements-psn.txt`. Deployment and touchscreen validation on the actual Pi remain pending. The initial executable locates its helper relative to the source directory recorded at build time; a standalone distribution package is future work.

## Learn the code

Read [docs/CPP_WALKTHROUGH.md](CPP_WALKTHROUGH.md) for a guided path through the C++ application and Qt bindings.

- `app/main.cpp`: application startup, command-line options and QML engine.
- `app/DashboardController.h/.cpp`: QObject properties, signals, slots and QProcess lifecycle.
- `app/Profile.h/.cpp`: validate and map JSON into QML-friendly values.
- `spechthub/qml/Main.qml`: PSN-inspired interface, native bindings and local authentication dialog.
- `spechthub/psn_bridge.py` and `tracker.py`: persistent read-only PSNAWP session and trophy detection with sanitized errors.

No official branding assets are bundled. Tap the platinum card or use Device > Preview platinum for an explicitly simulated notification.

## Validation

`build.ps1` compiles the program and runs CTest, including data validation, async process integration, and disconnected/demo QML smoke checks. These tests use fixtures and never contact PSN.

```powershell
.venv\Scripts\python -m unittest discover -s tests
.\scripts\run.ps1 -SmokeTest
```

The original PySide6 host remains as a legacy demo-only preview: `python -m spechthub`. Its Connect action is disabled. Install `requirements.txt` only if you need that preview; the native GUI does not use PySide6.

## Hardware

See [hardware/BOM.md](../hardware/BOM.md). ESP32 firmware requires the exact board revision and final wiring. No peripheral driver is implemented yet.

## Device information and over-the-air updates

The Device tab shows the app version, board model, OS, kernel, memory, storage,
temperature (Raspberry Pi) and uptime, refreshed every 5 seconds while visible.

Updates are read from an HTTPS manifest set with `SPECHTHUB_UPDATE_URL` (or the
`update/manifest` setting). The app checks 30 s after start and then daily:

```json
{ "version": "0.3.0", "notes": "What changed",
  "packages": { "linux-arm64": { "url": "https://…/spechthub-0.3.0-arm64.tar.gz",
                                 "sha256": "<64 hex>", "size": 12345678 } } }
```

The package is downloaded in the background, checked against its SHA-256 and
installed with `scripts/apply-update.sh`: each version goes to
`/opt/spechthub/releases/<version>`, `current` is switched atomically and
`previous` is kept for `scripts/rollback-update.sh`. Before shipping to other
people, sign the manifest (e.g. Ed25519) so a compromised server cannot push code.

## In-app guide reader

Suggestion cards open PowerPyx guides inside the app (the device has no browser):
the page is fetched over HTTPS and shown as headings, paragraphs and list items.

## Spotify

A Spotify button in the header opens the music page: now playing (cover, progress,
play/pause, next/previous, shuffle, repeat, volume), the owner's playlists and the
Spotify Connect devices. It uses the Spotify Web API (Premium needed for control),
refreshing every 1.5 s while the page is open and every 15 s otherwise.

Setup from the PC page: create an app at developer.spotify.com with the redirect URI
`http://127.0.0.1:43821/callback`, paste its Client ID, press Connect and, when signing
in from another computer, paste the redirected address back. Sign-in uses PKCE (no
client secret); the refresh token is kept in the OS vault via `spechthub.vault`.

Clock: tap it to switch between 24 h and AM/PM (remembered).
