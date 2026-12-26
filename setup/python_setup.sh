#!/usr/bin/env bash
set -e

# Resolve the directory where this script lives (setup/) and the project root (.)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
REQ_FILE="$SCRIPT_DIR/requirements.txt"

if [ ! -f "$REQ_FILE" ]; then
    echo "Error: requirements.txt not found at $REQ_FILE"
    exit 1
fi

echo "Creating virtual environment in project root ($PROJECT_ROOT/.venv)..."
uv venv "$PROJECT_ROOT/.venv"

echo "Installing dependencies from $REQ_FILE..."
uv pip install --python "$PROJECT_ROOT/.venv" -r "$REQ_FILE"

echo "Setup complete! Activate your environment from the project root with:"
echo "source .venv/bin/activate"
