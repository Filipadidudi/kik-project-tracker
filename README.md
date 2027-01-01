# KIK SNARE

Instrument de batterie pour Ableton Live (VST3 et Audio Unit, Mac Apple Silicon).
Projet personnel en développement : version 0.3.0, phase 1 sur 6.

## Installer sur Mac

1. Ouvrir la dernière compilation réussie dans l'onglet
   [Actions](https://github.com/Filipadidudi/kik-project-tracker/actions/workflows/build.yml),
   connecté à GitHub, et télécharger **KIK-SNARE-macOS** en bas de la page.
2. Double-cliquer sur le fichier téléchargé s'il n'est pas déjà décompressé.
3. Ouvrir l'application Terminal et coller :
   ```
   bash ~/Downloads/KIK-SNARE-macOS/installer.sh
   ```
4. Dans Live : Réglages > Plug-Ins, activer les VST3, puis « Rescanner ».

## Ranger ses téléchargements

`scripts/ranger-sons.pl` retrouve les sons récents (Splice, Téléchargements) et en range
une copie par instrument dans `Musique/KIK SNARE/Sons`. Les originaux ne bougent pas.

## Documentation

- [Reprendre le projet](docs/REPRISE.md)
- [Roadmap et critères de validation](docs/ROADMAP.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Dépendances et licences](docs/DEPENDANCES.md)
- [Décisions techniques](docs/decisions)
- [Historique des versions](CHANGELOG.md)
