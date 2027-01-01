# 0005 — Interface « pixel game »

**Décision.** Tout est dessiné sur un canevas logique d'au moins 640 × 418 pixels, agrandi
d'un facteur qui donne un nombre entier de pixels d'écran. L'espace restant agrandit le
canevas au lieu de déformer l'image.

**Pourquoi.** Un facteur quelconque rend les lettres et les bords flous ou inégaux. Sur
un écran Retina, la fenêtre de départ (960 × 627) donne trois pixels d'écran par pixel
logique, comme les maquettes de KIK. Sur un écran classique, le facteur suivant arrive
à 1280 × 836.

**Exception.** La scène (812 × 408) est réduite au plus proche voisin pour tenir dans
625 × 314 : ses pixels ne sont donc pas tous de la même taille. C'est aussi le cas dans
les maquettes.

**Fonctions absentes.** Leurs boutons sont à leur place, mais éteints. Aucun nom de son,
aucune forme d'onde ni aucun réglage n'est simulé.

**Clavier.** Les boutons ne prennent jamais le focus : la barre d'espace reste à Live.
