#!/bin/sh
# First-time setup of a Raspberry Pi 5 (Raspberry Pi OS Bookworm, desktop) for PSNHub.
# Run from the repository on the Pi, as the normal desktop user (not root):
#     sh scripts/setup-pi.sh
# Safe to run again: every step checks before changing anything.
#
# What it does
#   1. Installs build and runtime packages (Qt 6, CMake, Python venv, evtest).
#   2. Adds the user to "dialout" (controller serial link) and "input" (evtest).
#   3. Enables the MAX98357A I2S amplifier overlay in /boot/firmware/config.txt.
#   4. Builds the app (build/) and runs the native tests.
#   5. Creates the Python venv for the PSN worker.
#   6. Installs a systemd user service that starts PSNHub fullscreen at login.
#   7. Names the raspotify Spotify Connect device "PSNHub" if raspotify is installed.
# It never reads, writes or prints PSN or Spotify credentials.
set -eu

REPO="$(cd "$(dirname "$0")/.." && pwd)"
CONFIG_TXT=/boot/firmware/config.txt
REBOOT_NEEDED=0

say() { printf '\n==> %s\n' "$*"; }

if [ "$(id -u)" -eq 0 ]; then
    echo "Run this as your normal user; it uses sudo where needed." >&2
    exit 1
fi
if ! grep -q "Raspberry Pi 5" /proc/device-tree/model 2>/dev/null; then
    echo "Warning: this does not look like a Raspberry Pi 5; continuing anyway." >&2
fi

say "1/7 Packages"
sudo apt-get update
sudo apt-get install -y \
    build-essential cmake ninja-build git \
    qt6-base-dev qt6-declarative-dev qt6-serialport-dev qt6-svg-dev qt6-tools-dev \
    qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
    qml6-module-qtquick-window qml6-module-qtqml-workerscript qml6-module-qtquick-templates \
    python3-venv python3-pip evtest i2c-tools

# X1200 UPS battery gauge (I2C 0x36) is read by the app over /dev/i2c-1.
if command -v raspi-config >/dev/null; then
    if [ "$(sudo raspi-config nonint get_i2c)" != "0" ]; then
        sudo raspi-config nonint do_i2c 0
        echo "I2C enabled"
        REBOOT_NEEDED=1
    fi
fi

say "2/7 Groups"
for group in dialout input i2c; do
    if id -nG "$USER" | tr ' ' '\n' | grep -qx "$group"; then
        echo "already in $group"
    else
        sudo usermod -aG "$group" "$USER"
        echo "added to $group (takes effect after logging in again)"
        REBOOT_NEEDED=1
    fi
done

say "3/7 I2S amplifier (MAX98357A on GPIO18/19/21)"
if grep -qE '^dtoverlay=max98357a' "$CONFIG_TXT"; then
    echo "overlay already enabled"
else
    sudo cp "$CONFIG_TXT" "$CONFIG_TXT.psnhub-backup"
    printf '\n# PSNHub: MAX98357A I2S amplifier\ndtoverlay=max98357a\n' | sudo tee -a "$CONFIG_TXT" >/dev/null
    echo "overlay added (backup: $CONFIG_TXT.psnhub-backup)"
    REBOOT_NEEDED=1
fi

say "4/7 Build and native tests"
cmake -S "$REPO" -B "$REPO/build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$REPO/build" --parallel 4
QT_QPA_PLATFORM=offscreen ctest --test-dir "$REPO/build" --output-on-failure

say "5/7 Python worker"
if [ ! -x "$REPO/.venv/bin/python" ]; then
    python3 -m venv "$REPO/.venv"
fi
"$REPO/.venv/bin/python" -m pip install --upgrade pip >/dev/null
"$REPO/.venv/bin/python" -m pip install -r "$REPO/requirements-psn.txt"

say "6/7 Autostart service"
# OTA updates install into /opt/spechthub/current; until the first update the
# service runs the binary built from this repository.
UNIT_DIR="$HOME/.config/systemd/user"
mkdir -p "$UNIT_DIR"
cat > "$UNIT_DIR/spechthub.service" <<EOF
[Unit]
Description=PSNHub trophy companion
PartOf=graphical-session.target
After=graphical-session.target

[Service]
Type=simple
ExecStart=/bin/sh -c 'if [ -x /opt/spechthub/current/SpechtHub ]; then exec /opt/spechthub/current/SpechtHub --fullscreen; else exec "$REPO/build/SpechtHub" --fullscreen; fi'
Restart=on-failure
RestartSec=5

[Install]
WantedBy=graphical-session.target
EOF
systemctl --user daemon-reload
systemctl --user enable spechthub.service
echo "service enabled: starts at the next desktop login"

say "7/7 Spotify Connect (raspotify)"
if [ -f /etc/raspotify/conf ]; then
    if grep -qE '^LIBRESPOT_NAME="PSNHub"' /etc/raspotify/conf; then
        echo "raspotify already named PSNHub"
    else
        sudo sed -i 's/^#\?LIBRESPOT_NAME=.*/LIBRESPOT_NAME="PSNHub"/' /etc/raspotify/conf
        grep -q '^LIBRESPOT_NAME=' /etc/raspotify/conf || echo 'LIBRESPOT_NAME="PSNHub"' | sudo tee -a /etc/raspotify/conf >/dev/null
        sudo systemctl restart raspotify
        echo "raspotify device renamed to PSNHub"
    fi
else
    echo "raspotify is not installed. Install it from https://dtcooper.github.io/raspotify/"
    echo "and run this script again to name the device PSNHub."
fi

say "Done"
echo "Next: plug the controller's native USB port into the Pi, then check:"
echo "  evtest                      -> 'PSNHub Controller' must be listed"
echo "  ls /dev/ttyACM*             -> serial link for trophies and LEDs"
echo "  speaker-test -c2 -twav      -> sound through the MAX98357A (after reboot)"
if [ "$REBOOT_NEEDED" -eq 1 ]; then
    echo
    echo "Reboot now to apply the group and overlay changes: sudo reboot"
fi
