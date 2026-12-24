#!/bin/sh
# Fabrique le manuel en un seul fichier a partir des notes de ce dossier.
# Usage : assemble.sh [fichier de sortie]
set -eu
dir=$(cd "$(dirname "$0")" && pwd)
out=${1:-"$HOME/.cache/miss-tables/MANUEL.md"}
mkdir -p "$(dirname "$out")"
# Les schemas suivent le manuel assemble.
if [ -d "$dir/img" ]; then cp -R "$dir/img" "$(dirname "$out")/"; fi
{
    # Titre et introduction : debut de _index.md, jusqu'au premier titre de niveau 2.
    awk '/^## /{exit} {print}' "$dir/_index.md"
    for note in "$dir"/[0-9]*.md; do
        # Titres descendus d'un niveau, hors blocs de code.
        awk '/^```/{fence=!fence} !fence && /^#/{print "#" $0; next} {print}' "$note"
        echo
    done
    # Annexe : les fiches « Réglages » de toutes les notes, reunies.
    echo "## Table des paramètres"
    echo
    echo "| Nom | Rôle | Plage | Défaut |"
    echo "|---|---|---|---|"
    for note in "$dir"/[0-9]*.md; do
        awk '/^## /{in_sheet = ($0 == "## Réglages")} in_sheet && /^\| `/{print}' "$note"
    done
} > "$out"
echo "$out"
