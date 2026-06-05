#!/bin/bash
# ============================================================
# Voice Assistant — Desktop Launcher
# ============================================================
# Clears Snap-injected environment variables that cause:
#   1. libpthread ABI mismatch (Snap core20 glibc 2.31 vs system 2.39)
#   2. QSocketNotifier thread warnings (GTK module pollution)
#
# Usage:
#   ./run_client.sh                  # auto-connect to 127.0.0.1:1234
#   ./run_client.sh 192.168.1.5 1234 # connect to specific server
# ============================================================

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
CLIENT_BIN="$SCRIPT_DIR/build/client/voice_client"

if [ ! -f "$CLIENT_BIN" ]; then
    echo "Error: client binary not found at $CLIENT_BIN"
    echo "Run 'cd build && cmake .. && make -j\$(nproc)' first."
    exit 1
fi

# --- Clear Snap environment pollution ---
# VSCode (Snap) injects these; they cause GTK modules from /snap/core20
# to load, whose RPATH pulls in an incompatible libpthread.so.0
unset GTK_PATH
unset GTK_EXE_PREFIX
unset GTK_IM_MODULE_FILE
unset GTK_MODULES
unset GIO_MODULE_DIR
unset GDK_PIXBUF_MODULE_FILE
unset GDK_PIXBUF_MODULEDIR
unset GSETTINGS_SCHEMA_DIR
unset LOCPATH

# --- Prefer qt5ct over gtk3 platform theme (avoids GTK entirely) ---
if [ -z "$QT_QPA_PLATFORMTHEME" ]; then
    if [ -f /usr/lib/x86_64-linux-gnu/qt5/plugins/platformthemes/libqt5ct.so ] ||
       [ -f /usr/lib/x86_64-linux-gnu/qt5/plugins/platformthemes/libqt5ct.so ]; then
        export QT_QPA_PLATFORMTHEME=qt5ct
        echo "[launcher] Using qt5ct platform theme"
    fi
fi

# Force Fusion style on desktop (more consistent than native GTK style)
if [ -z "$QT_STYLE_OVERRIDE" ]; then
    export QT_STYLE_OVERRIDE=Fusion
fi

echo "[launcher] Starting Voice Client..."
exec "$CLIENT_BIN" "$@"
