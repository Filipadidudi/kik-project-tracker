# Historique des versions

## 0.3.0 — Phase 1, en attente de validation dans Ableton

- **Play** joue le groove : calé sur Live quand Live tourne, seul quand Live est arrêté.
- **Groove** : grille de 16 pas pour les 13 instruments, 1 à 4 mesures, cinq grooves de
  départ, trois forces de frappe (clic droit), Vider et Annuler.
- **Mix** : volume, mute et solo de chaque instrument.
- **MIDI** : glisser le bouton sur une piste MIDI pour y déposer le groove. Play se coupe
  alors, pour ne pas entendre le groove deux fois.
- **Tes sons** : glisser un fichier sur un instrument, sur sa fiche ou sur une ligne de
  la page Groove. Précédent, suivant et Swap parcourent le dossier du son choisi.
- Fiche : Volume et Pitch ; dans More, choix du fichier, son d'origine, panoramique,
  mute, solo et sortie séparée. Un bouton passe de snare à rim et de hat fermé à ouvert.
- Un son introuvable est signalé à l'ouverture du projet. En remettre un suffit à
  retrouver ceux du même dossier.
- Encore éteints : New Kit, Similar et Lock (phase 2), Tone et Room (phase 3), Match
  (phase 4).
- Les projets enregistrés avec la version 0.2.0 s'ouvrent toujours.
- L'installateur prend la version la plus récente des Téléchargements et l'affiche ; il
  réinstallait l'ancienne si son dossier y était resté.
- Nouveau script `ranger-sons.pl` : copie les téléchargements récents, triés par instrument.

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
