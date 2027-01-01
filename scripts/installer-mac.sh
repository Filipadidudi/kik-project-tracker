#!/bin/bash
# Installe KIK SNARE pour l'utilisateur courant (aucun mot de passe demandé).
# Usage : bash installer.sh
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
archive="$here/KIK-SNARE.zip"
plugins="$HOME/Library/Audio/Plug-Ins"

[ "$(uname -s)" = "Darwin" ] || { echo "Ce script est prévu pour macOS." >&2; exit 1; }
[ "$(uname -m)" = "arm64" ]  || { echo "KIK SNARE demande un Mac Apple Silicon (M1 ou plus récent)." >&2; exit 1; }
[ -f "$archive" ] || { echo "Fichier introuvable : $archive" >&2; exit 1; }

temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT
ditto -x -k "$archive" "$temp"

install_bundle() {
    local name="$1" folder="$2"
    mkdir -p "$folder"
    # Remplace uniquement une version précédente de KIK SNARE.
    rm -rf "${folder:?}/$name"
    ditto "$temp/$name" "$folder/$name"
    # Le plugin n'est pas signé par un compte Apple payant : on lève la mise en
    # quarantaine de ce seul fichier, sans toucher aux réglages de sécurité.
    xattr -dr com.apple.quarantine "$folder/$name" 2>/dev/null || true
    codesign --verify --deep "$folder/$name"
    echo "Installé : $folder/$name"
}

install_bundle "KIK SNARE.vst3" "$plugins/VST3"
install_bundle "KIK SNARE.component" "$plugins/Components"

echo
echo "Terminé. Dans Ableton Live : Réglages > Plug-Ins > active « VST3 (système) », puis « Rescanner »."
