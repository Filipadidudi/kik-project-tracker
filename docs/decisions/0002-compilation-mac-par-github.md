# 0002 — Compilation Mac par GitHub Actions

**Décision.** Le plugin Mac est compilé, testé (pluginval, auval) et livré par une
machine Apple Silicon de GitHub à chaque modification.

**Pourquoi.** Le développement se fait dans un environnement Linux distant, sans accès
au Mac de l'utilisateur. Cela évite aussi d'installer Xcode. Gratuit pour un dépôt public.

**Limites.** Les machines de GitHub n'ont pas Ableton : l'essai dans Live reste manuel.
Le plugin a une signature locale, sans compte développeur Apple payant ; l'installateur
lève donc la quarantaine sur les fichiers de KIK SNARE. Si le dépôt devient privé, les
minutes de compilation Mac seront décomptées d'un quota gratuit limité.
