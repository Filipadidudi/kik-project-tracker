#!/bin/bash
# Compile, teste et installe KIK SNARE sur ce Mac, sans passer par GitHub.
# Usage : bash scripts/construire-mac.sh
# Il faut les outils Apple (xcode-select --install), cmake et ninja. Le premier
# lancement télécharge JUCE ; les suivants n'ont plus besoin d'Internet.
set -euo pipefail
cd "$(dirname "$0")/.."

[ "$(uname -s)" = "Darwin" ] || { echo "Ce script est prévu pour macOS." >&2; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Outils Apple manquants : lance « xcode-select --install »." >&2; exit 1; }
for tool in cmake ninja; do
    command -v "$tool" >/dev/null || { echo "Outil manquant : $tool" >&2; exit 1; }
done

cmake --preset release
cmake --build --preset release
build/release/KikSnareTests_artefacts/Release/KikSnareTests

products="build/release/KikSnare_artefacts/Release"
plugins="$HOME/Library/Audio/Plug-Ins"
install_bundle() {
    local source="$1" folder="$2" name
    name="$(basename "$source")"
    mkdir -p "$folder"
    # Remplace uniquement une version précédente de KIK SNARE.
    rm -rf "${folder:?}/${name:?}"
    ditto "$source" "$folder/$name"
    codesign --force --deep --sign - "$folder/$name"
    codesign --verify --deep --strict "$folder/$name"
    echo "Installé : version $(plutil -extract CFBundleShortVersionString raw -o - "$folder/$name/Contents/Info.plist") dans $folder/$name"
}
install_bundle "$products/VST3/KIK SNARE.vst3" "$plugins/VST3"
install_bundle "$products/AU/KIK SNARE.component" "$plugins/Components"
if pgrep -x Live >/dev/null 2>&1; then echo "Live est ouvert : quitte-le (Cmd+Q) puis rouvre-le."; fi
