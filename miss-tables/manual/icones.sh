#!/bin/sh
# Refait les images du manuel tirees des vignettes (img/icones.txt) avec
# l'outil miss-tables-icons du build. Rejouable : memes fichiers a l'octet pres
# tant que le code de dessin et les patchs cites n'ont pas bouge.
# Usage : icones.sh [chemin de miss-tables-icons]
set -eu
dir=$(cd "$(dirname "$0")" && pwd)
tool=${1:-"$HOME/.cache/miss-tables/build/miss-tables-icons"}
if [ ! -x "$tool" ]; then
    echo "outil absent : $tool (cmake --build --preset default --target miss-tables-icons)" >&2
    exit 1
fi
"$tool" "$dir/img/icones.txt"
