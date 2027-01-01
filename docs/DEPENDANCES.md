# Dépendances et licences

| Élément | Version | Licence | Usage |
|---|---|---|---|
| JUCE | 9.0.7, commit `ae9ad0d7` | AGPLv3 ou licence commerciale JUCE | Plugin, audio, interface |
| SDK VST3 (Steinberg) | fourni avec JUCE | MIT | Format VST3 |
| SDK Audio Unit (Apple) | fourni avec JUCE | Apache 2.0 | Format AU |
| pluginval | 1.0.4 | GPLv3 | Outil de test, non distribué avec le plugin |

Téléchargé automatiquement par CMake : JUCE uniquement. L'inventaire complet des
composants embarqués par JUCE est dans son fichier `JUCE.spdx.json`.

## Ce que cela implique

JUCE est utilisé ici sous AGPLv3 : c'est gratuit, et sans obligation particulière tant
que le plugin reste à usage personnel. En revanche, donner le plugin à quelqu'un
d'autre obligerait à lui fournir aussi le code source sous une licence compatible. Pour
une diffusion fermée, il faudrait passer par la licence JUCE. À revoir avant tout
partage, même gratuit.

## Outils nécessaires pour compiler

CMake 3.24 ou plus, Ninja, et un compilateur C++20 (sur Mac : outils en ligne de
commande Xcode, gratuits). Inutile sur ton Mac tant que GitHub compile à ta place.
