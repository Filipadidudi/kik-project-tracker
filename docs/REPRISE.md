# Reprendre le projet

État au 1er janvier 2027, version 0.3.0. À lire après `CLAUDE.md` et `docs/ROADMAP.md`.

## Où on en est

- Phase 1 terminée côté code : Play, Groove, Mix, MIDI, chargement des sons, réglages par
  instrument, sorties séparées. L'utilisateur a confirmé que la version 0.3.0 s'ouvre
  dans Live. Les critères « dans Ableton » de la phase 1 ne sont pas encore confirmés un
  par un : les lui faire vérifier avant la phase 2.
- L'utilisateur a changé de Mac et veut travailler **en local, sans passer par GitHub**.
  Construire et installer avec `bash scripts/construire-mac.sh`. Git sert d'historique
  local ; n'envoyer sur GitHub que s'il le demande.

## Ce qu'il a demandé

- Utiliser ses **téléchargements récents** (packs et one-shots Splice), pas ses anciens
  packs. `scripts/ranger-sons.pl` en range une copie par instrument dans
  `Musique/KIK SNARE/Sons`, avec les loops à part. Lui montrer la liste par jour et
  demander jusqu'où remonter avant de copier : ses anciens packs ont pu être transférés
  depuis l'autre Mac et paraître récents.
- **Phase 2** : la bibliothèque lit ce dossier ; brancher New Kit, Similar et Lock.
- **Match** (phase 4) : il dépose une loop, le plugin retrouve le jeu et en fait un groove
  modifiable, joué avec ses sons. Il y tient : le lui rappeler au moment de choisir
  l'ordre des phases.
- Boutons encore éteints : New Kit, Similar, Lock, Tone, Room, Match.

## Pièges connus

- Quitter Live (Cmd+Q) avant d'essayer une nouvelle version, sinon il garde l'ancienne.
- Regarder une capture après chaque changement visuel.
- Un clic simulé dans les tests ne suffit pas pour les boutons JUCE : essayer aussi
  l'application autonome avec une vraie souris.
