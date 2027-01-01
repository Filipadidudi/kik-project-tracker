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
          Samples, Pattern (atomiques) ◄─┼── SampleSlots (lecture des fichiers), interface
```

## Modules existants

| Dossier | Rôle | Dépend de |
|---|---|---|
| `src/core` | Instruments, mapping MIDI, file d'attente sans verrou | C++ seul |
| `src/engine` | Samples en mémoire et leur échange, 64 voix, niveaux et pitch, choke du hi-hat, sons provisoires | core, `juce_audio_basics` |
| `src/sequencer` | Pattern (données et grooves de départ), calage des pas sur la position du DAW | core |
| `src/library` | Lecture d'un fichier audio (scan et recherche : phase 2) | engine, `juce_audio_formats` |
| `src/export` | Fichier MIDI du groove (WAV : phase 3) | sequencer |
| `src/plugin` | Lien avec le DAW : blocs audio, MIDI, paramètres, sorties, sauvegarde ; chargement des sons en arrière-plan | engine, sequencer, library, ui |
| `src/ui` | Écran de jeu, fiche d'instrument, pages Groove, Mix et Réglages | core, plugin |
| `src/ui/pixel` | Police et icônes bitmap, boutons et curseurs | `juce_gui_basics` |
| `src/ui/studio` | Scène pixel art : description, animation (logique pure), images, affichage | `juce_gui_basics` |
| `assets/studio` | Images fournies et `scene.json` | |
| `tests` | Tests, capture d'écran, export des sons | tout |

Les dépendances vont toujours vers `core`. Le moteur ignore qu'une interface existe.

## Modules prévus

| Dossier | Phase | Rôle | Threads |
|---|---|---|---|
| `src/library` | 2 | Scan, descripteurs sonores, catégories, base locale, recherche | arrière-plan |
| `src/generation` | 2, 3 | Choix de kits et de grooves selon un profil et des verrous | arrière-plan |
| `src/mix` | 3 | Traitements par canal, envois, macros | audio |
| `src/extract` | 4 | Transitoires, classification, transcription avec confiance | arrière-plan |

Chaque écran (PLAY, GROOVE, EXTRACT, MIX, LIBRARY) sera un composant d'interface
au-dessus de ces modules, sans logique musicale propre.

## Principes

**Données immuables.** Le thread audio ne lit que des objets terminés. Un sample est
préparé en arrière-plan puis échangé par pointeur atomique ; l'ancien est libéré hors du
thread audio une fois ses voix terminées. Voir `docs/decisions/0006`.

**Son et rythme indépendants.** Kit et pattern sont deux objets distincts, chacun avec
ses verrous. Garder l'un en changeant l'autre est vrai par construction.

**Calage.** Le bloc audio est découpé à chaque événement MIDI. Le séquenceur calcule
ses frappes à partir de la position du DAW, sans horloge propre, pour ne jamais dériver.

**Graphisme facultatif.** Une frappe est envoyée à l'interface dans une file de 256
places. Si elle est pleine ou si la fenêtre est fermée, l'événement est perdu et le son
n'est pas affecté.

**Sauvegarde versionnée.** XML avec `schemaVersion`. Des données illisibles sont
ignorées sans toucher aux réglages en cours. Les samples sont référencés par chemin.
La phase 2 ajoutera une empreinte, pour les retrouver si la bibliothèque est déplacée.
