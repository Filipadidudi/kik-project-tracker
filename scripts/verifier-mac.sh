#!/bin/bash
# Décrit l'environnement de développement du Mac. Lecture seule : ne modifie et
# n'installe rien. Usage : bash scripts/verifier-mac.sh
version_of() { command -v "$1" >/dev/null 2>&1 && "$@" 2>/dev/null | head -1 || echo "absent"; }

echo "macOS        : $(sw_vers -productVersion 2>/dev/null)"
echo "Processeur   : $(sysctl -n machdep.cpu.brand_string 2>/dev/null) ($(uname -m))"
echo "Espace libre : $(df -h "$HOME" | awk 'NR==2 {print $4}')"
# xcode-select est interrogé d'abord : lancer clang sans outils ouvrirait une fenêtre d'installation.
if xcode-select -p >/dev/null 2>&1; then
    echo "Outils Apple : $(xcode-select -p)"
    echo "Clang        : $(version_of clang --version)"
    echo "Git          : $(version_of git --version)"
else
    echo "Outils Apple : absents"
fi
echo "CMake        : $(version_of cmake --version)"
echo "Ninja        : $(version_of ninja --version)"
echo "Homebrew     : $(version_of brew --version)"
echo "Ableton Live :"
for app in /Applications/Ableton*.app; do
    [ -d "$app" ] && echo "  - $(basename "$app" .app) $(defaults read "$app/Contents/Info" CFBundleShortVersionString 2>/dev/null)"
done
echo "KIK SNARE    :"
for path in "$HOME/Library/Audio/Plug-Ins/VST3/KIK SNARE.vst3" "$HOME/Library/Audio/Plug-Ins/Components/KIK SNARE.component"; do
    [ -d "$path" ] && echo "  - $path ($(defaults read "$path/Contents/Info" CFBundleShortVersionString 2>/dev/null))"
done
exit 0
