# KIK SNARE — règles permanentes

Instrument virtuel de batterie (VST3 et AU, macOS Apple Silicon, priorité Ableton
Live) pour l'usage personnel de KIK. But : une batterie originale et bien produite en
moins de 30 secondes. Le cahier des charges découpé est dans `docs/ROADMAP.md`,
l'architecture dans `docs/ARCHITECTURE.md`, les choix dans `docs/decisions/`.

L'utilisateur est producteur de musique, pas développeur : lui répondre en français,
sans jargon, avec des instructions de test pour Ableton Live sur Mac.

## Commandes

```
cmake --preset release && cmake --build --preset release
build/release/KikSnareTests_artefacts/Release/KikSnareTests      # Linux : préfixer par xvfb-run -a
build/release/KikSnareTests_artefacts/Release/KikSnareTests --screenshot=ui.png
build/release/KikSnareTests_artefacts/Release/KikSnareTests --screenshot=ui.png --notes="38,36;42" --room=garage   # aussi --card=38, --page=groove|mix|settings|more, --play, --size=1200x700
build/release/KikSnareTests_artefacts/Release/KikSnareTests --demo=dossier            # images + son
build/release/KikSnareTests_artefacts/Release/KikSnareTests --export-kit=dossier
```

Sur un Mac, `bash scripts/construire-mac.sh` compile, teste et installe le plugin sans
GitHub. Pour reprendre le travail : `docs/REPRISE.md`.

Préréglages : `release`, `debug`, `sanitize` (erreurs mémoire). Le plugin Mac est
aussi compilé, validé et livré par GitHub Actions (`.github/workflows/build.yml`) ; un Mac
n'est pas nécessaire pour développer, mais l'essai dans Live l'est pour valider.

## Règles non négociables

**Thread audio** (`processBlock` et tout ce qu'il appelle) : aucune allocation ni
libération mémoire, aucun verrou, aucun accès disque ou réseau, aucun log, aucune
analyse lourde. Échanges avec les autres threads par atomiques ou `SpscQueue`. Tout
nouveau chemin audio doit passer sous `AllocationGuard` dans les tests.

**Moteur et interface séparés** : `src/core` et `src/engine` n'incluent jamais `src/ui`.
L'interface lit des événements ; elle peut en perdre sans conséquence sonore.

**Contrats à ne jamais casser**, car ils sont enregistrés dans les projets Ableton :
identifiants du plugin (`Kike`, `Ksnr`, `com.kikesa.kiksnare`), identifiants de
paramètres, ordre de l'énumération `Instrument`, lecture des anciens états (augmenter
`stateSchemaVersion`). Voir `docs/decisions/0003`.

**Honnêteté** : une fonction est « faite » quand elle est implémentée et testée. Ce
qui n'a pas été essayé dans Ableton est noté « à valider ». Les résultats d'analyse
audio affichent leur incertitude.

**Données de l'utilisateur** : ne jamais déplacer, modifier ou supprimer ses fichiers
audio. Aucun sample dans ce dépôt, qui est public. Aucun entraînement de modèle sur
des samples Splice.

**Dépendances** : vérifier la licence, la noter dans `docs/DEPENDANCES.md` et figer
la version avant toute intégration. Rien de payant, aucun service en ligne requis.

**Visuels** : les images viennent de l'utilisateur (`assets/studio`). Ne pas en inventer ni
les retoucher ; lister les manques dans `docs/ROADMAP.md`. Après tout changement visuel,
regarder une capture : les tests ne voient pas une baguette cachée.

## Méthode

- Une phase à la fois ; ne pas commencer la suivante avant que l'utilisateur ait
  validé les critères « dans Ableton » de la phase en cours.
- La stabilité du moteur audio passe avant toute nouvelle fonction.
- Décision technique importante : une note dans `docs/decisions/`. Changement visible :
  une ligne dans `CHANGELOG.md`, et la version dans `CMakeLists.txt`.
- Code et commentaires en anglais ; documentation, interface et messages en français
  (les termes musicaux d'usage restent en anglais : kick, swing, groove).
- C++20, style JUCE, avertissements traités comme des erreurs dans nos sources.
- `KIK_Project_Tracker.csv` est un suivi personnel sans rapport avec le plugin : ne pas
  y toucher.
