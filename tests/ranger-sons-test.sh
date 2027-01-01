#!/bin/bash
# Checks scripts/ranger-sons.pl on a made-up home folder. Files are fakes, not samples.
set -euo pipefail
script="$(cd "$(dirname "$0")/.." && pwd)/scripts/ranger-sons.pl"
work="$(mktemp -d)"
trap 'rm -rf "${work:?}"' EXIT
export HOME="$work/home"
pack="$HOME/Splice/sounds/packs/Ride The Wave"
fake() { mkdir -p "$(dirname "$1")"; echo "fake ${2:-$1}" > "$1"; }

fake "$pack/drums/one_shots/kicks/RTW_dusty_01.wav"
fake "$pack/drums/one_shots/RTW_OpenHat_02.wav"
fake "$pack/drums/one_shots/RTW_hihat_closed_02.wav"
fake "$pack/drums/one_shots/RTW_Snare_Rimshot.wav"
fake "$pack/drums/one_shots/RTW_SnareFat01.aif"
fake "$pack/drums/one_shots/bass_drum_soft.wav"
fake "$pack/drums/loops/RTW_92_beat.wav"
fake "$pack/drums/loops/RTW_92_snare_loop.wav"
fake "$pack/music/loops/RTW_92_guitar_loop_Am.wav"
fake "$pack/music/one_shots/RTW_bass_C.wav"
fake "$pack/music/one_shots/mystery.wav"
fake "$HOME/Downloads/Single Crash.WAV"
fake "$HOME/Downloads/RTW_OpenHat_02.wav" other
fake "$HOME/Downloads/Song Project/Samples/Kick take.wav"
fake "$HOME/Downloads/pack.zip"
before="$(cd "$HOME" && find . -type f -exec cksum {} + | sort)"

out="$(perl "$script" --jours=1)"; echo "$out"
sounds="$HOME/Music/KIK SNARE/Sons"
expected="Closed Hat/RTW_hihat_closed_02.wav
Crash/Single Crash.WAV
Kick/RTW_dusty_01.wav
Kick/bass_drum_soft.wav
Loops/RTW_92_beat.wav
Loops/RTW_92_snare_loop.wav
Open Hat/RTW_OpenHat_02 2.wav
Open Hat/RTW_OpenHat_02.wav
Rim/RTW_Snare_Rimshot.wav
Snare/RTW_SnareFat01.aif"
listing() { (cd "$sounds" && find . -type f | sed 's|^\./||' | LC_ALL=C sort); }
diff <(echo "$expected") <(listing)
grep -q "pack.zip" <<< "$out"

# Again: nothing twice, originals intact.
again="$(perl "$script" --jours=1)"
grep -q "déjà là" <<< "$again"
diff <(echo "$expected") <(listing)
diff <(echo "$before") <(cd "$HOME" && find . -path ./Music -prune -o -type f -exec cksum {} + | sort)

# Older days stay out unless asked for (stand-in for the macOS "added" date).
if [ "$(uname -s)" = Linux ]; then
    mkdir "$work/bin"
    cat > "$work/bin/mdls" <<'M'
#!/bin/bash
shift 3
for f in "$@"; do case "$f" in */Downloads/*) printf '2027-01-02 12:00:00 +0000\0';; *) printf '2025-03-04 12:00:00 +0000\0';; esac; done
M
    chmod +x "$work/bin/mdls"
    cp -r "$HOME" "$work/home2"
    mv "$work/home2/Music" "$work/unused"
    HOME="$work/home2" PATH="$work/bin:$PATH" KIK_TEST_MDLS=1 perl "$script" --jours=1
    [ "$(find "$work/home2/Music" -type f | wc -l)" -eq 2 ]
fi
if [ "$(uname -s)" = Darwin ]; then
    echo "Date d'ajout vue par macOS : $(mdls -raw -name kMDItemDateAdded "$pack/drums/one_shots/bass_drum_soft.wav")"
fi
echo "ranger-sons : tout est bon"
