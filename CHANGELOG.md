# Historique des versions

## 0.2.0 — Direction pixel game

- Nouvelle interface d'après les maquettes de KIK : une scène, une barre du haut et six
  gros boutons, en police et icônes bitmap dessinées pour le plugin.
- Cliquer sur un instrument le joue et ouvre sa fiche (image, nom du son, forme d'onde
  réelle). Cliquer sur KIK joue le clap.
- Huit nouvelles poses : ride, tom basse, tom aigu, tambourin, woodblock, clap, shaker,
  FX. Un objet pris en main quitte le tapis le temps de la frappe.
- Page Réglages : les 13 sons avec leur note MIDI, le tempo du DAW, la version. Elle
  remplace la grille de pads et la ligne technique.
- Éteints, car leur fonction n'existe pas encore : Play, New Kit, Groove, Match, Mix,
  MIDI, et dans la fiche Swap, Similar, Lock, More et les quatre réglages du son. Un
  clic dessus indique la phase prévue.
- Les flèches du haut changent le décor seulement : il n'y a pas encore de kits.

## 0.1.1 — Studio pixel art

- Le « Visual pack 01 » remplace l'interface de test : batteur animé par chaque note
  jouée, selon la vélocité, instruments cliquables et éclats d'impact.
- Quatre décors au choix (Bedroom Indie, Vintage 70s, Electronic, Garage Alternative),
  indépendants des sons et enregistrés dans le projet.
- La caisse claire alterne les deux mains ; le charley s'ouvre et se ferme.
- Limites connues : voir « Sprites à fournir » dans `docs/ROADMAP.md`.

## 0.1.0 — Phase 0, en attente de validation dans Ableton

- Plugin VST3 et Audio Unit pour Mac Apple Silicon, plus une application autonome.
- 13 pads (kick, snare, clap, hats, rim, tom, crash, ride, shaker, tambourine,
  percussion, FX) jouables en MIDI ou à la souris, sensibles à la vélocité.
- 13 sons provisoires synthétisés, à remplacer par la bibliothèque en phase 2.
- Le closed hat coupe l'open hat ; les six toms General MIDI sont accordés.
- Interface de test redimensionnable : pads animés, tempo et transport du DAW, volume.
- Réglages et taille de fenêtre enregistrés dans le projet.
