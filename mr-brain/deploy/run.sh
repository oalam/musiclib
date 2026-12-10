#!/bin/sh
# Lance mr-brain play avec le commit courant (preuve de démarrage, boot.py).
cd "$(dirname "$0")/.." || exit 1
MRBRAIN_COMMIT=$(git rev-parse HEAD)
export MRBRAIN_COMMIT
exec .venv/bin/mr-brain play
