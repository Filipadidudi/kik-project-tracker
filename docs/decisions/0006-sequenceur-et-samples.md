# 0006 — Séquenceur et samples de l'utilisateur

**Calage.** Le séquenceur n'a pas d'horloge : à chaque bloc audio, il déduit les pas de
la position donnée par Live. Il ne peut donc pas dériver. Une petite tolérance absorbe les
arrondis de position, sans doubler ni perdre une frappe. Live arrêté, il avance seul, au
tempo de Live.

**Play.** Un seul bouton pour deux usages : écouter tout de suite, ou jouer avec Live.
Arrêter Live arrête le groove ; relancer Live le relance. Éteint par défaut, pour ne pas
doubler un clip MIDI. À l'ouverture d'un projet, rien ne joue avant Live.

**Échange d'un son.** Le fichier est lu en arrière-plan, puis le moteur reçoit un pointeur
atomique. Les frappes en cours finissent sur l'ancien son. Celui-ci est libéré hors du
thread audio, quand plus aucune voix ne l'utilise et qu'un bloc entier est passé.

**Fichiers.** Ils sont lus là où ils sont, jamais copiés ni modifiés ; le projet garde
leur chemin. Conséquence : un fichier déplacé devient introuvable. L'instrument est alors
muet et signalé, et recharger un son répare les autres du même dossier. Durée maximale :
30 secondes, car tout est gardé en mémoire.

**Sorties séparées.** Un instrument ne quitte la sortie principale que si son bouton
« Séparée » est allumé *et* que le DAW a activé sa sortie : il ne disparaît jamais sans
explication. Le volume général n'agit que sur la sortie principale.

**MIDI.** Le groove part dans un fichier temporaire au moment du glisser, seule méthode
acceptée par les DAW.
