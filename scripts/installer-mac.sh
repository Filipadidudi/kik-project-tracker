#!/bin/bash
# Installe KIK SNARE pour l'utilisateur courant (aucun mot de passe demandé).
# Prend la version la plus récente entre le dossier de ce script et les
# Téléchargements : macOS y renomme les copies (« KIK-SNARE-macOS 2 »).
# Usage : bash installer.sh
set -euo pipefail

[ "$(uname -s)" = "Darwin" ] || { echo "Ce script est prévu pour macOS." >&2; exit 1; }
[ "$(uname -m)" = "arm64" ]  || { echo "KIK SNARE demande un Mac Apple Silicon (M1 ou plus récent)." >&2; exit 1; }

plugins="$HOME/Library/Audio/Plug-Ins"
temp="$(mktemp -d)"
trap 'rm -rf "${temp:?}"' EXIT

bundle_version() { plutil -extract CFBundleShortVersionString raw -o - "$1/Contents/Info.plist" 2>/dev/null || echo "?"; }

best="" best_version="" count=0

consider() { # archive, nom à afficher
    local plist="$temp/Info.plist" version
    unzip -p "$1" "KIK SNARE.vst3/Contents/Info.plist" > "$plist" 2>/dev/null || return 0
    version="$(plutil -extract CFBundleShortVersionString raw -o - "$plist" 2>/dev/null)" || return 0
    echo "Trouvé : version $version dans $2"
    if [ -z "$best" ] || { [ "$version" != "$best_version" ] && [ "$(printf '%s\n%s\n' "$version" "$best_version" | sort -V | tail -1)" = "$version" ]; }; then
        best="$1" best_version="$version"
    fi
}

if [ -f "$0" ]; then
    here="$(cd "$(dirname "$0")" && pwd)"
    if [ -f "$here/KIK-SNARE.zip" ]; then consider "$here/KIK-SNARE.zip" "$here"; fi
fi

for item in "$HOME/Downloads/KIK-SNARE-macOS"*; do
    if [ -f "$item/KIK-SNARE.zip" ]; then
        consider "$item/KIK-SNARE.zip" "$item"
    elif [ -f "$item" ]; then # Téléchargement pas encore décompressé.
        count=$((count + 1))
        if unzip -p "$item" KIK-SNARE.zip > "$temp/$count.zip" 2>/dev/null; then consider "$temp/$count.zip" "$item"; fi
    fi
done

[ -n "$best" ] || { echo "Aucun téléchargement de KIK SNARE trouvé dans les Téléchargements." >&2; exit 1; }

mkdir "$temp/bundles"
ditto -x -k "$best" "$temp/bundles"

install_bundle() {
    local name="$1" folder="$2"
    mkdir -p "$folder"
    # Remplace uniquement une version précédente de KIK SNARE.
    rm -rf "${folder:?}/${name:?}"
    ditto "$temp/bundles/$name" "$folder/$name"
    # Le plugin n'est pas signé par un compte Apple payant : on lève la mise en
    # quarantaine de ce seul fichier, sans toucher aux réglages de sécurité.
    xattr -dr com.apple.quarantine "$folder/$name" 2>/dev/null || true
    codesign --verify --deep "$folder/$name"
    echo "Installé : version $(bundle_version "$folder/$name") dans $folder/$name"
}

echo
install_bundle "KIK SNARE.vst3" "$plugins/VST3"
install_bundle "KIK SNARE.component" "$plugins/Components"

# Une autre copie pourrait être ouverte par Live à la place. On la signale sans y toucher.
{ find /Library/Audio/Plug-Ins "$plugins" -maxdepth 4 \( -name "KIK SNARE.vst3" -o -name "KIK SNARE.component" \) 2>/dev/null || true
  mdfind 'kMDItemFSName == "KIK SNARE.vst3" || kMDItemFSName == "KIK SNARE.component"' 2>/dev/null || true; } | sort -u |
while IFS= read -r copy; do
    case "$copy" in
        "$plugins/VST3/KIK SNARE.vst3" | "$plugins/Components/KIK SNARE.component") ;;
        *) echo "ATTENTION, autre copie : version $(bundle_version "$copy") dans $copy" ;;
    esac
done

echo
echo "Terminé : KIK SNARE $best_version est installé."
if pgrep -x Live >/dev/null 2>&1; then
    echo "ATTENTION : Live est ouvert et garde l'ancienne version. Quitte-le (Cmd+Q), puis rouvre-le."
else
    echo "Ouvre Live. Si KIK SNARE manque : Réglages > Plug-Ins > active « VST3 (système) », puis « Rescanner »."
fi
