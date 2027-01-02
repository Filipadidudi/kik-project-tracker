#!/bin/bash
# Lance tous les tests en parallèle. Usage : dev/tout.sh [dossier pour les .wav]
cd "$(dirname "$0")" && T=$(mktemp -d)
node test_cas.js > $T/cas 2>&1 &
for s in base voix drumrack realiste serum; do node test.js ${1:--} $s > $T/$s 2>&1 & done; wait
cat $T/base $T/voix $T/drumrack $T/realiste $T/serum; grep -vE "^    at|^$" $T/cas; rm -r $T
