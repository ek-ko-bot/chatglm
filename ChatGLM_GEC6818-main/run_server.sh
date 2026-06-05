#!/bin/bash
# ============================================================
# Voice Server — Desktop Launcher
# ============================================================
# Clears Snap-injected environment variables.

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SERVER_BIN="$SCRIPT_DIR/build/server/voice_server"

if [ ! -f "$SERVER_BIN" ]; then
    echo "Error: server binary not found at $SERVER_BIN"
    echo "Run 'cd build && cmake .. && make -j\$(nproc)' first."
    exit 1
fi

unset GTK_PATH GTK_EXE_PREFIX GTK_IM_MODULE_FILE GTK_MODULES
unset GIO_MODULE_DIR GDK_PIXBUF_MODULE_FILE GDK_PIXBUF_MODULEDIR
unset GSETTINGS_SCHEMA_DIR LOCPATH

echo "[launcher] Starting Voice Server..."
exec "$SERVER_BIN" "$@"
