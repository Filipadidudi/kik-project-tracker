# 0004 — Moteur de lecture

**Décision.** 64 voix préallouées, samples entiers en mémoire, interpolation cubique,
découpage du bloc à chaque événement MIDI.

**Pourquoi.** Des one-shots de batterie tiennent en mémoire : pas de lecture disque, donc
pas de risque de coupure. 64 voix avec fondu de 5 ms au-delà de 56 évitent les clics.
Le découpage garde le groove exact quelle que soit la taille de buffer.

**Limites connues.** L'interpolation cubique peut produire un léger repliement dans
l'aigu quand un son est fortement monté en pitch. À mesurer en phase 1 avec de vrais
samples, et à remplacer par une interpolation de meilleure qualité si c'est audible.
Aucun limiteur : beaucoup de frappes fortes simultanées peuvent dépasser 0 dBFS, sans
dégât tant que le canal est baissé dans Live.
