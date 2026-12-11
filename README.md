<div align="center">

# 🏆 PSNHub

**A desk-side PlayStation trophy companion for an ultrawide touchscreen.**

Live trophy alerts, a full trophy library, trophy-site statistics, platinum suggestions
from the web, and Spotify control on a Raspberry Pi 5.

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6.8](https://img.shields.io/badge/Qt-6.8%20Quick-41CD52?logo=qt&logoColor=white)
![Python](https://img.shields.io/badge/Python-PSNAWP%20bridge-3776AB?logo=python&logoColor=white)
![Raspberry Pi 5](https://img.shields.io/badge/Raspberry%20Pi-5-C51A4A?logo=raspberrypi&logoColor=white)
![Status](https://img.shields.io/badge/status-personal%20project-003791)

<img src="docs/screenshots/overview.png" alt="PSNHub overview screen with platinum, gold, silver and bronze counters" width="100%">

<sub>All screenshots use the built-in demo mode, so every value in them is simulated.</sub>

</div>

---

## ✨ Features

| | |
|---|---|
| 🔔 **Live trophy alerts** | PS3, PS4 and PS5 trophies appear about a minute after PSN syncs them, with name, game, platform and the time you earned them. |
| 📚 **Trophy library** | Every game and every trophy, DLC included, with earned and locked filters, rarity and earned time. |
| 📊 **Statistics** | Points, completion, rarity breakdown, trophies per month and per year (back to your first trophy), streaks, first, rarest and fastest platinum, and your rarest trophies. |
| 🎯 **Platinum suggestions** | Live PowerPyx roadmaps ranked by your taste: series you platinumed, games you started, how easy and how short. Guides open inside the app. |
| 🎵 **Spotify** | Now playing, playback controls, volume, playlists and Spotify Connect devices, updated in near real time. |
| 🌐 **Setup from a PC or phone** | A small web page on your home network, protected by a pairing code, for PSN and Spotify sign-in, appearance and updates. |
| 🔄 **Over-the-air updates** | Updates are downloaded and checked against their SHA-256 hash. Each version gets its own folder, the switch to the new one is atomic, and the previous one is kept for rollback. |
| 🎨 **Themes and languages** | Black, Blue and White PlayStation-toned themes, Português (BR) or English, and a 24 h or AM/PM clock. |

## 📸 Screens

<table>
  <tr>
    <td><img src="docs/screenshots/trophies.png" alt="Trophy library"><br><sub><b>Trophies</b>: every game, every trophy</sub></td>
    <td><img src="docs/screenshots/stats.png" alt="Statistics"><br><sub><b>Stats</b>: trophy-site style cards</sub></td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/platinums.png" alt="Platinum suggestions"><br><sub><b>Platinums</b>: what to platinum next</sub></td>
    <td><img src="docs/screenshots/device.png" alt="Device page"><br><sub><b>Device</b>: system info, OTA, appearance</sub></td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/theme-white.png" alt="White theme"><br><sub>White theme</sub></td>
    <td><img src="docs/screenshots/theme-black.png" alt="Black theme"><br><sub>Black theme</sub></td>
  </tr>
</table>

## 🧱 How it fits together

```mermaid
flowchart LR
    subgraph Pi["Raspberry Pi 5"]
        UI["QML interface<br/>1920×480 touch"]
        CPP["C++ core<br/>state · validation · timers"]
        PY["Python worker<br/>PSNAWP + PowerPyx feed"]
        WEB["Setup page<br/>:8080 + pairing code"]
        UI <--> CPP
        CPP <-- "JSON lines over stdin/stdout" --> PY
        CPP --- WEB
    end
    PY --> PSN[(PlayStation Network)]
    PY --> PPX[(PowerPyx RSS)]
    CPP --> SP[(Spotify Web API)]
    CPP --> OTA[(Update manifest)]
    PC["PC / phone browser"] --> WEB
    CPP -. "planned · stats payload" .-> ESP["ESP32-S3<br/>LEDs · sensors"]
```

- **QML** draws the interface. **C++** owns the state, checks every message from the worker and runs every network call asynchronously.
- The **Python worker** is the only code that talks to PSN. It runs as a separate process and receives commands over a private pipe.
- Sign-ins are stored only in the operating-system vault (Windows Credential Manager or Linux Secret Service). They are never written to a project file, a log or a command line.

## 🚀 Quick start (Windows dev machine)

```powershell
# 1. Build and run the tests (Qt 6.8.3 + MinGW in .tools/, see docs/DETAILS.md)
.\scripts\build.ps1

# 2. Try it with simulated data
.\scripts\run.ps1 -Demo

# 3. Run it with your account (the setup page appears on the Device tab)
.\scripts\run.ps1
```

Useful options: `-Tab 0..6` (6 is Spotify), `-Theme black|blue|white`, `-Lang pt|en`, `-Fullscreen`, `-Screenshot file.png`.

### Connect your PlayStation account

1. Open the address shown on the **Device** tab, for example `http://192.168.0.20:8080`, in a browser on your PC.
2. Type the **6-digit code** shown on the screen.
3. Sign in at playstation.com, open the NPSSO link on the page, and paste the 64-character value.
4. Done. With **Remember** on, the device signs in by itself at every start.

> [!WARNING]
> The NPSSO is a full login token. Paste it only into the setup page or the app's own dialog, never into chats, files or issues.

### Connect Spotify (Premium)

1. Create an app at [developer.spotify.com](https://developer.spotify.com/dashboard) with the redirect URI `http://127.0.0.1:43821/callback`.
2. Paste its **Client ID** on the setup page and press **Connect Spotify**.
3. Tap the green button in the header to open the player.

Sign-in uses PKCE, so no client secret is needed. The refresh token is kept in the OS vault.

## 🔐 Privacy and security

- Account data stays on the device: a trophy cache in `%LOCALAPPDATA%\SpechtHub` (`~/.cache/SpechtHub` on Linux) and sign-ins in the OS vault.
- The setup page needs the on-screen code. Five wrong codes lock it for a minute, and every change also needs a custom request header, so other websites cannot act through your browser.
- The page uses plain HTTP on the local network, so use it only on a network you trust.
- Updates must come from HTTPS and match the manifest's SHA-256 before they can be installed.

## 🧪 Tests

```powershell
.\scripts\build.ps1                                  # native: 9 CTest suites
.venv\Scripts\python -m unittest discover -s tests   # Python worker
```

The suites cover the PSN stream protocol and trophy detection, statistics, suggestion ranking, the guide parser, the setup server (pairing, lockout, rejected requests), Spotify PKCE and response parsing, and QML smoke tests. Tests use fixtures and never contact PSN.

## 🗂️ Project layout

```
app/                C++ core: controller, stats, device/OTA, setup server, Spotify, guide parser
spechthub/qml/      QML interface (Main.qml)
spechthub/web/      Setup page served to the PC or phone
spechthub/*.py      PSN worker, trophy tracker, stats cache, suggestions, vault helper
scripts/            build / run (Windows), apply-update / rollback (Pi)
tests/              Python unit tests and C++ test programs
docs/               Technical details, C++ walkthrough, screenshots
hardware/           Bill of materials (ESP32-S3 peripherals, planned)
```

## 🛣️ Roadmap

- [x] Live trophy alerts, trophy library, statistics, platinum suggestions
- [x] Setup page, OTA updates, themes and languages, Spotify control
- [ ] Deploy and calibrate on the Raspberry Pi 5 touchscreen
- [ ] Spotify audio output on the Pi (raspotify) with Bluetooth speakers
- [ ] ESP32-S3 firmware: trophy LEDs and ambient light

## 📖 More

- [Technical details](docs/DETAILS.md): trophy detection, caching, rate limits, fonts, rebuilding the toolchain
- [C++ walkthrough](docs/CPP_WALKTHROUGH.md): a guided tour of the native code

> [!NOTE]
> PSNHub is a personal, non-commercial project. It is not affiliated with or endorsed by Sony Interactive Entertainment, PlayStation, Spotify or PowerPyx. It uses the unofficial [PSNAWP](https://github.com/isFakeAccount/psnawp) library, and the game guides are read from PowerPyx's public RSS feed.
