# 0003 — Ce qui ne doit plus jamais changer

**Décision.** Sont figés dès la version 0.1.0 :

- fabricant `Kike`, plugin `Ksnr`, identifiant `com.kikesa.kiksnare`, nom `KIK SNARE` ;
- identifiants de paramètres (`master_gain`) ;
- ordre et identifiants textuels des 13 instruments (ajouts à la fin seulement).

**Pourquoi.** Live retrouve le plugin et ses automations grâce à eux. Les changer
rendrait muets les projets existants.

**Ajoutés en 0.3.0, figés eux aussi.**

- Six paramètres par instrument : `<instrument>_volume`, `_pan`, `_pitch`, `_mute`,
  `_solo`, `_direct`. Changer leurs bornes déplacerait les automations existantes.
- Les sorties : Main, puis une sortie stéréo par instrument, dans l'ordre des
  instruments. Un nouvel instrument aura la sienne à la fin.
- Le schéma 2 de l'état (`KIT`, `SEQUENCER`). Le schéma 1 reste lisible : un paramètre
  absent du fichier prend sa valeur par défaut.
