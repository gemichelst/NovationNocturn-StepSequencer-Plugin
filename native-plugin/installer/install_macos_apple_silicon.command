#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
echo "Launching NOCTURN.sequencer v1.9.0.0 installer for Apple Silicon (arm64)..."
exec "$SCRIPT_DIR/scripts/install_core.sh" "arm64"
