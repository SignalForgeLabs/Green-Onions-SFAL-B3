#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "================================================================"
echo " Signal Forge Audio Labs — Green Onions Installer (Linux)"
echo "================================================================"

BIN_DIR="${HOME}/.local/bin"
VST3_DIR="${HOME}/.vst3"
APP_DIR="${HOME}/.local/share/applications"
ICON_DIR="${HOME}/.local/share/icons/hicolor"

mkdir -p "${BIN_DIR}" "${VST3_DIR}" "${APP_DIR}" \
         "${ICON_DIR}/512x512/apps" "${ICON_DIR}/128x128/apps" "${ICON_DIR}/scalable/apps"

echo "[1/5] Installing Standalone binary -> ${BIN_DIR}/green-onions"
install -m 755 "${SCRIPT_DIR}/Green Onions" "${BIN_DIR}/green-onions"

echo "[2/5] Installing VST3 plugin -> ${VST3_DIR}/Green Onions.vst3"
rm -rf "${VST3_DIR}/Green Onions.vst3"
cp -r "${SCRIPT_DIR}/Green Onions.vst3" "${VST3_DIR}/"

echo "[3/5] Installing dedicated Uninstaller -> ${BIN_DIR}/green-onions-uninstall"
install -m 755 "${SCRIPT_DIR}/uninstall.sh" "${BIN_DIR}/green-onions-uninstall"

echo "[4/5] Installing application icons -> ${ICON_DIR}/"
if [ -f "${SCRIPT_DIR}/green_onions_512.png" ]; then
    install -m 644 "${SCRIPT_DIR}/green_onions_512.png" "${ICON_DIR}/512x512/apps/green_onions.png"
fi
if [ -f "${SCRIPT_DIR}/green_onions_128.png" ]; then
    install -m 644 "${SCRIPT_DIR}/green_onions_128.png" "${ICON_DIR}/128x128/apps/green_onions.png"
fi
if [ -f "${SCRIPT_DIR}/Green Onions.svg" ]; then
    install -m 644 "${SCRIPT_DIR}/Green Onions.svg" "${ICON_DIR}/scalable/apps/green_onions.svg"
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f -t "${ICON_DIR}" 2>/dev/null || true
fi

echo "[5/5] Creating desktop & menu launchers -> ${APP_DIR}/"
cat > "${APP_DIR}/green-onions.desktop" <<EOF
[Desktop Entry]
Version=1.0
Type=Application
Name=Green Onions
Comment=Tonewheel Organ Synthesizer
Exec=${BIN_DIR}/green-onions
Icon=green_onions
Terminal=false
StartupNotify=true
StartupWMClass=Green Onions
Categories=AudioVideo;Audio;Music;Synthesizer;
EOF

cat > "${APP_DIR}/green-onions-uninstall.desktop" <<EOF
[Desktop Entry]
Version=1.0
Type=Application
Name=Uninstall Green Onions
Comment=Remove Green Onions Standalone and VST3 Plugin
Exec=${BIN_DIR}/green-onions-uninstall
Icon=edit-delete
Terminal=true
Categories=AudioVideo;Audio;
EOF

chmod +x "${APP_DIR}/green-onions.desktop" "${APP_DIR}/green-onions-uninstall.desktop"

# Also place Desktop shortcuts for both Launcher and Uninstaller if ~/Desktop exists
if [ -d "${HOME}/Desktop" ]; then
    cp "${APP_DIR}/green-onions.desktop" "${HOME}/Desktop/Green Onions.desktop"
    cp "${APP_DIR}/green-onions-uninstall.desktop" "${HOME}/Desktop/Uninstall Green Onions.desktop"
    chmod +x "${HOME}/Desktop/Green Onions.desktop" "${HOME}/Desktop/Uninstall Green Onions.desktop"
    if command -v gio >/dev/null 2>&1; then
        gio set "${HOME}/Desktop/Green Onions.desktop" metadata::trusted true 2>/dev/null || true
        gio set "${HOME}/Desktop/Uninstall Green Onions.desktop" metadata::trusted true 2>/dev/null || true
    fi
fi

# Refresh desktop application menu database immediately
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "${APP_DIR}" 2>/dev/null || true
fi

echo ""
echo "Installation complete!"
echo "  Run Standalone : ${BIN_DIR}/green-onions"
echo "  App Menu       : Sound & Video -> Green Onions"
echo "  VST3 Location  : ${VST3_DIR}/Green Onions.vst3"
echo "  Uninstall      : ${BIN_DIR}/green-onions-uninstall"
