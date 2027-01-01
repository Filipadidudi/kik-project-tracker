# Roadmap

Une phase est terminée quand **toutes** ses cases sont cochées, y compris celles qui
demandent un essai dans Ableton Live. Les critères des phases 1 à 6 seront affinés au
début de chacune.

Légende : `[x]` vérifié, `[ ]` à faire ou à valider.

## Phase 0 — Fondations (en cours)

Automatique :
- [x] Le projet compile en VST3 (Linux) depuis un dossier vide.
- [x] Tests : calage à l'échantillon près, rendu identique de 16 à 4096 samples et de
      44,1 à 192 kHz, aucune allocation sur le thread audio, sauvegarde et restauration.
- [x] pluginval niveau 10 sur la version Linux.
- [x] Compilation Apple Silicon, pluginval niveau 10 et `auval` sur la version Mac (0.2.0).

Dans Ableton, par l'utilisateur :
- [ ] KIK SNARE apparaît dans les plug-ins VST3 et s'ouvre sans erreur.
- [ ] Un clip MIDI joue les 13 sons ; KIK frappe en rythme.
- [ ] Le tempo affiché dans les réglages suit celui de Live.
- [ ] Projet enregistré, fermé et rouvert : volume et taille de fenêtre conservés.

## Phase 1 — Moteur audio

- [ ] Glisser un WAV ou AIFF sur un pad le charge sans coupure du son en cours.
- [ ] Réglages par pad : volume, panoramique, pitch, mute, solo.
- [ ] Séquenceur 16 pas, 1 à 4 mesures, calé au sample près sur le transport de Live,
      boucle et changements de tempo compris.
- [ ] Sorties séparées par instrument (disposition des bus figée à cette étape).
- [ ] Projet rouvert à l'identique ; un sample manquant est signalé et relocalisable.
- [ ] Ableton : 30 minutes de travail réel sans craquement ni plantage.

## Phase 2 — Bibliothèque et génération

- [ ] Indexation récursive en arrière-plan, sans modifier un seul fichier (vérifié par
      empreinte avant et après) ; 10 000 fichiers sans gêner la lecture.
- [ ] Catégorie juste pour au moins 90 % d'un échantillon étiqueté à la main tiré de ta
      bibliothèque ; les cas douteux sont signalés et corrigeables.
- [ ] Recherche, favoris, « More like this », « Surprise me ».
- [ ] Générer un kit en moins d'une seconde ; les éléments verrouillés ne bougent jamais.
- [ ] Profils sonores lus dans des fichiers, donc extensibles.
- [ ] Ableton : sur 20 kits générés, tu en gardes au moins 5 sans retouche majeure.

## Phase 3 — Grooves et mixage

- [ ] Séquenceur complet : microtiming, swing, ghost notes, ratchets, probabilités.
- [ ] Génération de grooves et variations (couplet, refrain, fill…) ; ENERGY garde
      l'identité du groove ; comparaison A/B.
- [ ] Canaux : filtre, EQ, compression, saturation, transitoires, reverb, layering,
      phase. Macros et presets. Aucune saturation numérique avec les presets d'usine.
- [ ] Export MIDI par glisser-déposer, WAV stéréo et piste par piste.
- [ ] Ableton : une batterie utilisable en moins de 30 secondes, chronomètre en main.

## Phase 4 — Reference Mode

- [ ] Import d'un stem, forme d'onde, BPM détecté ou saisi.
- [ ] Précision et rappel mesurés par type de frappe sur des boucles annotées, puis
      publiés dans la documentation. Objectif : kick et snare au-dessus de 85 %.
- [ ] Frappes incertaines visibles, correction manuelle, conversion en pattern.
- [ ] Groove Fidelity, Sound Similarity, Creative Variation ; A/B avec le stem.

## Phase 5 — Interface pixel art

Commencée en avance, le 1er janvier 2027, parce que les images étaient prêtes : la
scène animée remplace l'interface de test. Elle ne touche pas au moteur audio.

- [x] Scène décrite par un fichier (`assets/studio/scene.json`), quatre décors.
- [x] Chaque note jouable anime le batteur ; un clic sur un instrument le joue.
- [ ] Ableton : animation fluide et synchronisée à l'oreille.
- [ ] Décor associé automatiquement au kit, avec verrouillage (après la phase 2).

- [x] Interface « pixel game » : accueil en une scène, fiche d'instrument, réglages.
- [x] Une pose par type de frappe (extension de poses V2).
- [ ] Boutons encore éteints, à brancher avec leur fonction : Play, volume, pitch, More
      (phase 1) ; New Kit, Swap, Similar, Lock, précédent/suivant (phase 2) ; Groove, Mix,
      MIDI, Tone, Room (phase 3) ; Match (phase 4).
- [ ] « Remplacer un son en deux gestes » : cliquer l'instrument, puis Swap (phase 2).
- [ ] Batteur animé par les vraies frappes et leur vélocité ; instruments cliquables.
- [ ] Studios interchangeables sans interrompre le son ; pixels nets à toute taille.
- [ ] Charge audio inchangée, interface ouverte ou fermée.

## Phase 6 — Stabilisation

- [ ] Matrice complète fréquences et buffers dans Ableton ; session de deux heures.
- [ ] Projets de toutes les versions depuis la phase 1 rouverts sans perte.
- [ ] Exports identiques à la lecture ; budget processeur tenu.
