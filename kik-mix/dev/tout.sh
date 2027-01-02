#!/bin/bash
# Lance tous les tests en parallèle. Usage : dev/tout.sh [dossier pour les .wav]
cd "$(dirname "$0")" && T=$(mktemp -d)
for s in base voix drumrack realiste serum; do node test.js ${1:--} $s > $T/$s 2>&1 & done
for s in cas basse; do node test_$s.js > $T/$s 2>&1 & done
wait
cat $T/{base,voix,drumrack,realiste,serum}; grep -hvE "^    at|^$" $T/cas $T/basse; rm -r $T
