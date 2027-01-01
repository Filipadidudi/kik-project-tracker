# Architecture

## Vue d'ensemble

```
            thread audio                 │        threads non temps réel
                                         │
 MIDI, transport ─► PluginProcessor      │      PluginEditor (interface)
                        │                │         ▲            │
                        ▼                │         │ HitEvent   │ clic (instrument)
                    DrumEngine ──────────┼──► SpscQueue     SpscQueue ──► (audio)
                        │                │      LiveStatus (atomiques)
                        ▼                │
                 Kit (lecture seule) ◄───┼── créé hors du thread audio
```

## Modules existants (phase 0)

| Dossier | Rôle | Dépend de |
|---|---|---|
| `src/core` | Instruments, mapping MIDI, file d'attente sans verrou | C++ seul |
| `src/engine` | Kit en mémoire, 64 voix, lecture, choke du hi-hat, sons provisoires | core, `juce_audio_basics` |
| `src/plugin` | Lien avec le DAW : blocs audio, MIDI, paramètres, sauvegarde | engine, ui |
| `src/ui` | Écran de jeu, fiche d'instrument, réglages | core, plugin |
| `src/ui/pixel` | Police et icônes bitmap, boutons et curseurs | `juce_gui_basics` |
| `src/ui/studio` | Scène pixel art : description, animation (logique pure), images, affichage | `juce_gui_basics` |
| `assets/studio` | Images fournies et `scene.json` | |
| `tests` | Tests, capture d'écran, export des sons | tout |

Les dépendances vont toujours vers `core`. Le moteur ignore qu'une interface existe.

## Modules prévus

| Dossier | Phase | Rôle | Threads |
|---|---|---|---|
| `src/sequencer` | 1, 3 | Pattern (données), lecture calée sur la position du DAW | audio, en lecture seule |
| `src/library` | 2 | Scan, descripteurs sonores, catégories, base locale, recherche | arrière-plan |
| `src/generation` | 2, 3 | Choix de kits et de grooves selon un profil et des verrous | arrière-plan |
| `src/mix` | 3 | Traitements par canal, envois, macros | audio |
| `src/extract` | 4 | Transitoires, classification, transcription avec confiance | arrière-plan |
| `src/export` | 3 | MIDI et WAV | arrière-plan |

Chaque écran (PLAY, GROOVE, EXTRACT, MIX, LIBRARY) sera un composant d'interface
au-dessus de ces modules, sans logique musicale propre.

## Principes

**Données immuables.** Le thread audio ne lit que des objets terminés. En phase 1, un
nouveau kit ou pattern sera préparé en arrière-plan puis échangé par pointeur
atomique ; l'ancien sera libéré hors du thread audio une fois ses voix terminées. En
phase 0 le kit ne change jamais, donc cet échange n'existe pas encore.

**Son et rythme indépendants.** Kit et pattern sont deux objets distincts, chacun avec
ses verrous. Garder l'un en changeant l'autre est vrai par construction.

**Calage.** Le bloc audio est découpé à chaque événement MIDI. Le séquenceur calculera
ses frappes à partir de la position du DAW, sans horloge propre, pour ne jamais dériver.

**Graphisme facultatif.** Une frappe est envoyée à l'interface dans une file de 256
places. Si elle est pleine ou si la fenêtre est fermée, l'événement est perdu et le son
n'est pas affecté.

**Sauvegarde versionnée.** XML avec `schemaVersion`. Des données illisibles sont
ignorées sans toucher aux réglages en cours. Les samples seront référencés par chemin,
taille et empreinte afin d'être retrouvés si la bibliothèque est déplacée.
